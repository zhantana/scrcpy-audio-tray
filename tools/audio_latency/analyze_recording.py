#!/usr/bin/env python3
"""Estimate phone-to-PC audio forwarding latency from one acoustic recording."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from math import gcd
from pathlib import Path
from typing import Any

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, correlate, find_peaks, resample_poly, sosfiltfilt


ANALYSIS_RATE = 16_000


def _to_float_mono(data: np.ndarray, channel: str) -> np.ndarray:
    if data.ndim == 2:
        if channel == "mix":
            values = data.astype(np.float64).mean(axis=1)
        else:
            index = int(channel)
            if index < 0 or index >= data.shape[1]:
                raise ValueError(f"Channel {index} is unavailable; recording has {data.shape[1]} channels")
            values = data[:, index].astype(np.float64)
    elif data.ndim == 1:
        if channel not in ("mix", "0"):
            raise ValueError("A channel index other than 0 was requested for a mono recording")
        values = data.astype(np.float64)
    else:
        raise ValueError(f"Unsupported WAV shape: {data.shape}")

    if np.issubdtype(data.dtype, np.integer):
        info = np.iinfo(data.dtype)
        if info.min < 0:
            scale = float(max(abs(info.min), info.max))
            values /= scale
        else:
            midpoint = (info.max + 1) / 2.0
            values = (values - midpoint) / midpoint
    else:
        values = np.nan_to_num(values, nan=0.0, posinf=0.0, neginf=0.0)
    values -= np.mean(values)
    return values


def _resample(values: np.ndarray, source_rate: int) -> np.ndarray:
    if source_rate == ANALYSIS_RATE:
        return values
    common = gcd(source_rate, ANALYSIS_RATE)
    return resample_poly(
        values,
        ANALYSIS_RATE // common,
        source_rate // common,
    )


def _prepare(values: np.ndarray) -> np.ndarray:
    sos = butter(
        3,
        [250.0, 7200.0],
        btype="bandpass",
        fs=ANALYSIS_RATE,
        output="sos",
    )
    filtered = sosfiltfilt(sos, values)
    peak = float(np.max(np.abs(filtered))) if len(filtered) else 0.0
    if peak < 1e-8:
        raise ValueError("Recording is silent or too quiet to analyze")
    return filtered / peak


def _find_two_arrivals(
    template: np.ndarray,
    recording: np.ndarray,
    min_delay_ms: float,
    max_delay_ms: float,
    min_peak_score: float,
) -> dict[str, float]:
    if len(recording) <= len(template):
        raise ValueError("Recording must be longer than one probe segment")

    correlation = correlate(recording, template, mode="valid", method="fft")
    template_energy = float(np.dot(template, template))
    cumulative = np.cumsum(np.concatenate(([0.0], recording * recording)))
    local_energy = cumulative[len(template):] - cumulative[:-len(template)]
    denominator = np.sqrt(template_energy * local_energy) + 1e-12
    scores = np.abs(correlation) / denominator

    min_distance = max(1, round(min_delay_ms * ANALYSIS_RATE / 1000.0))
    peaks, _ = find_peaks(scores, distance=min_distance, prominence=0.002)
    peaks = peaks[scores[peaks] >= min_peak_score]
    if len(peaks) < 2:
        raise ValueError("Fewer than two confident probe arrivals were detected")

    strongest = peaks[np.argsort(scores[peaks])[-32:]]
    best_pair: tuple[float, int, int] | None = None
    min_samples = min_delay_ms * ANALYSIS_RATE / 1000.0
    max_samples = max_delay_ms * ANALYSIS_RATE / 1000.0

    for i, left in enumerate(strongest):
        for right in strongest[i + 1:]:
            separation = abs(int(right) - int(left))
            if not min_samples <= separation <= max_samples:
                continue
            first, second = sorted((int(left), int(right)))
            pair_score = float(scores[first] + scores[second])
            if best_pair is None or pair_score > best_pair[0]:
                best_pair = (pair_score, first, second)

    if best_pair is None:
        raise ValueError("No pair of arrivals was found inside the configured delay range")

    _, first, second = best_pair
    first_score = float(scores[first])
    second_score = float(scores[second])
    ratio = min(first_score, second_score) / max(first_score, second_score)

    if min(first_score, second_score) < min_peak_score or ratio < 0.08:
        raise ValueError(
            "The second arrival is too weak to trust "
            f"(scores={first_score:.3f}, {second_score:.3f})"
        )

    return {
        "phone_arrival_seconds": first / ANALYSIS_RATE,
        "pc_arrival_seconds": second / ANALYSIS_RATE,
        "delay_ms": (second - first) * 1000.0 / ANALYSIS_RATE,
        "phone_peak_score": first_score,
        "pc_peak_score": second_score,
        "confidence_ratio": ratio,
    }


def analyze(
    reference_path: Path,
    recording_path: Path,
    manifest_path: Path,
    channel: str = "mix",
    min_delay_ms: float = 20.0,
    max_delay_ms: float = 1000.0,
    min_peak_score: float = 0.08,
    metadata_path: Path | None = None,
) -> dict[str, Any]:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    ref_rate, ref_data = wavfile.read(reference_path)
    rec_rate, rec_data = wavfile.read(recording_path)

    if int(manifest["sample_rate_hz"]) != int(ref_rate):
        raise ValueError("Reference WAV sample rate does not match its manifest")

    expected_hash = manifest.get("wav_sha256")
    reference_hash = hashlib.sha256(reference_path.read_bytes()).hexdigest()
    if expected_hash and reference_hash.lower() != expected_hash.lower():
        raise ValueError("Reference WAV SHA-256 does not match the manifest")

    reference = _prepare(_resample(_to_float_mono(ref_data, "mix"), int(ref_rate)))
    recording = _prepare(_resample(_to_float_mono(rec_data, channel), int(rec_rate)))

    segment_results: list[dict[str, Any]] = []
    rejected: list[dict[str, Any]] = []

    for segment in manifest["segments"]:
        start = round(int(segment["offset_samples"]) * ANALYSIS_RATE / int(ref_rate))
        length = round(int(segment["length_samples"]) * ANALYSIS_RATE / int(ref_rate))
        template = reference[start:start + length]
        if len(template) != length or length < ANALYSIS_RATE:
            rejected.append({"segment": segment["index"], "reason": "Invalid or too-short reference segment"})
            continue

        try:
            result = _find_two_arrivals(
                template,
                recording,
                min_delay_ms,
                max_delay_ms,
                min_peak_score,
            )
            result["segment"] = int(segment["index"])
            segment_results.append(result)
        except ValueError as exc:
            rejected.append({"segment": segment["index"], "reason": str(exc)})

    if len(segment_results) < max(3, round(len(manifest["segments"]) * 0.5)):
        raise ValueError(
            "Not enough probe segments were detected reliably: "
            f"{len(segment_results)} accepted, {len(rejected)} rejected. "
            "Check that both phone and PC speakers were audible in the same recording."
        )

    delays = np.asarray([item["delay_ms"] for item in segment_results], dtype=np.float64)
    p50 = float(np.percentile(delays, 50))
    p95 = float(np.percentile(delays, 95))
    p99 = float(np.percentile(delays, 99))

    metadata: dict[str, Any] = {}
    if metadata_path:
        metadata = json.loads(metadata_path.read_text(encoding="utf-8"))

    return {
        "format_version": 1,
        "reference_file": reference_path.name,
        "reference_sha256": reference_hash,
        "recording_file": recording_path.name,
        "recording_sha256": hashlib.sha256(recording_path.read_bytes()).hexdigest(),
        "recording_sample_rate_hz": int(rec_rate),
        "analysis_sample_rate_hz": ANALYSIS_RATE,
        "channel": channel,
        "delay_ms": {
            "median": p50,
            "p95": p95,
            "p99": p99,
            "jitter_p95_minus_p50": p95 - p50,
            "standard_deviation": float(np.std(delays)),
            "minimum": float(np.min(delays)),
            "maximum": float(np.max(delays)),
        },
        "accepted_segments": len(segment_results),
        "rejected_segments": rejected,
        "segments": segment_results,
        "metadata": metadata,
        "analysis_parameters": {
            "min_delay_ms": min_delay_ms,
            "max_delay_ms": max_delay_ms,
            "min_peak_score": min_peak_score,
        },
        "interpretation": (
            "Acoustic estimate of phone-local playback to PC playback delay. "
            "This is an end-to-end measurement for the recorded setup, not a codec-only latency."
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", type=Path, required=True, help="Generated probe WAV")
    parser.add_argument("--recording", type=Path, required=True, help="WAV recording containing both phone and PC playback")
    parser.add_argument("--manifest", type=Path, required=True, help="JSON manifest generated with the probe")
    parser.add_argument("--metadata", type=Path, help="Optional JSON with device/host/test settings")
    parser.add_argument("--channel", default="mix", help="'mix' or a zero-based channel index")
    parser.add_argument("--min-delay-ms", type=float, default=20.0)
    parser.add_argument("--max-delay-ms", type=float, default=1000.0)
    parser.add_argument("--min-peak-score", type=float, default=0.08)
    parser.add_argument("--json", type=Path, default=Path("audio-latency-result.json"))
    parser.add_argument("--csv", type=Path, default=Path("audio-latency-events.csv"))
    args = parser.parse_args()

    result = analyze(
        args.reference,
        args.recording,
        args.manifest,
        channel=args.channel,
        min_delay_ms=args.min_delay_ms,
        max_delay_ms=args.max_delay_ms,
        min_peak_score=args.min_peak_score,
        metadata_path=args.metadata,
    )
    args.json.parent.mkdir(parents=True, exist_ok=True)
    args.csv.parent.mkdir(parents=True, exist_ok=True)
    args.json.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    columns = [
        "segment",
        "phone_arrival_seconds",
        "pc_arrival_seconds",
        "delay_ms",
        "phone_peak_score",
        "pc_peak_score",
        "confidence_ratio",
    ]
    with args.csv.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns)
        writer.writeheader()
        writer.writerows(result["segments"])

    print(f"Median delay: {result['delay_ms']['median']:.2f} ms")
    print(f"P95 delay: {result['delay_ms']['p95']:.2f} ms")
    print(f"P99 delay: {result['delay_ms']['p99']:.2f} ms")
    print(f"Accepted segments: {result['accepted_segments']}")
    print(f"JSON: {args.json}")
    print(f"CSV: {args.csv}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
