#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TODDLER JAMS: even out the voices. Renders each one through the real engine (tests/voice_audit.c), measures how
loud it sounds (the loudest quarter second, low end tilted down as ears hear it) and sets its level and make-up gain
in tools/voice_levels.json, then writes tj_voices.h again.   python3 tools/level_voices.py"""
import json, subprocess, wave
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
TARGET = {"friend": 5200, "silly": 4800, "extra": 4200}


def loud(path):
    w = wave.open(str(path))
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(float)
    a = np.exp(-2 * np.pi * 250 / 44100)          # a first-order high-pass at 250 Hz
    y = np.zeros_like(x); prev_x = prev_y = 0.0
    for i, v in enumerate(x):
        prev_y = a * (prev_y + v - prev_x); prev_x = v; y[i] = prev_y
    y = 0.6 * y + 0.4 * x
    n = int(0.25 * 44100)
    if len(y) < n:
        y = np.pad(y, (0, n - len(y)))
    c = np.cumsum(y * y)
    e = (c[n:] - c[:-n]) / n
    return float(np.sqrt(e.max())) if len(e) else float(np.sqrt(np.mean(y * y)))


def run():
    subprocess.run(["python3", "tools/gen_voices.py"], cwd=ROOT, check=True, capture_output=True)
    subprocess.run(["cc", "-O2", "-Ifirmware/src", "-o", "build/host/voice_audit", "tests/voice_audit.c", "-lm"], cwd=ROOT, check=True,
                   capture_output=True)
    subprocess.run(["build/host/voice_audit"], cwd=ROOT, check=True, capture_output=True)


def main():
    import importlib.util
    spec = importlib.util.spec_from_file_location("gv", ROOT / "tools" / "gen_voices.py")
    gv = importlib.util.module_from_spec(spec); spec.loader.exec_module(gv)
    allv = gv.FRIENDS + gv.SILLY + gv.EXTRA
    kind = ["friend"] * len(gv.FRIENDS) + ["silly"] * len(gv.SILLY) + ["extra"] * len(gv.EXTRA)
    lv = {v["name"]: [v["lvl"], 16] for v in allv}
    (ROOT / "tools" / "voice_levels.json").write_text(json.dumps(lv, indent=1))
    for it in range(4):
        run()
        worst = 0
        for i, v in enumerate(allv):
            m = loud(ROOT / "build" / "host" / "voices" / f"{i:02d}.wav")
            want = TARGET[kind[i]]
            lvl, mk = lv[v["name"]]
            g = lvl * mk / 16 * want / max(m, 1)
            mk = max(16, min(200, int(np.ceil(g / 250 * 16))))
            lvl = max(8, min(255, int(round(g * 16 / mk))))
            lv[v["name"]] = [lvl, mk]
            worst = max(worst, abs(20 * np.log10(max(m, 1) / want)))
            if it == 3:
                print(f"{v['name']:14s} {m:7.0f}  lvl {lvl:3d}  mk {mk}")
        (ROOT / "tools" / "voice_levels.json").write_text(json.dumps(lv, indent=1))
        print("pass", it, "worst off by", round(worst, 1), "dB")
    run()


if __name__ == "__main__":
    main()
