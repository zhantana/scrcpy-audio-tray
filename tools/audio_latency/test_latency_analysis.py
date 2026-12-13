from __future__ import annotations

import numpy as np
import pytest

from tools.audio_latency.generate_probe import build_probe
from tools.audio_latency.analyze_recording import _find_two_arrivals, _prepare


def test_probe_is_deterministic_and_has_expected_segments():
    first, first_manifest = build_probe(seed=12345)
    second, second_manifest = build_probe(seed=12345)

    assert np.array_equal(first, second)
    assert first_manifest == second_manifest
    assert first_manifest["segment_count"] == 6
    assert len(first_manifest["segments"]) == 6
    assert all(len(segment["events"]) == 8 for segment in first_manifest["segments"])


def test_correlation_recovers_known_forwarding_delay_with_echo():
    sample_rate = 16_000
    rng = np.random.default_rng(7)
    template = rng.normal(0.0, 1.0, sample_rate * 3)
    recording = np.zeros(sample_rate * 10, dtype=np.float64)

    def add_copy(delay_seconds: float, gain: float) -> None:
        start = round(delay_seconds * sample_rate)
        recording[start:start + len(template)] += gain * template

    add_copy(0.300, 0.80)  # phone speaker
    add_copy(0.430, 0.45)  # forwarded PC output
    add_copy(0.340, 0.25)  # room reflection
    recording += rng.normal(0.0, 0.01, len(recording))

    prepared_template = _prepare(template)
    prepared_recording = _prepare(recording)
    result = _find_two_arrivals(
        prepared_template,
        prepared_recording,
        min_delay_ms=20.0,
        max_delay_ms=1000.0,
        min_peak_score=0.08,
    )

    assert result["delay_ms"] == pytest.approx(130.0, abs=1.0)
    assert result["confidence_ratio"] > 0.1
