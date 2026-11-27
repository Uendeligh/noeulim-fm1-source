#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""장면 소리 기준 재기: 장면 셋 x 분위기 다섯마다 1분의 음 수와 평균 크기.

  python3 tools/scene_stats.py [--base FILE] [--out FILE]

칸마다 시험기(build/host/zen_host)를 새로 켜 장면과 분위기를 고르고(`spin PRESET 1`, `spin ALGO 1`) 66초를 돌려
(마지막 1초는 소리 블록 어긋남 여유) 앞 5초를 버린 60초를 잰다. 음 수 = 그 구간 midi_out.txt의 노트 켜기(9x, 세기 > 0),
크기 = 그 구간 WAV의 RMS(dBFS, 양쪽 소리통 합). 음 수는 MIDI로 나간 노트 켜기 전부(장면 음 + 메아리 + 드론 + 낮은 음·부풂)라
장면 음만 센 1분 음 수(`scnotes`)의 두 배쯤이다. 결과는 표로 찍고, --out이면
{"sea": {"Natural": {"notes": N, "rms_db": X}, ...}, ...}로 씀. --base를 주면 기준과 비교해 음 수 +-20%, 크기 +-2 dB를
넘는 칸을 찍고 끝 코드 1(없으면 0).
시험기가 먼저 있어야 함: `. scripts/env.sh && sh host/build_host.sh`.
"""
import argparse
import array
import json
import math
import operator
import re
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "build/host/zen_host"
# 장면 이름과 분위기 이름(Mood 노브 0부터). 장면 번호 = 이 줄의 차례(`SCENES[]`: 노을 바다, 설원, 오로라, 비 오는 산골, 봄 버들, 대숲)
SCENES = [
    ("sea", ["Natural", "Golden", "Glow", "Twilight", "Moonlit"]),
    ("snow", ["Natural", "Snowfall", "Blue Hour", "Blizzard", "Starlit"]),
    ("aurora", ["Natural", "Evening", "Dance", "Still", "Dawn"]),
    ("rain", ["Natural", "Drizzle", "Shower", "Dusk Rain", "Night Rain"]),
    ("willow", ["Natural", "Morning", "Haze", "Dusk", "Night"]),
    ("bamboo", ["Natural", "Still", "Maple", "Cranes", "Snow"]),
]
SKIP_S, SECS = 5, 60
TOL_NOTES, TOL_DB = 0.20, 2.0
RATE = 44100


def script(scene, mood):
    """한 칸을 재는 대본과, WAV 기록이 시작하는 시각(ms, 부팅부터: 시험기의 wait 합 + spin마다 1)."""
    lines, t = ["wait 800"], 800
    for _ in range(scene):
        lines += ["spin PRESET 1", "wait 2500"]
        t += 2501
    lines.append(f"expect scene {scene}")
    for i in range(mood):                  # (분위기는 한 걸음씩, 60 ms 넘게 띄워서: 더 빠르면 걸음이 버려짐)
        if i:
            lines.append("wait 100")
            t += 100
        lines.append("spin ALGO 1")
        t += 1
    lines += [f"expect knob0 {mood}", "wav w.wav", f"wait {(SKIP_S + SECS + 1) * 1000}", "wavstop"]
    return "\n".join(lines) + "\n", t


def count_notes(midi_text, t0):
    """t0 + SKIP_S 부터 SECS 초 사이의 노트 켜기 수."""
    lo, hi = t0 + SKIP_S * 1000, t0 + (SKIP_S + SECS) * 1000
    n = 0
    for m in re.finditer(r"^(\d+) ms: (9[0-9A-F]) ([0-9A-F]{2}) ([0-9A-F]{2})$", midi_text, re.M):
        if lo <= int(m.group(1)) < hi and int(m.group(4), 16) > 0:
            n += 1
    return n


def rms_db(path):
    """WAV의 SKIP_S 뒤 SECS 초의 RMS(dBFS)."""
    with wave.open(str(path)) as w:
        assert w.getsampwidth() == 2 and w.getframerate() == RATE, "16비트 44.1 kHz가 아님"
        w.setpos(SKIP_S * RATE)
        raw = w.readframes(SECS * RATE)
        ch = w.getnchannels()
    a = array.array("h")
    a.frombytes(raw)
    if sys.byteorder == "big":
        a.byteswap()
    assert len(a) == SECS * RATE * ch, "WAV가 짧음"
    rms = math.sqrt(sum(map(operator.mul, a, a)) / len(a))
    return 20 * math.log10(rms / 32768) if rms else -120.0


def measure(scene, mood):
    text, t0 = script(scene, mood)
    with tempfile.TemporaryDirectory() as d:
        # 음 수는 MIDI 출력으로 센다: 모든 트랙을 제 채널로, 길이 제한 없이(처음 값은 선율만)
        (Path(d) / "s.zen").write_text("moutset 9,0,5,0\n" + text)
        r = subprocess.run([str(HOST), str(Path(d) / "s.zen"), d], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"시험기 실패(장면 {scene}, 분위기 {mood}):\n{r.stdout}{r.stderr}")
        notes = count_notes((Path(d) / "midi_out.txt").read_text(), t0)
        return {"notes": notes, "rms_db": round(rms_db(Path(d) / "w.wav"), 2)}


def compare(base, now):
    """기준에서 벗어난 칸의 설명 줄들."""
    bad = []
    for s, moods in now.items():
        for m, v in moods.items():
            b = base.get(s, {}).get(m)
            if b is None:
                bad.append(f"{s}/{m}: 기준에 없음")
                continue
            if abs(v["notes"] - b["notes"]) > TOL_NOTES * b["notes"]:
                bad.append(f"{s}/{m}: 음 수 기준 {b['notes']} -> 지금 {v['notes']} (한도 +-{TOL_NOTES:.0%})")
            if abs(v["rms_db"] - b["rms_db"]) > TOL_DB:
                bad.append(f"{s}/{m}: 크기 기준 {b['rms_db']} -> 지금 {v['rms_db']} dB (한도 +-{TOL_DB} dB)")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", help="비교할 기준 JSON")
    ap.add_argument("--out", help="결과를 쓸 JSON")
    args = ap.parse_args()
    if not HOST.exists():
        sys.exit(f"{HOST} 없음: `. scripts/env.sh && sh host/build_host.sh`")
    now = {}
    print(f"{'장면':8}{'분위기':11}{'음/분':>6}{'RMS dBFS':>10}")
    for si, (s, moods) in enumerate(SCENES):
        now[s] = {}
        for mi, m in enumerate(moods):
            v = now[s][m] = measure(si, mi)
            print(f"{s:8}{m:11}{v['notes']:>6}{v['rms_db']:>10.2f}", flush=True)
    if args.out:
        Path(args.out).write_text(json.dumps(now, indent=1) + "\n")
    if args.base:
        bad = compare(json.loads(Path(args.base).read_text()), now)
        print("\n".join(["기준에서 벗어남:"] + bad) if bad else "기준 안")
        return 1 if bad else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
