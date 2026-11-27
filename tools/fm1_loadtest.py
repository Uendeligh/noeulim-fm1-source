#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""FM-1 부하 시험(USB 선 하나로): 맥이 MIDI로 무거운 연주를 보내고, 기기의 USB 오디오를 녹음하고, 기기가 1초마다
MIDI로 보내는 부하 숫자(개발 빌드: ui.c hud_report)를 기록한 뒤 녹음에서 끊긴 자리를 찾는다. 기기에 쓰지 않는다
(설정도 저장하지 않는 시험용으로만 바꾸고 끝나면 되돌림).

  build/venv/bin/python tools/fm1_loadtest.py [--secs 60] [--fx 0|1|2] [--snd 0|1|2] [--rest] [--no-audio] [--out DIR]
  build/venv/bin/python tools/fm1_loadtest.py --matrix [--secs 20]   # 조건 여덟을 차례로, 숫자만
  build/venv/bin/python tools/fm1_loadtest.py --ui [--secs 20]   # 패널을 원격으로: 화면 전환·건반 코드 부하 네 조건
  build/venv/bin/python tools/fm1_loadtest.py --auto snow|sounds|all  # new dev firmware, temporary profiles + restore
  build/venv/bin/python tools/fm1_loadtest.py --selftest      # 녹음 분석만, 기기 없이

연주: 시작 신호(Start)를 보내 장면을 울리고, 0.1초마다 채널 1(Play 트랙)에 세 음 화음, 채널 2(High)·4(Accent)에 한 음씩,
음 길이 0.4초(--rest: 연주 없이 장면만, 바탕 부하). 설정은 기기의 시험용 설정(개발 빌드: 채널 16 CC 118, ui.c
amb_test_set, 저장 안 됨, 끝나면 원래대로)으로: --fx 1 이펙트 없음(Plate, 딜레이·코러스 0), 2 무거움(Shimmer, 딜레이·
코러스 60), --snd 1 모든 트랙 장면의 원래 악기, 2 High·Accent·Play Modal Metal, 0은 기기에 저장된 그대로. --matrix:
이펙트 1·2 x 악기 1·2 x 연주 없음·있음을 조건마다 secs초씩, 사이에 2초 쉬고 최고값을 지워 표로. 녹음은 맥이 이 프로그램에 마이크(오디오 입력) 권한을 줘야 됨
(시스템 설정 > 개인정보 보호 및 보안 > 마이크); 안 되면 숫자만 남기고(--no-audio로 처음부터 건너뜀). 부하 숫자: 채널 16 CC 119 127로 켜고(최고값도 지움) 0으로 끔,
CC 20 CPU 지금, 21 최고, 22 MX, 23·24 끊김(위·아래 7비트), 25 보이스, 26 초당 화면, 27 저장 횟수, 그리고 가장 느렸던
한 번의 나눔(묶음 29부터): 28 명령 처리, 29 보이스, 30 나머지(이펙트·바닥 소리) %, 31 그때 보이스 수.

