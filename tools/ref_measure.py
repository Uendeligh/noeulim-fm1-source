#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""레퍼런스와 우리 렌더를 같은 자로 잼(docs/프리셋-기획.md 5절). ffmpeg만 씀(numpy 없음).

  python3 tools/ref_measure.py [--from S] [--to S] [--stop S] FILE[@이름] ...

FILE: 소리·영상 파일(ffmpeg가 읽는 것이면 무엇이든). 구간은 --from..--to초(기본 0..120). 값마다:
  밝기     스펙트럼 중심 Hz / 상위 85% 경계 Hz(ffmpeg aspectralstats, 창 세기의 제곱으로 가중 평균: 조용한 창의 잡음이 끼지 않게)
  밀도     급한 커짐 / 분: 250ms 평균 음량이 앞 0.5초의 가장 낮은 값보다 6dB 넘게 오름(구간 중앙값 -15dB 위, 0.5초에 한 번까지)
           (평균 없이 50ms 창으로 세면 녹음의 잔떨림까지 세어 느린 패드도 분당 30회 넘게 나옴)
  음량     통합 음량 LUFS, 음량 범위 LRA(ffmpeg ebur128)
  시작     구간 처음부터 음량이 구간 중앙값 -20dB에 처음 닿기까지 초(--from 0일 때 = 켜고 소리 나기까지)
  꼬리     --stop S가 있으면: S초 앞 30초 중 가장 큰 2초 평균에서 -40dB로 떨어지기까지 초(PLAY로 쉬고 사라지는 시간;
           바로 앞 2초만 보면 숨이 낮을 때 멈춘 곡은 기준이 낮아져 꼬리가 길게 나옴)
"""
import argparse
import array
import math
import re
import subprocess
import sys

SR = 22050
WIN = SR // 20                                   # 50ms


def pcm(path, start, dur):
    """mono s16 at SR, start..start+dur s"""
    out = subprocess.run(["ffmpeg", "-v", "error", "-ss", str(start), "-t", str(dur), "-i", path, "-vn",
                          "-ac", "1", "-ar", str(SR), "-f", "s16le", "-"], capture_output=True, check=True).stdout
    a = array.array("h")
    a.frombytes(out[:len(out) // 2 * 2])
    if sys.byteorder == "big":
        a.byteswap()
    return a


def levels(a):
    """50ms windows' RMS in dBFS"""
    db = []
    for i in range(0, len(a) - WIN + 1, WIN):
        s = sum(x * x for x in a[i:i + WIN]) / WIN
        db.append(10 * math.log10(s / (32768.0 * 32768.0)) if s > 0 else -120.0)
    return db


def median(v):
    v = sorted(v)
    return v[len(v) // 2] if v else -120.0


def onsets_per_min(db):
    db = [sum(db[max(0, i - 4):i + 1]) / len(db[max(0, i - 4):i + 1]) for i in range(len(db))]   # (250 ms)
    gate, n, last, look = median(db) - 15, 0, -99, 10  # (look: 0.5 s back)
    for i in range(look, len(db)):
        if db[i] > gate and db[i] - min(db[i - look:i]) > 6 and i - last >= 10:
            n, last = n + 1, i
    return n * 60.0 / (len(db) * 0.05) if db else 0.0


def spectral(path, start, dur):
    """centroid, rolloff averaged over the windows weighted by their power"""
    r = subprocess.run(["ffmpeg", "-v", "error", "-ss", str(start), "-t", str(dur), "-i", path, "-vn", "-ac", "1",
                        "-ar", str(SR), "-af", "aspectralstats=win_size=4096:measure=mean+centroid+rolloff,"
                        "ametadata=print:file=-", "-f", "null", "-"], capture_output=True, text=True, check=True).stdout
    c = [float(x) for x in re.findall(r"\.centroid=([0-9.]+)", r)]
    ro = [float(x) for x in re.findall(r"\.rolloff=([0-9.]+)", r)]
    w = [float(x) ** 2 for x in re.findall(r"\.mean=([0-9.e+-]+)", r)]
    n = min(len(c), len(ro), len(w))
    tw = sum(w[:n])
    if not tw:
        return 0.0, 0.0
    return sum(c[i] * w[i] for i in range(n)) / tw, sum(ro[i] * w[i] for i in range(n)) / tw


def loudness(path, start, dur):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-ss", str(start), "-t", str(dur), "-i", path, "-vn",
                        "-af", "ebur128", "-f", "null", "-"], capture_output=True, text=True).stderr
    i = re.findall(r"I:\s+(-?[0-9.]+) LUFS", r)
    lra = re.findall(r"LRA:\s+([0-9.]+) LU", r)
    return (float(i[-1]) if i else float("nan")), (float(lra[-1]) if lra else float("nan"))


def tail(path, stop):
    pre_s = min(stop, 30)
    db = levels(pcm(path, stop - pre_s, pre_s + 30))
    k = int(pre_s * 20)                          # (the stop's window)
    pw = [10 ** (d / 10) for d in db[:k]]
    ref = max((10 * math.log10(sum(pw[i:i + 40]) / 40) for i in range(0, max(k - 39, 1), 20)), default=-120.0)
    for i in range(k, len(db)):
        if db[i] < ref - 40 and max(db[i:i + 10]) < ref - 40:   # (and stays down 0.5 s)
            return (i - k) * 0.05
    return float("inf")


def measure(path, a):
    dur = a.to - a.frm
    db = levels(pcm(path, a.frm, dur))
    med = median(db)
    start = next((i * 0.05 for i, d in enumerate(db) if d >= med - 20), float("nan"))
    cen, ro = spectral(path, a.frm, dur)
    lufs, lra = loudness(path, a.frm, dur)
    t = tail(path, a.stop) if a.stop is not None else None
    return {"cen": cen, "ro": ro, "on": onsets_per_min(db), "lufs": lufs, "lra": lra, "start": start, "tail": t,
            "len": len(db) * 0.05}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--from", dest="frm", type=float, default=0.0)
    p.add_argument("--to", type=float, default=120.0)
    p.add_argument("--stop", type=float)
    p.add_argument("files", nargs="+")
    a = p.parse_args()
    if a.to <= a.frm:
        p.error("--to는 --from보다 커야 함")
    print(f"구간 {a.frm:g}~{a.to:g}초" + (f", 쉬기 {a.stop:g}초" if a.stop is not None else ""))
    print(f"{'이름':<14} {'중심Hz':>7} {'85%Hz':>7} {'커짐/분':>7} {'LUFS':>6} {'LRA':>5} {'시작초':>6} {'꼬리초':>6}")
    for f in a.files:
        path, _, name = f.partition("@")
        m = measure(path, a)
        tl = "-" if m["tail"] is None else ("넘음" if m["tail"] == float("inf") else f"{m['tail']:.1f}")
        print(f"{(name or path.split('/')[-1])[:14]:<14} {m['cen']:7.0f} {m['ro']:7.0f} {m['on']:7.1f} "
              f"{m['lufs']:6.1f} {m['lra']:5.1f} {m['start']:6.2f} {tl:>6}")
        if m["len"] < (a.to - a.frm) - 1:
            print(f"  (파일이 짧음: {m['len']:.1f}초만 잼)")


if __name__ == "__main__":
    main()
