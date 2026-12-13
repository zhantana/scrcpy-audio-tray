#!/usr/bin/env python3
"""Aggregate latency analyzer JSON files from repeated physical test runs."""

from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path
from typing import Any

import numpy as np


def aggregate(paths: list[Path]) -> dict[str, Any]:
    if not paths:
        raise ValueError("At least one analyzer result JSON is required")

    inputs = [json.loads(path.read_text(encoding="utf-8")) for path in paths]
    reference_hashes = {item.get("reference_sha256") for item in inputs}
    if len(reference_hashes) != 1:
        raise ValueError("All runs must use the same probe WAV")
    analysis_rates = {item.get("analysis_sample_rate_hz") for item in inputs}
    if len(analysis_rates) != 1:
        raise ValueError("All runs must use the same analysis sample rate")

    events: list[dict[str, Any]] = []
    per_run: list[dict[str, Any]] = []
    for run_index, (path, result) in enumerate(zip(paths, inputs), start=1):
        delays = [float(event["delay_ms"]) for event in result["segments"]]
        per_run.append(
            {
                "run_index": run_index,
                "result_file": path.name,
                "recording_file": result.get("recording_file"),
                "accepted_segments": len(delays),
                "median_ms": float(np.median(delays)),
            }
        )
        for event in result["segments"]:
            events.append(
                {
                    "run_index": run_index,
                    "result_file": path.name,
                    "recording_file": result.get("recording_file"),
                    **event,
                }
            )

    delays = np.asarray([event["delay_ms"] for event in events], dtype=np.float64)
    return {
        "format_version": 1,
        "reference_sha256": next(iter(reference_hashes)),
        "analysis_sample_rate_hz": next(iter(analysis_rates)),
        "run_count": len(inputs),
        "sample_count": len(events),
        "delay_ms": {
            "median": float(np.percentile(delays, 50)),
            "p95": float(np.percentile(delays, 95)),
            "p99": float(np.percentile(delays, 99)),
            "jitter_p95_minus_p50": float(np.percentile(delays, 95) - np.percentile(delays, 50)),
            "standard_deviation": float(np.std(delays)),
            "minimum": float(np.min(delays)),
            "maximum": float(np.max(delays)),
        },
        "runs": per_run,
        "events": events,
        "interpretation": (
            "Aggregated acoustic phone-local to PC-playback delay across repeated runs. "
            "Compare only runs with identical device, audio endpoint, transport and test setup."
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--inputs", nargs="+", type=Path, required=True)
    parser.add_argument("--json", type=Path, default=Path("audio-latency-aggregate.json"))
    parser.add_argument("--csv", type=Path, default=Path("audio-latency-aggregate.csv"))
    args = parser.parse_args()

    result = aggregate(args.inputs)
    args.json.parent.mkdir(parents=True, exist_ok=True)
    args.csv.parent.mkdir(parents=True, exist_ok=True)
    args.json.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    columns = [
        "run_index",
        "result_file",
        "recording_file",
        "segment",
        "delay_ms",
        "phone_arrival_seconds",
        "pc_arrival_seconds",
        "phone_peak_score",
        "pc_peak_score",
        "confidence_ratio",
    ]
    with args.csv.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns)
        writer.writeheader()
        writer.writerows(result["events"])

    print(f"Runs: {result['run_count']}")
    print(f"Samples: {result['sample_count']}")
    print(f"Median delay: {result['delay_ms']['median']:.2f} ms")
    print(f"P95 delay: {result['delay_ms']['p95']:.2f} ms")
    print(f"P99 delay: {result['delay_ms']['p99']:.2f} ms")
    print(f"JSON: {args.json}")
    print(f"CSV: {args.csv}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
