#!/usr/bin/env python3
"""Generate a deterministic acoustic probe for phone-to-PC audio latency tests."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import chirp


SAMPLE_RATE = 48_000
SEGMENT_COUNT = 6
CHIRPS_PER_SEGMENT = 8
CHIRP_SECONDS = 0.080
CHIRP_GAP_SECONDS = 0.500
SEGMENT_GAP_SECONDS = 1.000
DEFAULT_SEED = 20261213


def build_probe(seed: int = DEFAULT_SEED) -> tuple[np.ndarray, dict]:
    rng = np.random.default_rng(seed)
    chirp_length = round(SAMPLE_RATE * CHIRP_SECONDS)
    chirp_gap = round(SAMPLE_RATE * CHIRP_GAP_SECONDS)
    segment_gap = round(SAMPLE_RATE * SEGMENT_GAP_SECONDS)

    pieces: list[np.ndarray] = []
    segments: list[dict] = []
    cursor = 0

    for segment_index in range(SEGMENT_COUNT):
        segment_start = cursor
        event_specs: list[dict] = []
        for event_index in range(CHIRPS_PER_SEGMENT):
            start_hz = float(rng.uniform(350.0, 1600.0))
            end_hz = float(rng.uniform(2600.0, 6500.0))
            t = np.arange(chirp_length, dtype=np.float64) / SAMPLE_RATE
            tone = chirp(
                t,
                f0=start_hz,
                f1=end_hz,
                t1=CHIRP_SECONDS,
                method="logarithmic",
            )
            window = np.hanning(chirp_length)
            signal = (0.55 * tone * window).astype(np.float32)

            event_specs.append(
                {
                    "index": event_index,
                    "offset_samples": cursor - segment_start,
                    "start_frequency_hz": round(start_hz, 3),
                    "end_frequency_hz": round(end_hz, 3),
                }
            )
            pieces.append(signal)
            pieces.append(np.zeros(chirp_gap, dtype=np.float32))
            cursor += chirp_length + chirp_gap

        segment_length = cursor - segment_start
        segments.append(
            {
                "index": segment_index,
                "offset_samples": segment_start,
                "length_samples": segment_length,
                "events": event_specs,
            }
        )
        if segment_index != SEGMENT_COUNT - 1:
            pieces.append(np.zeros(segment_gap, dtype=np.float32))
            cursor += segment_gap

    probe = np.concatenate(pieces)
    manifest = {
        "format_version": 1,
        "sample_rate_hz": SAMPLE_RATE,
        "channels": 1,
        "seed": seed,
        "segment_count": SEGMENT_COUNT,
        "chirps_per_segment": CHIRPS_PER_SEGMENT,
        "chirp_duration_seconds": CHIRP_SECONDS,
        "chirp_gap_seconds": CHIRP_GAP_SECONDS,
        "segment_gap_seconds": SEGMENT_GAP_SECONDS,
        "duration_seconds": round(len(probe) / SAMPLE_RATE, 6),
        "segments": segments,
    }
    return probe, manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("scrcpy-audio-probe.wav"))
    parser.add_argument("--manifest", type=Path, default=Path("scrcpy-audio-probe.json"))
    parser.add_argument("--seed", type=int, default=DEFAULT_SEED)
    args = parser.parse_args()

    probe, manifest = build_probe(args.seed)
    pcm = np.clip(probe * 32767.0, -32768, 32767).astype(np.int16)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    wavfile.write(args.output, SAMPLE_RATE, pcm)

    digest = hashlib.sha256(args.output.read_bytes()).hexdigest()
    manifest["wav_file"] = args.output.name
    manifest["wav_sha256"] = digest
    args.manifest.parent.mkdir(parents=True, exist_ok=True)
    args.manifest.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )

    print(f"Probe: {args.output}")
    print(f"Manifest: {args.manifest}")
    print(f"SHA-256: {digest}")
    print(f"Duration: {manifest['duration_seconds']:.2f} s")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
