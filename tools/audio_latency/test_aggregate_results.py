from __future__ import annotations

import json
from pathlib import Path

import pytest

from tools.audio_latency.aggregate_results import aggregate


def _write_result(path: Path, probe_hash: str, delays: list[float]) -> None:
    result = {
        "reference_sha256": probe_hash,
        "analysis_sample_rate_hz": 16000,
        "recording_file": f"{path.stem}.wav",
        "segments": [
            {
                "segment": index,
                "delay_ms": delay,
                "phone_arrival_seconds": 1.0,
                "pc_arrival_seconds": 1.0 + delay / 1000.0,
                "phone_peak_score": 0.8,
                "pc_peak_score": 0.5,
                "confidence_ratio": 0.625,
            }
            for index, delay in enumerate(delays)
        ],
    }
    path.write_text(json.dumps(result), encoding="utf-8")


def test_aggregate_combines_repeated_runs(tmp_path: Path):
    first = tmp_path / "first.json"
    second = tmp_path / "second.json"
    _write_result(first, "same-probe", [100.0, 110.0])
    _write_result(second, "same-probe", [120.0, 130.0])

    result = aggregate([first, second])

    assert result["run_count"] == 2
    assert result["sample_count"] == 4
    assert result["delay_ms"]["median"] == pytest.approx(115.0)
    assert len(result["events"]) == 4


def test_aggregate_rejects_mixed_probe_files(tmp_path: Path):
    first = tmp_path / "first.json"
    second = tmp_path / "second.json"
    _write_result(first, "probe-a", [100.0])
    _write_result(second, "probe-b", [110.0])

    with pytest.raises(ValueError, match="same probe"):
        aggregate([first, second])
