"""Measurements for Resonant Synth renders.

Meters diagnose; they do not replace listening (docs/REQUIREMENTS.md).

    rsa metrics render.wav [more.wav ...]
    rsa match a.wav b.wav --lufs -23 --out matched/
    rsa spectrogram render.wav --out render.png
    rsa midi fixtures/phrase.json --out phrase.mid
"""

from __future__ import annotations

import argparse
import json
from dataclasses import dataclass
from pathlib import Path

import numpy as np
import numpy.typing as npt
import pyloudnorm
import soundfile
from scipy import signal

Audio = npt.NDArray[np.float64]  # shape (frames, channels)

CLICK_BAND_HZ = 19000.0  # the voice puts no partial above 18 kHz: energy here is a discontinuity
CLICK_FRAME_S = 0.005
CLICK_THRESHOLD_DBFS = -70.0


def load(path: Path) -> tuple[Audio, int]:
    data, sr = soundfile.read(path, always_2d=True, dtype="float64")
    return data, int(sr)


def db(x: float) -> float:
    return float(20.0 * np.log10(max(x, 1e-12)))


@dataclass
class Metrics:
    peak_dbfs: float
    lufs: float
    mono_loss_db: float  # loudness lost when L and R are summed to mono
    clicks: list[float]  # times (s) of frames with energy in the click band


def suspected_clicks(audio: Audio, sr: int) -> list[float]:
    if sr / 2 <= CLICK_BAND_HZ:
        return []
    sos = signal.butter(8, CLICK_BAND_HZ, btype="highpass", fs=sr, output="sos")
    hf = signal.sosfilt(sos, audio, axis=0)
    frame = int(CLICK_FRAME_S * sr)
    times: list[float] = []
    for start in range(0, hf.shape[0] - frame, frame):
        rms = float(np.sqrt(np.mean(hf[start : start + frame] ** 2)))
        if db(rms) > CLICK_THRESHOLD_DBFS and (not times or start / sr - times[-1] > 0.05):
            times.append(round(start / sr, 3))
    return times


def measure(audio: Audio, sr: int) -> Metrics:
    meter = pyloudnorm.Meter(sr)
    lufs = float(meter.integrated_loudness(audio))
    mono = audio.mean(axis=1, keepdims=True).repeat(audio.shape[1], axis=1)
    mono_lufs = float(meter.integrated_loudness(mono))
    return Metrics(
        peak_dbfs=db(float(np.max(np.abs(audio)))),
        lufs=lufs,
        mono_loss_db=lufs - mono_lufs,
        clicks=suspected_clicks(audio, sr),
    )


def match(paths: list[Path], target_lufs: float, out: Path) -> list[Path]:
    """Writes loudness-matched copies, for A/B listening at the same perceived level."""
    out.mkdir(parents=True, exist_ok=True)
    written: list[Path] = []
    for p in paths:
        audio, sr = load(p)
        gain = target_lufs - float(pyloudnorm.Meter(sr).integrated_loudness(audio))
        matched = audio * 10 ** (gain / 20)
        if np.max(np.abs(matched)) >= 1.0:
            print(f"warning: {p.name} clips at {target_lufs} LUFS; lower the target")
        dest = out / p.name
        soundfile.write(dest, matched, sr, subtype="PCM_24")
        written.append(dest)
    return written


def spectrogram(path: Path, out: Path) -> None:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    audio, sr = load(path)
    f, t, s = signal.spectrogram(audio.mean(axis=1), fs=sr, nperseg=2048, noverlap=1536)
    fig, ax = plt.subplots(figsize=(14, 5))
    ax.pcolormesh(t, f, 10 * np.log10(s + 1e-14), shading="auto", vmin=-140, vmax=-40, cmap="magma")
    ax.set_yscale("symlog", linthresh=200)
    ax.set_ylim(40, sr / 2)
    ax.set_xlabel("s")
    ax.set_ylabel("Hz")
    ax.set_title(path.name)
    fig.tight_layout()
    fig.savefig(out, dpi=110)


def _vlq(n: int) -> bytes:
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append((n & 0x7F) | 0x80)
        n >>= 7
    return bytes(reversed(out))


def fixture_to_midi(fixture: dict[str, object], bpm: float = 120.0, ppq: int = 480) -> bytes:
    """Standard MIDI file (format 0) of a fixture, to play the same events in Live."""
    events = fixture["events"]
    assert isinstance(events, list)
    ticks_per_s = ppq * bpm / 60.0
    msgs: list[tuple[int, int, bytes]] = []  # (tick, order: offs first, message)
    for e in events:
        on = round(float(e["t"]) * ticks_per_s)
        off = round((float(e["t"]) + float(e["dur"])) * ticks_per_s)
        vel = max(1, min(127, round(float(e["vel"]) * 127)))
        msgs.append((on, 1, bytes([0x90, int(e["note"]), vel])))
        msgs.append((off, 0, bytes([0x80, int(e["note"]), 0])))
    msgs.sort(key=lambda m: (m[0], m[1]))
    tempo = round(60_000_000 / bpm)
    track = bytearray(b"\x00\xff\x51\x03" + tempo.to_bytes(3, "big"))
    last = 0
    for tick, _, msg in msgs:
        track += _vlq(tick - last) + msg
        last = tick
    track += b"\x00\xff\x2f\x00"
    header = b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big") + (1).to_bytes(2, "big") + ppq.to_bytes(2, "big")
    return header + b"MTrk" + len(track).to_bytes(4, "big") + bytes(track)


def main(argv: list[str] | None = None) -> None:
    parser = argparse.ArgumentParser(prog="rsa", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    m = sub.add_parser("metrics")
    m.add_argument("wav", nargs="+", type=Path)
    a = sub.add_parser("match")
    a.add_argument("wav", nargs="+", type=Path)
    a.add_argument("--lufs", type=float, default=-23.0)
    a.add_argument("--out", type=Path, required=True)
    s = sub.add_parser("spectrogram")
    s.add_argument("wav", type=Path)
    s.add_argument("--out", type=Path, required=True)
    d = sub.add_parser("midi")
    d.add_argument("fixture", type=Path)
    d.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(argv)

    if args.cmd == "metrics":
        for p in args.wav:
            r = measure(*load(p))
            clicks = ", ".join(f"{t:.3f}" for t in r.clicks) or "none"
            print(f"{p.name}: peak {r.peak_dbfs:.1f} dBFS, {r.lufs:.1f} LUFS, mono loss {r.mono_loss_db:.1f} dB, clicks: {clicks}")
    elif args.cmd == "match":
        for p in match(args.wav, args.lufs, args.out):
            print(p)
    elif args.cmd == "spectrogram":
        spectrogram(args.wav, args.out)
    elif args.cmd == "midi":
        args.out.write_bytes(fixture_to_midi(json.loads(args.fixture.read_text())))
