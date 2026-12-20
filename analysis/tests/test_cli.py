from __future__ import annotations

import numpy as np
import pytest

from resonant_analysis.cli import fixture_to_midi, measure, suspected_clicks

SR = 48000


def tone(seconds: float = 1.0, freq: float = 440.0) -> np.ndarray:
    t = np.arange(int(seconds * SR)) / SR
    x = 0.25 * np.sin(2 * np.pi * freq * t) * np.exp(-2 * t)
    return np.stack([x, x], axis=1)


def test_smooth_tone_has_no_clicks() -> None:
    assert suspected_clicks(tone(), SR) == []


def test_a_cut_is_reported_as_a_click_at_its_time() -> None:
    x = tone()
    x[int(0.5006 * SR) :] = 0.0  # hard cut mid-ring, away from a zero crossing
    clicks = suspected_clicks(x, SR)
    assert len(clicks) == 1
    assert clicks[0] == pytest.approx(0.5, abs=0.01)


def test_identical_channels_lose_nothing_in_mono() -> None:
    assert measure(tone(), SR).mono_loss_db == pytest.approx(0.0, abs=0.01)


def test_midi_has_one_on_and_one_off_per_note() -> None:
    data = fixture_to_midi({"events": [{"t": 0.0, "note": 60, "vel": 1.0, "dur": 0.5}]})
    assert data.startswith(b"MThd")
    assert data.count(bytes([0x90, 60, 127])) == 1
    assert data.count(bytes([0x80, 60, 0])) == 1