결과(DIR, 처음 값 build/loadtest/날짜시각): load.csv(1초마다 숫자), noeulim.wav(녹음), summary.txt. 녹음 분석은 참고:
같은 256표본 묶음이 그대로 되풀이된 곳(오디오가 제때 못 채운 자국)과 앞뒤보다 훨씬 큰 튐을 센다. 끊김 횟수는
기기의 X(CC 23·24)가 정확하다.
"""
import argparse
import os
import subprocess
import sys
import threading
import time
import wave

import numpy as np

PORTS = ("NOEULIM", "Felucca")   # (그 전 판은 Felucca)
AUDIO = ("NOEULIM",)   # (str.endswith가 튜플을 받음)
BLOCK = 256
SCENES = ("Sunset", "Snow", "Aurora", "Rain", "Willow", "Grove")   # (ui.c SCENES[] order)
NAMES = {19: "scene", 20: "cpu", 21: "peak", 22: "mx", 23: "xr_hi", 24: "xr_lo", 25: "voices", 26: "fps", 27: "saves",
         28: "s_cmd", 29: "s_voice", 30: "s_rest", 31: "s_nv"}


def find_audio_index():
    r = subprocess.run(["ffmpeg", "-hide_banner", "-f", "avfoundation", "-list_devices", "true", "-i", ""],
                       capture_output=True, text=True)
    on = False
    for line in r.stderr.splitlines():
        if "audio devices" in line:
            on = True
        elif on and "] [" in line and line.rstrip().endswith(AUDIO):
            return line.split("] [")[1].split("]")[0]
    return None


def analyse(x, rate):
    """x: (n, 2) int16. Returns (repeats, clicks), each a list of seconds."""
    m = x.astype(np.int32).sum(axis=1)
    repeats, clicks = [], []
    nb = len(m) // BLOCK
    for b in range(1, nb):
        cur, prev = m[b * BLOCK:(b + 1) * BLOCK], m[(b - 1) * BLOCK:b * BLOCK]
        if np.any(cur) and np.array_equal(cur, prev):
            repeats.append(b * BLOCK / rate)
    d = np.abs(np.diff(m))
    if len(d) > 2 * BLOCK:
        k = np.ones(BLOCK) / BLOCK
        local = np.convolve(d, k, mode="same")
        hit = np.where((d > 4000) & (d > 12 * local + 1))[0]
        last = -rate
        for i in hit:
            if i - last > rate // 10:               # (one a tenth of a second at most)
                clicks.append(i / rate)
                last = i
    return repeats, clicks


def selftest():
    rate = 44100
    t = np.arange(rate * 2) / rate
    s = (3000 * np.sin(2 * np.pi * 220 * t)).astype(np.int16)
    x = np.stack([s, s], axis=1).copy()
    x[BLOCK * 100:BLOCK * 101] = x[BLOCK * 99:BLOCK * 100]          # a block played twice
    x[rate + 7] = 30000                                             # a click
    rep, clk = analyse(x, rate)
    assert len(rep) == 1 and abs(rep[0] - BLOCK * 100 / rate) < 1e-6, rep
    assert any(abs(c - (rate + 6) / rate) < 0.01 for c in clk), clk
    rep, clk = analyse(np.stack([s, s], axis=1), rate)
    assert rep == [] and clk == [], (rep, clk)
    print("selftest ok")


def cc(mo, n, v):
    import mido
    mo.send(mido.Message("control_change", channel=15, control=n, value=v))


def play(mo, secs, rest):
    """MIDI 연주 secs초(rest: 쉼): 0.1초마다 채널 1 세 음, 2·4 한 음, 0.4초씩"""
    import mido
    held, step = [], 0
    end = time.time() + secs
    try:
        while time.time() < end:
            now = time.time()
            for _, ch, n in [h for h in held if h[0] <= now]:
                mo.send(mido.Message("note_off", channel=ch, note=n))
            held = [h for h in held if h[0] > now]
            root = 48 + (step * 5) % 24
            for ch, n in [] if rest else [(0, root), (0, root + 4), (0, root + 7), (1, root + 24), (3, root + 12)]:
                mo.send(mido.Message("note_on", channel=ch, note=n, velocity=100))
                held.append((now + 0.4, ch, n))
            step += 1
            time.sleep(0.1)
    finally:
        for _, ch, n in held:
            mo.send(mido.Message("note_off", channel=ch, note=n))


def stats(rows):
    if not rows:
        return None
    return {"peak": max(r.get("peak", 0) for r in rows), "mx": max(r.get("mx", 0) for r in rows),
            "cpu": round(sum(r.get("cpu", 0) for r in rows) / len(rows)),
            "xruns": rows[-1]["xruns"] - rows[0]["xruns"], "voices": max(r.get("voices", 0) for r in rows),
            "fps": min(r.get("fps", 99) for r in rows), "n": len(rows),
            "slow": "%s/%s/%s (%s)" % tuple(rows[-1].get(k, "-") for k in ("s_cmd", "s_voice", "s_rest", "s_nv"))}


def panel(mo, secs, pages, chord):
    """the panel from the computer (CC 117 a button: 1 SEL, 2 ENV, 3 LFO, 4 EDIT, 5 GLO, 6 HOME; CC 116 a key): the pages
    four times a second, a new screen every 1.5 s; a key every 0.15 s, chords if the keys have them"""
    end, t, n = time.time() + secs, 0.0, 0
    while time.time() < end:
        if pages and n % 2 == 0:
            cc(mo, 117, 1)
        if pages and n % 12 == 0:
            cc(mo, 117, (2, 6, 3, 6, 4, 6, 5, 6)[n // 12 % 8])
        if chord and n % 2:
            cc(mo, 116, (0, 7, 4, 12, 9, 16, 2, 19)[n // 2 % 8])
        n += 1
        time.sleep(0.125)


# A separate read-only reply closes with CC17. Normal HUD rows still close with CC27.
AUTO_FIELDS = {3: 'bpm_hi', 4: 'dirty', 5: 'bypass', 6: 'chord', 7: 'stopped', 8: 'drone', 9: 'snow_ghosts',
               10: 'mood', 11: 'bass_speed', 12: 'bpm', 13: 'play_sound', 14: 'bass_sound',
               15: 'echo', 16: 'rv_type', 17: 'state', 18: 'version', 19: 'scene'}


def auto_validate(reply, state):
    required = set(AUTO_FIELDS.values()) - {'bpm_hi', 'snow_ghosts'}
    if not required.issubset(reply):
        raise RuntimeError('불완전한 자동 시험 응답')
    want = {'version': 1, 'state': state}
    if state in (2, 3):
        want.update(scene=5, mood=4 if state == 2 else 3, stopped=0)
    elif 10 <= state <= 21:
        want.update(scene=(state - 10) // 2, mood=0, bpm=80, bass_speed=0, bass_sound=36,
                    play_sound=35, chord=4, stopped=0, drone=40, echo=40, bypass=0,
                    rv_type=4 if state & 1 else 0)
    for key, value in want.items():
        if reply.get(key) != value:
            raise RuntimeError('시험 조건 불일치: %s=%s (기대 %s)' % (key, reply.get(key), value))


def auto_result(rows, baseline, duration):
    if len(rows) < max(2, int(duration * 0.7)):
        raise RuntimeError('부하 표본 부족: %s' % len(rows))
    counts = [baseline] + [r['xruns'] for r in rows]
    if max(counts) >= 16383 or any(b < a for a, b in zip(counts, counts[1:])):
        raise RuntimeError('끊김 누계 포화 또는 초기화: 유효한 증가량을 계산할 수 없음')
    result = stats(rows)
    result['xruns_including_transition'] = counts[-1] - baseline
    return result


def run_auto(port, out_dir, which, seconds):
    """Temporary firmware profiles; no flash/install command, and no human-only check is certified."""
    import json
    import mido
    from pathlib import Path
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    rows, replies, results = [], [], []
    current, status = {}, {}
    t0 = time.monotonic()
    original, opened, restored, error = None, False, False, None
    with mido.open_output(port) as mo, mido.open_input(port) as mi:
        def pull():
            for msg in mi.iter_pending():
                if msg.type != 'control_change' or msg.channel != 15:
                    continue
                n, v = msg.control, msg.value
                if n in NAMES:
                    current[NAMES[n]] = v
                    if n == 27:
                        row = dict(current, t=round(time.monotonic() - t0, 3))
                        row['xruns'] = row.get('xr_hi', 0) * 128 + row.get('xr_lo', 0)
                        rows.append(row)
                if n == 18:
                    status.clear()
                if n in AUTO_FIELDS:
                    status[AUTO_FIELDS[n]] = v
                    if n == 17:
                        status['bpm'] = status.get('bpm', 0) + 128 * status.get('bpm_hi', 0)
                        replies.append(dict(status, t=round(time.monotonic() - t0, 3)))

        def query():
            pull()
            count = len(replies)
            cc(mo, 119, 124)
            until = time.monotonic() + 2
            while time.monotonic() < until:
                pull()
                if len(replies) > count:
                    return replies[-1]
                time.sleep(.02)
            raise RuntimeError('자동 시험 응답 없음: 지원 펌웨어/USB 연결을 확인하세요. 설치는 실행하지 않았습니다.')

        def collect(state, duration, keys=False):
            before = rows[-1]['xruns']
            first, first_reply = len(rows), len(replies)
            cc(mo, 113, state)
            auto_validate(query(), state)
            cc(mo, 119, 127)
            begin = time.monotonic()
            heartbeat, key_at, key_step = begin, begin + 3, 0
            while time.monotonic() - begin < duration:
                now = time.monotonic()
                pull()
                if now >= heartbeat:
                    auto_validate(query(), state)
                    cc(mo, 113, 1)
                    heartbeat = now + 1
                if keys and now >= key_at:
                    cc(mo, 116, (0, 7, 4, 12)[key_step % 4])
                    key_step += 1
                    key_at = now + 4
                time.sleep(.02)
            auto_validate(query(), state)
            got = rows[first:]
            result = auto_result(got, before, duration)
            result.update(profile=state, first_t=got[0]['t'], last_t=got[-1]['t'])
            if state in (2, 3):
                ghosts = [r.get('snow_ghosts', 0) for r in replies[first_reply:]]
                result['snow_ghosts_max'] = max(ghosts, default=0)
                result['snow_ghosts_last'] = ghosts[-1] if ghosts else None
            results.append(result)
            print(json.dumps(result, ensure_ascii=False), flush=True)

        try:
            original = query()
            auto_validate(original, 0)             # never open a gate on an old or already-owned device
            cc(mo, 119, 126)
            opened = True
            cc(mo, 113, 1)
            auto_validate(query(), 1)
            cc(mo, 119, 127)
            until = time.monotonic() + 3
            while not rows and time.monotonic() < until:
                pull()
                time.sleep(.02)
            if not rows:
                raise RuntimeError('부하 보고 없음')
            if which in ('snow', 'all'):
                print('대숲 Snow 준비와 퇴장 측정', flush=True)
                collect(2, 40)
                collect(3, 110)
                if not results[-1]['snow_ghosts_max'] or results[-1]['snow_ghosts_last']:
                    raise RuntimeError('눈 퇴장 경로 미확인: 남은 송이 수 기록을 확인하세요')
            if which in ('sounds', 'all'):
                for state in range(10, 22):
                    print('%s / %s 이펙트 / Tine + Soft Bass' %
                          (SCENES[(state - 10) // 2], '무거운' if state & 1 else '가벼운'), flush=True)
                    collect(state, seconds, keys=True)
            if any(r['xruns_including_transition'] for r in results):
                raise RuntimeError('시험 중 끊김 증가: auto.json을 확인하세요')
        except BaseException as exc:
            error = str(exc) or type(exc).__name__
            raise
        finally:
            try:
                if opened:
                    cc(mo, 113, 0)
                    after = query()
                    auto_validate(after, 0)
                    fields = ('scene', 'mood', 'bass_sound', 'play_sound', 'bpm', 'bass_speed', 'chord',
                              'stopped', 'bypass', 'dirty', 'drone', 'echo', 'rv_type')
                    restored = all(after.get(k) == original.get(k) for k in fields)
                    if not restored:
                        raise RuntimeError('시험 전 설정 복원 응답 불일치')
            except BaseException as exc:
                error = (error + '; ' if error else '') + '복원 확인 실패: ' + str(exc)
            finally:
                try:
                    cc(mo, 119, 0)
                    if opened:
                        cc(mo, 119, 125)
                except Exception as exc:
                    error = (error + '; ' if error else '') + '종료 전송 실패: ' + str(exc)
                (out / 'auto.json').write_text(json.dumps(dict(results=results, restored=restored,
                    error=error, session_started=opened, original=original, rows=rows, status=replies), ensure_ascii=False, indent=2))
                print('자동 시험 기록:', out / 'auto.json', '복원 확인: ' + str(restored) if opened else '시작 전 중단', flush=True)
    if error:
        raise RuntimeError(error)
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--secs", type=float)
    ap.add_argument("--fx", type=int, default=0, choices=(0, 1, 2))
    ap.add_argument("--snd", type=int, default=0, choices=(0, 1, 2, 3))
    ap.add_argument("--matrix", action="store_true")
    ap.add_argument("--ui", action="store_true")
    ap.add_argument("--scenes", action="store_true")
    ap.add_argument("--auto", choices=("snow", "sounds", "all"), help="개발 펌웨어의 임시 조건 시험, 종료/통신 중단 시 복원")
    ap.add_argument("--out")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--rest", action="store_true")
    ap.add_argument("--no-audio", action="store_true")
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return 0
    if a.auto and (a.matrix or a.ui or a.scenes or a.fx or a.snd or a.rest):
        ap.error("--auto는 다른 시험 조건 옵션과 함께 쓸 수 없습니다")
    if a.auto and a.secs is not None and not 65 <= a.secs <= 600:
        ap.error("--auto의 --secs는 긴 구절 확인을 위해 65~600초입니다")
    import mido
    secs = a.secs or (20.0 if a.matrix or a.ui or a.scenes else 60.0)
    out_dir = a.out or os.path.join("build", "loadtest", time.strftime("%Y%m%d-%H%M%S"))
    os.makedirs(out_dir, exist_ok=True)
    PORT = next((p for p in PORTS if p in mido.get_output_names() and p in mido.get_input_names()), None)
    if PORT is None:
        print("FM-1 MIDI 포트(%s)가 없음: USB 데이터 선으로 맥에 바로" % " · ".join(PORTS), file=sys.stderr)
        return 3
    if a.auto:
        try:
            return run_auto(PORT, out_dir, a.auto, a.secs or 65)
        except (RuntimeError, KeyboardInterrupt) as exc:
            print(str(exc) or "시험 중단", file=sys.stderr)
            return 2
    quick = a.matrix or a.ui or a.scenes
    idx = None if a.no_audio or quick else find_audio_index()
    if idx is None and not (a.no_audio or quick):
        print("USB 오디오(%s)가 없음: 숫자만 기록" % " · ".join(AUDIO), file=sys.stderr)
    rows, lock, cur = [], threading.Lock(), {}
    t0 = time.time()

    def on_msg(msg):
        if msg.type == "control_change" and msg.channel == 15 and msg.control in NAMES:
            with lock:
                cur[NAMES[msg.control]] = msg.value
                if msg.control == 27:               # (the last of a second's eight)
                    r = dict(cur)
                    r["t"] = round(time.time() - t0, 1)
                    r["xruns"] = r.get("xr_hi", 0) * 128 + r.get("xr_lo", 0)
                    rows.append(r)

    def take():
        with lock:
            got = list(rows)
            rows.clear()
        return got

    def measure(mo, label, fx, snd, rest):
        cc(mo, 118, fx | snd << 2)
        time.sleep(2.0)
        cc(mo, 119, 127)                            # (the peaks cleared, the readout on)
        take()
        play(mo, secs, rest)
        time.sleep(1.5)
        got = take()
        every.extend(got)
        st = stats(got)
        table.append((label, st))
        print(label, st, flush=True)
        return got

    wav = os.path.join(out_dir, "noeulim.wav")
    lines, table, every = [], [], []
    with mido.open_output(PORT) as mo, mido.open_input(PORT, callback=on_msg):
        mo.send(mido.Message("start"))
        cc(mo, 119, 126)                            # (the panel and the test settings open, this USB only)
        try:
            if a.ui:
                for label, fx, pages, chord in (("화면 전환만", 1, True, 0), ("건반 코드만", 1, False, 4),
                                                ("전환 + 코드", 1, True, 4), ("전환 + 코드, 무거운 이펙트", 2, True, 4)):
                    cc(mo, 118, fx)
                    cc(mo, 115, chord)
                    time.sleep(2.0)
                    cc(mo, 119, 127)
                    take()
                    panel(mo, secs, pages, chord)
                    time.sleep(1.5)
                    got = take()
                    every += got
                    st = stats(got)
                    table.append((label, st))
                    print(label, st, flush=True)
            elif a.scenes:                          # (every scene: dry and still, heavy and played; then back)
                cc(mo, 119, 127)
                time.sleep(1.5)
                start = cur.get("scene")            # (the scene the device was on: back to it at the end)
                print("처음 장면:", SCENES[start % 6] if start is not None else "모름", flush=True)
                for sc in range(len(SCENES)):
                    cc(mo, 118, 0)                  # (the test settings back before the scene changes)
                    cc(mo, 117, 6)                  # (HOME: the scene changes on the first screen only)
                    cc(mo, 114, sc)
                    time.sleep(4.0)                 # (the scene loads; the old one's notes held 2 s)
                    for fx, rest in ((1, True), (2, False)):
                        got = measure(mo, "%s, 이펙트 %s, %s" % (SCENES[sc], "없음" if fx == 1 else "무거움",
                                                                "연주 없음" if rest else "MIDI 연주"), fx, 1, rest)
                        seen = [r["scene"] for r in got if "scene" in r]
                        if seen and seen[-1] != sc:
                            print("장면이 넘어가지 않음: %s 대신 %s" % (SCENES[sc], SCENES[seen[-1] % 6]), file=sys.stderr)
                cc(mo, 118, 0)
                if start is not None:
                    cc(mo, 117, 6)
                    cc(mo, 114, start)
            elif a.matrix:
                FX, SND = {1: "없음", 2: "무거움"}, {1: "장면 원래", 2: "Metal", 3: "위상 왜곡"}
                for fx in (1, 2):
                    for snd in (1, 2, 3):
                        for rest in (True, False):
                            measure(mo, "이펙트 %s, 악기 %s, %s" % (FX[fx], SND[snd], "연주 없음" if rest else "MIDI 연주"),
                                    fx, snd, rest)
            else:
                rec = None if idx is None else subprocess.Popen(
                    ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "avfoundation", "-i", ":" + idx,
                     "-t", str(secs + 2), "-ac", "2", "-ar", "44100", wav])
                if a.fx or a.snd:
                    cc(mo, 118, a.fx | a.snd << 2)
                    time.sleep(2.0)
                cc(mo, 119, 127)
                take()
                play(mo, secs, a.rest)
                time.sleep(1.5)
                every = take()
                table.append(("이번 시험", stats(every)))
                if rec:
                    try:
                        rec.wait(timeout=15)        # (it records secs + 2: past that, stuck, as without the
                    except subprocess.TimeoutExpired:   # microphone permission)
                        rec.kill()
                        rec.wait()
        finally:
            if a.ui:
                cc(mo, 115, 0)
                cc(mo, 117, 6)                      # (HOME: the first screen)
            cc(mo, 119, 0)
            cc(mo, 118, 0)                          # (the device's own settings back)
            cc(mo, 119, 125)                        # (shut again)
    keys = ["t", "cpu", "peak", "mx", "xruns", "voices", "fps", "saves"]
    with open(os.path.join(out_dir, "load.csv"), "w") as f:
        f.write(",".join(keys) + "\n")
        for r in every:
            f.write(",".join(str(r.get(k, "")) for k in keys) + "\n")
    lines.append("| 조건 | CPU 평균 | CPU 최고 | MX 최고 | 끊김 | 보이스 최고 | 초당 화면 최저 | 가장 느린 한 번: 명령/보이스/나머지 (보이스) |")
    lines.append("| --- | --- | --- | --- | --- | --- | --- | --- |")
    for label, st in table:
        if st:
            lines.append("| %s | %d | %d | %d | %d | %d | %d | %s |" % (label, st["cpu"], st["peak"], st["mx"], st["xruns"],
                                                                     st["voices"], st["fps"], st["slow"]))
        else:
            lines.append("| %s | 부하 숫자가 오지 않음(개발 빌드가 아니거나 묶음 26 전) |" % label)
    lines.append("(MX는 127에서 멈춤: 127이면 127 이상)")
    if not (a.matrix or a.ui) and idx is not None:
        try:
            with wave.open(wav) as w:
                x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2)
                rep, clk = analyse(x, w.getframerate())
            lines.append("녹음 %.1f초: 되풀이된 묶음 %d곳, 튐 %d곳 (참고)" % (len(x) / 44100, len(rep), len(clk)))
            lines += ["  되풀이 %.2f초" % t for t in rep[:20]] + ["  튐 %.2f초" % t for t in clk[:20]]
        except (OSError, EOFError, wave.Error) as e:
            lines.append("녹음을 읽지 못함: %s" % e)
    text = "\n".join(lines) + "\n"
    open(os.path.join(out_dir, "summary.txt"), "w").write(text)
    print(text + "결과: " + out_dir)
    return 0


if __name__ == "__main__":
    sys.exit(main())
