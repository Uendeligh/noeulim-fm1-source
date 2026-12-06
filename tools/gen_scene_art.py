#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""6개 수묵담채 배경 시안(01_sunset.png .. 06_grove.png)과 5색 레이어 판(layer/01_sunset.png ..)을
180x105 / 5-뱅크(48색)로 양자화하고 행 단위 수평 차분 + 정규 허프만(최대 15비트)으로
압축하여 firmware/src/app/scene_art.h를 생성한다.

사용법:
  build/venv/bin/python tools/gen_scene_art.py [firmware/src/app/scene_art.h]
"""
import sys
from pathlib import Path
from PIL import Image

SC_ART_W = 180
SC_ART_H = 105
SC_ART_NC = 48
SC_ART_NLAYER = 5
SC_ART_BANK0 = (0, 12, 22, 32, 44)
SC_ART_BANKN = (12, 10, 10, 12, 4)
MAX_BITS = 15
MAX_TOTAL_BYTES = 80 * 1024

LAYER_COLORS = (
    (0xE8, 0xE0, 0xD4),  # 0: SC_L_SKY
    (0x9B, 0xB0, 0xC4),  # 1: SC_L_FAR
    (0x7F, 0x9A, 0x8A),  # 2: SC_L_MID
    (0x3A, 0x34, 0x2C),  # 3: SC_L_NEAR
    (0xC4, 0x5A, 0x3A),  # 4: SC_L_ACC
)
LAYER_NAMES = ("SKY", "FAR", "MID", "NEAR", "ACC")
LAYER_COLOR_MAP = {rgb: idx for idx, rgb in enumerate(LAYER_COLORS)}

IMG_DIR = Path("docs/img/scene_redesign_damchae")
LAYER_DIR = IMG_DIR / "layer"
INPAINT_DIR = IMG_DIR / "inpaint"
INPAINT_LAYER_DIR = INPAINT_DIR / "layer"
SCENE_FILES = [
    ("01_sunset.png", "Sunset"),
    ("02_snow.png", "Snow"),
    ("03_aurora.png", "Aurora"),
    ("04_rain.png", "Rain"),
    ("05_willow.png", "Willow"),
    ("06_grove.png", "Grove"),
]


def crop_12_7(img: Image.Image) -> Image.Image:
    """이미지를 중앙 12:7 비율로 크롭한다."""
    w, h = img.size
    if w * 7 > h * 12:
        cw = int(round(h * 12 / 7))
        ch = h
    else:
        cw = w
        ch = int(round(w * 7 / 12))
    left = (w - cw) // 2
    top = (h - ch) // 2
    return img.crop((left, top, left + cw, top + ch))


def load_layer_map(layer_path: Path):
    """5색 플랫 레이어 판을 crop_12_7 + NEAREST 리사이즈하여 180x105 레이어 ID 배열(0..4)로 반환한다."""
    if not layer_path.exists():
        sys.exit(f"레이어 판 없음: {layer_path}")
    lay_img = Image.open(layer_path).convert("RGB")
    lay_cropped = crop_12_7(lay_img)
    lay_resized = lay_cropped.resize((SC_ART_W, SC_ART_H), Image.Resampling.NEAREST)
    raw = lay_resized.tobytes()
    labels = [0] * (SC_ART_W * SC_ART_H)
    for i in range(SC_ART_W * SC_ART_H):
        rgb = (raw[i * 3], raw[i * 3 + 1], raw[i * 3 + 2])
        lbl = LAYER_COLOR_MAP.get(rgb)
        if lbl is None:
            sys.exit(
                f"레이어 판에 5색 외 픽셀 발견 ({layer_path}): "
                f"rgb=#{rgb[0]:02X}{rgb[1]:02X}{rgb[2]:02X} (안티앨리어싱 금지)"
            )
        labels[i] = lbl
    return labels


def quantize_banked(img: Image.Image, labels):
    """5개 레이어 마스크별로 MEDIANCUT(무디더) 양자화 후 각 뱅크 안에서 휘도 오름차순 정렬한다."""
    rgb_bytes = img.convert("RGB").tobytes()
    n_px = SC_ART_W * SC_ART_H
    assert len(labels) == n_px

    full_pal = [(0, 0, 0)] * SC_ART_NC
    px = [0] * n_px
    layer_counts = [0] * SC_ART_NLAYER

    for b in range(SC_ART_NLAYER):
        bank_lo = SC_ART_BANK0[b]
        bank_n = SC_ART_BANKN[b]
        idxs = [i for i, l in enumerate(labels) if l == b]
        layer_counts[b] = len(idxs)
        if not idxs:
            fallback = LAYER_COLORS[b]
            for j in range(bank_n):
                full_pal[bank_lo + j] = fallback
            continue

        # 해당 뱅크 픽셀만 1행 이미지로 모아 MEDIANCUT 무디더 양자화
        buf = bytearray(len(idxs) * 3)
        for k, idx in enumerate(idxs):
            off_src = idx * 3
            off_dst = k * 3
            buf[off_dst : off_dst + 3] = rgb_bytes[off_src : off_src + 3]
        strip = Image.frombytes("RGB", (len(idxs), 1), bytes(buf))
        q = strip.quantize(
            colors=bank_n,
            method=Image.Quantize.MEDIANCUT,
            dither=Image.Dither.NONE,
        )
        raw_pal = q.getpalette() or []
        raw_qpx = q.tobytes()
        used_max = max(raw_qpx) + 1
        pal = []
        for i in range(bank_n):
            src_i = i if i < used_max else used_max - 1
            off = src_i * 3
            if off + 2 < len(raw_pal):
                pal.append((raw_pal[off], raw_pal[off + 1], raw_pal[off + 2]))
            else:
                pal.append(LAYER_COLORS[b])

        # 뱅크 안에서 휘도 오름차순 (local 0 = 어두움, bank_n-1 = 밝음)
        order = sorted(
            range(bank_n),
            key=lambda i: (299 * pal[i][0] + 587 * pal[i][1] + 114 * pal[i][2], pal[i], i),
        )
        remap = [0] * bank_n
        for new_i, old_i in enumerate(order):
            remap[old_i] = new_i
            full_pal[bank_lo + new_i] = pal[old_i]

        for k, idx in enumerate(idxs):
            px[idx] = bank_lo + remap[raw_qpx[k]]

    # ACC(레이어 4) 무게중심 계산 (240x140 기준 정수)
    acc_xs = [i % SC_ART_W for i, l in enumerate(labels) if l == 4]
    acc_ys = [i // SC_ART_W for i, l in enumerate(labels) if l == 4]
    if acc_xs:
        acc_x = int(round((sum(acc_xs) / len(acc_xs)) * 240.0 / SC_ART_W))
        acc_y = int(round((sum(acc_ys) / len(acc_ys)) * 140.0 / SC_ART_H))
        acc_x = max(0, min(239, acc_x))
        acc_y = max(0, min(139, acc_y))
    else:
        acc_x, acc_y = 120, 70

    return full_pal, px, layer_counts, (acc_x, acc_y)


def package_merge_lengths(freqs, max_bits=MAX_BITS):
    """Package-Merge 알고리즘으로 최대 max_bits 이하의 최적 허프만 비트 길이를 구한다."""
    n_sym = len(freqs)
    active = [(f, s) for s, f in enumerate(freqs) if f > 0]
    lengths = [0] * n_sym
    if not active:
        return lengths
    if len(active) == 1:
        lengths[active[0][1]] = 1
        return lengths

    items = sorted([(f, [s]) for f, s in active], key=lambda x: x[0])
    prev = []
    for _ in range(max_bits - 1):
        cur = sorted(prev + items, key=lambda x: x[0])
        prev = [
            (cur[i][0] + cur[i + 1][0], cur[i][1] + cur[i + 1][1])
            for i in range(0, len(cur) - 1, 2)
        ]
    final = sorted(prev + items, key=lambda x: x[0])
    for _, syms in final[: 2 * len(active) - 2]:
        for s in syms:
            lengths[s] += 1

    assert all(0 <= l <= max_bits for l in lengths)
    kraft = sum(1 << (max_bits - l) for l in lengths if l > 0)
    assert kraft == (1 << max_bits), f"Kraft sum mismatch: {kraft}"
    return lengths


def canonical_codes(lengths):
    """비트 길이 배열로부터 정규 허프만 부호(MSB-first)를 생성한다."""
    bl_count = [0] * (MAX_BITS + 1)
    for l in lengths:
        if l > 0:
            bl_count[l] += 1
    next_code = [0] * (MAX_BITS + 1)
    code = 0
    for bits in range(1, MAX_BITS + 1):
        code = (code + bl_count[bits - 1]) << 1
        next_code[bits] = code
    codes = [0] * len(lengths)
    for sym, l in enumerate(lengths):
        if l > 0:
            codes[sym] = next_code[l]
            next_code[l] += 1
    return codes


def encode_pixels(px):
    """행 단위 수평 차분 + 정규 허프만으로 픽셀 배열을 압축한다."""
    deltas = []
    for y in range(SC_ART_H):
        row_off = y * SC_ART_W
        prev = 0
        for x in range(SC_ART_W):
            cur = px[row_off + x]
            d = (cur - prev) % SC_ART_NC
            deltas.append(d)
            prev = cur

    freqs = [0] * SC_ART_NC
    for d in deltas:
        freqs[d] += 1
    lengths = package_merge_lengths(freqs, MAX_BITS)
    codes = canonical_codes(lengths)

    out = bytearray()
    acc = 0
    nbits = 0
    for d in deltas:
        l = lengths[d]
        c = codes[d]
        acc = (acc << l) | c
        nbits += l
        while nbits >= 8:
            nbits -= 8
            out.append((acc >> nbits) & 0xFF)
    if nbits > 0:
        out.append((acc << (8 - nbits)) & 0xFF)
    return lengths, bytes(out)


def decode_pixels(lengths, data):
    """C 디코더(sc_art_decode)와 동일한 로직으로 복원하여 라운드트립 검증에 사용한다."""
    count = [0] * (MAX_BITS + 1)
    for l in lengths:
        if 0 < l <= MAX_BITS:
            count[l] += 1
    offs = [0] * (MAX_BITS + 1)
    s_acc = 0
    for l in range(1, MAX_BITS + 1):
        offs[l] = s_acc
        s_acc += count[l]
    syms = [0] * SC_ART_NC
    for s, l in enumerate(lengths):
        if 0 < l <= MAX_BITS:
            syms[offs[l]] = s
            offs[l] += 1

    pos = 0
    acc = 0
    nbits = 0
    sz = len(data)
    out = [0] * (SC_ART_W * SC_ART_H)

    for y in range(SC_ART_H):
        prev = 0
        row_off = y * SC_ART_W
        for x in range(SC_ART_W):
            code = 0
            first = 0
            idx_sym = 0
            sym = 0
            matched = False
            for l in range(1, MAX_BITS + 1):
                if nbits == 0:
                    if pos >= sz:
                        raise ValueError("Unexpected EOF in bitstream")
                    acc = data[pos]
                    pos += 1
                    nbits = 8
                nbits -= 1
                code = (code << 1) | ((acc >> nbits) & 1)
                if code - first < count[l]:
                    sym = syms[idx_sym + (code - first)]
                    matched = True
                    break
                idx_sym += count[l]
                first = (first + count[l]) << 1
            if not matched:
                raise ValueError("Invalid Huffman code in bitstream")
            p = prev + sym
            if p >= SC_ART_NC:
                p -= SC_ART_NC
            out[row_off + x] = p
            prev = p
    return out


def fmt_bytes(name, data, per=16):
    lines = [f"static const uint8_t {name}[{len(data)}] = {{"]
    for i in range(0, len(data), per):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i : i + per])
        lines.append(f"    {chunk},")
    lines.append("};")
    return lines


def main(out_path: str):
    pals = []
    lens_all = []
    datas = []
    counts_all = []
    acc_xy = []

    for idx, (fname, label) in enumerate(SCENE_FILES):
        img_path = (INPAINT_DIR / fname) if (INPAINT_DIR / fname).exists() else (IMG_DIR / fname)
        layer_path = (
            (INPAINT_LAYER_DIR / fname)
            if (INPAINT_LAYER_DIR / fname).exists()
            else (LAYER_DIR / fname)
        )
        if not img_path.exists():
            sys.exit(f"입력 이미지 없음: {img_path}")
        img = Image.open(img_path)
        cropped = crop_12_7(img)
        resized = cropped.resize((SC_ART_W, SC_ART_H), Image.Resampling.LANCZOS)
        labels = load_layer_map(layer_path)
        pal, px, layer_counts, (ax, ay) = quantize_banked(resized, labels)
        lengths, data = encode_pixels(px)
        assert len(data) <= 65535, f"{fname} 압축 크기 64KB 초과: {len(data)}"

        # 라운드트립 디코딩 검증
        decoded = decode_pixels(lengths, data)
        if decoded != px:
            sys.exit(f"라운드트립 검증 실패: {fname} (장면 {idx})")

        # 디코드된 인덱스가 레이어 판의 뱅크 구간과 100% 일치하는지 검증
        for i, p in enumerate(decoded):
            b = labels[i]
            lo = SC_ART_BANK0[b]
            hi = lo + SC_ART_BANKN[b]
            if not (lo <= p < hi):
                sys.exit(f"뱅크 경계 위반: {fname} px[{i}]={p} not in [{lo},{hi})")

        pals.append(pal)
        lens_all.append(lengths)
        datas.append(data)
        counts_all.append(layer_counts)
        acc_xy.append((ax, ay))

    # C 헤더 생성
    L = [
        "/* SPDX-License-Identifier: GPL-3.0-only */",
        "/* Copyright (C) 2026 Uendeligh */",
        "/* tools/gen_scene_art.py로 자동 생성됨: 직접 편집하지 마세요 */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"#define SC_ART_W {SC_ART_W}",
        f"#define SC_ART_H {SC_ART_H}",
        f"#define SC_ART_NC {SC_ART_NC}",
        f"#define SC_ART_N {len(SCENE_FILES)}",
        f"#define SC_ART_NLAYER {SC_ART_NLAYER}",
        "",
        "static const uint8_t SC_ART_BANK0[SC_ART_NLAYER] = {"
        + ", ".join(str(v) for v in SC_ART_BANK0)
        + "};",
        "static const uint8_t SC_ART_BANKN[SC_ART_NLAYER] = {"
        + ", ".join(str(v) for v in SC_ART_BANKN)
        + "};",
        "static const uint8_t SC_ART_ACC_X[SC_ART_N] = {"
        + ", ".join(str(ax) for ax, _ in acc_xy)
        + "};",
        "static const uint8_t SC_ART_ACC_Y[SC_ART_N] = {"
        + ", ".join(str(ay) for _, ay in acc_xy)
        + "};",
        "",
        "static const uint8_t SC_ART_PAL[SC_ART_N][SC_ART_NC][3] = {",
    ]
    for idx, (_, label) in enumerate(SCENE_FILES):
        L.append(f"    {{ /* {idx}: {label} */")
        pal = pals[idx]
        for i in range(0, SC_ART_NC, 6):
            row = ", ".join(f"{{{r}, {g}, {b}}}" for (r, g, b) in pal[i : i + 6])
            L.append(f"        {row},")
        L.append("    },")
    L.append("};")
    L.append("")

    L.append("static const uint8_t SC_ART_LEN[SC_ART_N][SC_ART_NC] = {")
    for idx, (_, label) in enumerate(SCENE_FILES):
        L.append(f"    {{ /* {idx}: {label} */")
        lengths = lens_all[idx]
        for i in range(0, SC_ART_NC, 16):
            row = ", ".join(f"{v:2d}" for v in lengths[i : i + 16])
            L.append(f"        {row},")
        L.append("    },")
    L.append("};")
    L.append("")

    for idx, data in enumerate(datas):
        L += fmt_bytes(f"SC_ART_DATA_{idx}", data)
        L.append("")

    L.append("static const uint8_t *const SC_ART_DATA[SC_ART_N] = {")
    L.append("    " + ", ".join(f"SC_ART_DATA_{i}" for i in range(len(datas))) + ",")
    L.append("};")
    L.append("static const uint16_t SC_ART_SIZE[SC_ART_N] = {")
    L.append("    " + ", ".join(str(len(d)) for d in datas) + ",")
    L.append("};")

    Path(out_path).write_text("\n".join(L) + "\n", encoding="utf-8")

    # 크기 집계 (플래시 상수 전체: 뱅크/ACC표 + 팔레트 + 길이표 + 압축 스트림 + 포인터/크기표)
    bank_acc_bytes = SC_ART_NLAYER * 2 + len(SCENE_FILES) * 2
    pal_bytes = len(SCENE_FILES) * SC_ART_NC * 3
    len_bytes = len(SCENE_FILES) * SC_ART_NC
    meta_bytes = len(SCENE_FILES) * (4 + 2)  # 32-bit 포인터 + uint16_t 크기
    data_bytes = sum(len(d) for d in datas)
    total_bytes = bank_acc_bytes + pal_bytes + len_bytes + meta_bytes + data_bytes

    print(f"생성 완료: {out_path}")
    print("라운드트립 디코딩 검증: 6/6 장면 100% 바이트 일치 + 뱅크 경계 100% 일치")
    tot_px = SC_ART_W * SC_ART_H
    for idx, (fname, label) in enumerate(SCENE_FILES):
        sz = len(datas[idx])
        bpp = (sz * 8.0) / tot_px
        cnts = counts_all[idx]
        ax, ay = acc_xy[idx]
        layer_str = " ".join(
            f"{LAYER_NAMES[b]}={cnts[b] * 100.0 / tot_px:4.1f}%" for b in range(SC_ART_NLAYER)
        )
        print(
            f"  [{idx}] {label:6s} ({fname}): {sz:6d} B ({sz / 1024:.2f} KB, {bpp:.2f} bpp) | "
            f"{layer_str} | ACC=({ax:3d},{ay:3d})"
        )
    print(
        f"스트림 합계: {data_bytes} B ({data_bytes / 1024:.2f} KB), "
        f"테이블: {bank_acc_bytes + pal_bytes + len_bytes + meta_bytes} B"
    )
    print(f"총 플래시 크기: {total_bytes} B ({total_bytes / 1024:.2f} KB)")
    if total_bytes > MAX_TOTAL_BYTES:
        sys.exit(f"오류: 총 플래시 크기가 한도({MAX_TOTAL_BYTES} B)를 초과했습니다!")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "firmware/src/app/scene_art.h")
