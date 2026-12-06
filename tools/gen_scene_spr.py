#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""4종 수묵담채 히어로 스프라이트(바다 돛단배, 설원 열매 가지, 오로라 나룻배, 버들 나귀 탄 선비)를
원화/원본 배경에서 추출·정규화·양자화(<=7색)하고 RLE 압축하여
firmware/src/app/scene_spr.h 와 검수 시트(스프라이트_검수.png)를 생성한다.

RLE 포맷 (0 = 투명, 1..nc = 팔레트 pal[(idx - 1) * 3 + 0..2]):
  바이트 하나 = (run << 3) | (idx & 7), run = 1..31 (32 이상은 분할)

사용법:
  build/venv/bin/python tools/gen_scene_spr.py [firmware/src/app/scene_spr.h]
"""
import math
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

BASE_DIR = Path("docs/img/scene_redesign_damchae")
SPR_DIR = BASE_DIR / "sprites"
RAW_DIR = SPR_DIR / "raw"
INP_DIR = BASE_DIR / "inpaint"

MAX_TOTAL_BYTES = 12 * 1024

C_NEAR = np.array([0x3A, 0x34, 0x2C], dtype=np.uint8)
C_ACC = np.array([0xC4, 0x5A, 0x3A], dtype=np.uint8)


def remove_white_bg(rgb: np.ndarray, thresh_sum: int = 735, soft_lo: int = 690) -> np.ndarray:
    """순수 흰 배경(#FFFFFF 근처)을 투명 알파로 분리한다."""
    s = rgb.astype(np.int32).sum(axis=-1)
    # 채도가 있는 픽셀(주홍·옥색 등)은 밝아도 보존
    sat = rgb.max(axis=-1).astype(np.int32) - rgb.min(axis=-1).astype(np.int32)
    alpha = np.full(rgb.shape[:2], 255, dtype=np.uint8)
    bg = (s >= thresh_sum) & (sat < 18)
    alpha[bg] = 0
    soft = (~bg) & (s > soft_lo) & (sat < 22)
    if np.any(soft):
        t = (thresh_sum - s[soft]).astype(np.float32) / max(1, (thresh_sum - soft_lo))
        alpha[soft] = np.clip(np.round(t * 255.0), 0, 255).astype(np.uint8)
    return np.dstack([rgb, alpha])


def crop_rgba_tight(rgba: np.ndarray, alpha_thr: int = 24, pad: int = 0) -> np.ndarray:
    """알파가 alpha_thr 이상인 픽셀의 바운딩박스로 크롭한다."""
    ys, xs = np.where(rgba[..., 3] >= alpha_thr)
    if len(xs) == 0:
        return rgba
    h, w = rgba.shape[:2]
    x0 = max(0, int(xs.min()) - pad)
    x1 = min(w, int(xs.max()) + 1 + pad)
    y0 = max(0, int(ys.min()) - pad)
    y1 = min(h, int(ys.max()) + 1 + pad)
    return rgba[y0:y1, x0:x1]


def resize_rgba_premul(rgba: np.ndarray, tw: int, th: int, alpha_cut: int = 96) -> np.ndarray:
    """프리멀티플라이드 알파로 LANCZOS 리사이즈 후 깔끔한 이진 알파로 복원한다."""
    a = rgba[..., 3:4].astype(np.float32) / 255.0
    rgb = rgba[..., :3].astype(np.float32) * a
    # Pillow LANCZOS로 각 채널 리샘플링
    ch = []
    for c in range(3):
        im = Image.fromarray(np.clip(rgb[..., c], 0, 255).astype(np.uint8), mode="L")
        ch.append(np.array(im.resize((tw, th), Image.Resampling.LANCZOS), dtype=np.float32))
    aim = Image.fromarray(rgba[..., 3], mode="L")
    ares = np.array(aim.resize((tw, th), Image.Resampling.LANCZOS), dtype=np.float32)

    out = np.zeros((th, tw, 4), dtype=np.uint8)
    mask = ares >= alpha_cut
    if np.any(mask):
        af = np.maximum(ares[mask] / 255.0, 1e-4)
        for c in range(3):
            out[..., c][mask] = np.clip(np.round(ch[c][mask] / af), 0, 255).astype(np.uint8)
        out[..., 3][mask] = 255
    return out


def fit_canvas(rgba: np.ndarray, tw: int, th: int, align_x: str = "center", align_y: str = "bottom",
               margin_x: int = 1, margin_y: int = 1, alpha_cut: int = 90) -> np.ndarray:
    """비율을 유지하며 (tw, th) 캔버스 안에 배치한다."""
    h, w = rgba.shape[:2]
    avail_w = max(1, tw - margin_x * 2)
    avail_h = max(1, th - margin_y * 2)
    scale = min(avail_w / w, avail_h / h)
    nw = max(1, int(round(w * scale)))
    nh = max(1, int(round(h * scale)))
    small = resize_rgba_premul(rgba, nw, nh, alpha_cut=alpha_cut)

    canvas = np.zeros((th, tw, 4), dtype=np.uint8)
    if align_x == "center":
        ox = (tw - nw) // 2
    elif align_x == "right":
        ox = tw - nw - margin_x
    else:
        ox = margin_x

    if align_y == "bottom":
        oy = th - nh - margin_y
    elif align_y == "center":
        oy = (th - nh) // 2
    else:
        oy = margin_y

    ox = max(0, min(tw - nw, ox))
    oy = max(0, min(th - nh, oy))
    canvas[oy : oy + nh, ox : ox + nw] = small
    return canvas


def build_sea_boat_frames():
    """01. 노을 바다 전통 수묵 돛단배: 24x18 px, 3프레임 (좌/중/우 미세 흔들림), 6색."""
    src = np.array(Image.open(RAW_DIR / "sea_boat.png").convert("RGB"))
    rgba = crop_rgba_tight(remove_white_bg(src, thresh_sum=740, soft_lo=700), alpha_thr=25, pad=40)
    pil_base = Image.fromarray(rgba, mode="RGBA")

    tw, th = 24, 18
    frames = []
    # 프레임 0: 중립, 프레임 1: 좌 기울임(-5도), 프레임 2: 우 기울임(+5도)
    for ang, dy in ((0.0, 0), (-5.0, 0), (5.0, 0)):
        rot = pil_base.rotate(ang, resample=Image.Resampling.BICUBIC, expand=True)
        arr = crop_rgba_tight(np.array(rot), alpha_thr=25, pad=4)
        # 24x18에 배치 (가는 돛대와 깃발이 살아나도록 alpha_cut=70)
        f = fit_canvas(arr, tw, th, align_x="center", align_y="bottom", margin_x=1, margin_y=0, alpha_cut=68)
        if dy != 0:
            f = np.roll(f, dy, axis=0)
        frames.append(f)
    return frames


def build_snow_berry_frames():
    """02. 설원 우하단 붉은 열매 가지: 48x28 px, 3프레임 (정지/오른쪽 휨/왼쪽 휨), 7색."""
    orig = np.array(Image.open(BASE_DIR / "02_snow.png").convert("RGB"))
    lay = np.array(Image.open(BASE_DIR / "layer" / "02_snow.png").convert("RGB"))
    yy, xx = np.indices(orig.shape[:2])
    is_near = np.all(lay == C_NEAR, axis=-1)
    is_acc = np.all(lay == C_ACC, axis=-1)
    obj = (xx >= 1185) & (yy >= 580) & (is_near | is_acc)

    # 가는 가지가 축소 시 끊기지 않도록 NEAR/ACC 마스크를 아주 살짝(2px) 팽창
    obj_dil = np.array(Image.fromarray((obj.astype(np.uint8) * 255)).filter(ImageFilter.MaxFilter(5))) > 0
    # 팽창된 픽셀 중 실제 배경 한지(너무 밝은 픽셀)는 제외하여 깔끔한 먹선만 유지
    lum = orig.astype(np.int32).sum(axis=-1)
    keep = obj | (obj_dil & (lum < 640))

    rgba = np.zeros((orig.shape[0], orig.shape[1], 4), dtype=np.uint8)
    rgba[..., :3] = orig
    rgba[keep, 3] = 255
    # ACC(붉은 열매) 픽셀은 살짝 채도를 지켜 축소 시에도 또렷하게
    acc_m = (xx >= 1185) & (yy >= 580) & is_acc
    rgba[acc_m, 3] = 255

    # 크롭 (우하단 코너까지 포함하여 피벗 고정)
    ys, xs = np.where(keep)
    x0, x1 = int(xs.min()), orig.shape[1]
    y0, y1 = int(ys.min()), orig.shape[0]
    crop = rgba[y0:y1, x0:x1]
    acc_crop = acc_m[y0:y1, x0:x1]

    tw, th = 48, 28
    # 고해상도에서 피벗(우하단) 기준 전단(shear) 변형 후 축소 -> 붓결 부드럽게 유지
    ch, cw = crop.shape[:2]
    pad_l, pad_r, pad_t = 60, 40, 24
    big = np.zeros((ch + pad_t, cw + pad_l + pad_r, 4), dtype=np.uint8)
    big[pad_t : pad_t + ch, pad_l : pad_l + cw] = crop
    big_acc = np.zeros((ch + pad_t, cw + pad_l + pad_r), dtype=np.uint8)
    big_acc[pad_t : pad_t + ch, pad_l : pad_l + cw] = acc_crop.astype(np.uint8) * 255

    bh, bw = big.shape[:2]
    frames = []
    # 0: 정지, 1: 오른쪽 휨, 2: 왼쪽 휨
    for shear_px, droop_px in ((0.0, 0.0), (42.0, 14.0), (-42.0, -10.0)):
        warped = np.zeros_like(big)
        warped_acc = np.zeros_like(big_acc)
        # 행 y마다 우하단(y=bh-1)으로부터의 높이 비율 t = (bh - 1 - y) / bh
        for y in range(bh):
            t = ((bh - 1 - y) / float(bh)) ** 1.35
            dx = int(round(shear_px * t))
            dy = int(round(droop_px * t))
            sy = y - dy
            if 0 <= sy < bh:
                if dx >= 0:
                    if dx < bw:
                        warped[y, dx:] = big[sy, : bw - dx]
                        warped_acc[y, dx:] = big_acc[sy, : bw - dx]
                else:
                    adx = -dx
                    if adx < bw:
                        warped[y, : bw - adx] = big[sy, adx:]
                        warped_acc[y, : bw - adx] = big_acc[sy, adx:]

        # 축소 (가는 가지 보존을 위해 alpha_cut=52)
        small = resize_rgba_premul(warped, tw, th, alpha_cut=52)
        # 상단/외곽의 1~2px 고립 노이즈 점 제거 (8-이웃 중 1개 이하인 고립 픽셀)
        m_op = small[..., 3] >= 128
        nbr = np.zeros_like(m_op, dtype=np.int32)
        for dy2 in (-1, 0, 1):
            for dx2 in (-1, 0, 1):
                if dy2 == 0 and dx2 == 0:
                    continue
                ys0 = max(0, -dy2); ys1 = th - max(0, dy2)
                xs0 = max(0, -dx2); xs1 = tw - max(0, dx2)
                nbr[ys0 + dy2 : ys1 + dy2, xs0 + dx2 : xs1 + dx2] += m_op[ys0:ys1, xs0:xs1]
        speck = m_op & (nbr <= 1)
        small[speck] = 0
        # 열매(ACC) 픽셀이 축소 시 희미해지지 않도록 주홍색 보강
        acc_s = np.array(Image.fromarray(warped_acc, mode="L").resize((tw, th), Image.Resampling.LANCZOS))
        berry_px = acc_s >= 42
        if np.any(berry_px):
            small[berry_px, 0] = 192
            small[berry_px, 1] = 68
            small[berry_px, 2] = 44
            small[berry_px, 3] = 255
        frames.append(small)
    return frames


def build_au_boat_frames():
    """03. 오로라 좌측 나룻배·등불: 44x20 px, 4프레임 (출렁임 기울기 + 등불 흔들림), 7색."""
    orig = np.array(Image.open(BASE_DIR / "03_aurora.png").convert("RGB"))
    lay = np.array(Image.open(BASE_DIR / "layer" / "03_aurora.png").convert("RGB"))
    yy, xx = np.indices(orig.shape[:2])
    is_near = np.all(lay == C_NEAR, axis=-1)
    is_acc = np.all(lay == C_ACC, axis=-1)
    # 말뚝/줄 제외, 나룻배+등불만 추출 (x >= 260)
    boat_m = (xx >= 260) & (xx <= 530) & (yy >= 680) & (yy <= 815) & (is_near | is_acc)

    rgba = np.zeros((orig.shape[0], orig.shape[1], 4), dtype=np.uint8)
    rgba[..., :3] = orig
    rgba[boat_m, 3] = 255
    acc_m = (xx >= 260) & (xx <= 530) & (yy >= 680) & (yy <= 815) & is_acc

    ys, xs = np.where(boat_m)
    x0, x1 = int(xs.min()) - 8, int(xs.max()) + 9
    y0, y1 = int(ys.min()) - 8, int(ys.max()) + 9
    crop = rgba[y0:y1, x0:x1]
    acc_crop = (acc_m[y0:y1, x0:x1].astype(np.uint8)) * 255

    pil_boat = Image.fromarray(crop, mode="RGBA")
    pil_acc = Image.fromarray(acc_crop, mode="L")

    tw, th = 44, 20
    frames = []
    # 0: 정지, 1: 좌 기울임(-4도), 2: 1px 출렁 내려감, 3: 우 기울임(+4도)
    for ang, dy, lx in ((0.0, 0, 0), (-4.0, 0, -1), (0.0, 1, 0), (4.0, 0, 1)):
        rot_b = pil_boat.rotate(ang, resample=Image.Resampling.BICUBIC, expand=True)
        rot_a = pil_acc.rotate(ang, resample=Image.Resampling.BICUBIC, expand=True)
        arr_b = np.array(rot_b)
        arr_a = np.array(rot_a)

        # 동일 바운딩박스 기준 크롭
        ys2, xs2 = np.where(arr_b[..., 3] >= 25)
        bx0, bx1 = int(xs2.min()), int(xs2.max()) + 1
        by0, by1 = int(ys2.min()), int(ys2.max()) + 1
        cb = arr_b[by0:by1, bx0:bx1]
        ca = arr_a[by0:by1, bx0:bx1]

        # 44x20 캔버스에 맞춤
        h, w = cb.shape[:2]
        scale = min((tw - 2) / w, (th - 2) / h)
        nw = max(1, int(round(w * scale)))
        nh = max(1, int(round(h * scale)))
        sb = resize_rgba_premul(cb, nw, nh, alpha_cut=76)
        sa = np.array(Image.fromarray(ca, mode="L").resize((nw, nh), Image.Resampling.LANCZOS))

        canvas = np.zeros((th, tw, 4), dtype=np.uint8)
        ox = (tw - nw) // 2
        oy = max(0, min(th - nh, th - nh - 1 + dy))
        canvas[oy : oy + nh, ox : ox + nw] = sb

        # 주홍 등불 픽셀 보강 (+ 미세 흔들림 lx)
        acc_canvas = np.zeros((th, tw), dtype=np.uint8)
        acc_canvas[oy : oy + nh, ox : ox + nw] = sa
        if lx != 0:
            acc_canvas = np.roll(acc_canvas, lx, axis=1)
        lantern = acc_canvas >= 64
        if np.any(lantern):
            canvas[lantern, 0] = 206
            canvas[lantern, 1] = 66
            canvas[lantern, 2] = 42
            canvas[lantern, 3] = 255
        frames.append(canvas)
    return frames


def build_wo_rider_frames():
    """05. 봄 버들 나귀 탄 선비: 36x32 px, 5프레임 (걷기 4 + 멈춰 올려다보기 1), 7색."""
    src = np.array(Image.open(RAW_DIR / "wo_rider.png").convert("RGB"))
    rgba_all = remove_white_bg(src, thresh_sum=732, soft_lo=685)

    # 수평 투영으로 5개 프레임 자동 분리
    col_any = (rgba_all[..., 3] >= 30).any(axis=0)
    segs = []
    in_seg = False
    for x, v in enumerate(col_any):
        if v and not in_seg:
            s = x
            in_seg = True
        elif not v and in_seg:
            if x - s > 20:
                segs.append((s, x))
            in_seg = False
    if in_seg and len(col_any) - s > 20:
        segs.append((s, len(col_any)))
    assert len(segs) == 5, f"wo_rider 프레임 분리 실패: {len(segs)}개 ({segs})"

    # 모든 프레임에 동일한 스케일 적용 (최대 높이 기준)하여 키가 들쭉날쭉하지 않게 정렬
    crops = []
    max_w, max_h = 0, 0
    for x0, x1 in segs:
        sub = crop_rgba_tight(rgba_all[:, x0:x1], alpha_thr=25, pad=2)
        crops.append(sub)
        max_h = max(max_h, sub.shape[0])
        max_w = max(max_w, sub.shape[1])

    tw, th = 36, 32
    scale = min((tw - 2) / max_w, (th - 1) / max_h)

    frames = []
    for sub in crops:
        h, w = sub.shape[:2]
        nw = max(1, int(round(w * scale)))
        nh = max(1, int(round(h * scale)))
        small = resize_rgba_premul(sub, nw, nh, alpha_cut=82)
        canvas = np.zeros((th, tw, 4), dtype=np.uint8)
        ox = (tw - nw) // 2
        oy = th - nh  # 발굽 바닥 기준선 정렬
        canvas[oy : oy + nh, ox : ox + nw] = small
        frames.append(canvas)
    return frames


def quantize_sprite_frames(frames, max_colors: int, protect_red: bool = True):
    """스프라이트 프레임 리스트를 공통 팔레트(<=max_colors, 최대 7색)로 양자화한다.
    반환: pal (list of (r,g,b), len=nc), indexed_frames (각 h*w list, 0=투명, 1..nc=팔레트)
    """
    assert 1 <= max_colors <= 7
    # 모든 불투명 픽셀 수집
    opaque_rgbs = []
    for f in frames:
        m = f[..., 3] >= 128
        if np.any(m):
            opaque_rgbs.append(f[..., :3][m])
    all_rgb = np.concatenate(opaque_rgbs, axis=0)

    # 주홍 포인트 보호 (R - B >= 30 and R >= 120)
    red_mask = (all_rgb[:, 0].astype(np.int32) - all_rgb[:, 2].astype(np.int32) >= 30) & (all_rgb[:, 0] >= 120)
    has_red = protect_red and int(red_mask.sum()) >= 2

    pal = []
    if has_red:
        n_red = 1
        n_main = max_colors - n_red
        red_rgb = all_rgb[red_mask]
        main_rgb = all_rgb[~red_mask]
        # 주홍 대표색 (중앙값)
        rc = tuple(int(round(np.median(red_rgb[:, c]))) for c in range(3))
        pal.append(rc)
    else:
        n_main = max_colors
        main_rgb = all_rgb

    if len(main_rgb) > 0 and n_main > 0:
        strip = Image.fromarray(main_rgb.reshape(1, -1, 3), mode="RGB")
        q = strip.quantize(colors=n_main, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        raw_pal = q.getpalette() or []
        used = sorted(set(q.tobytes()))
        for idx in used[:n_main]:
            off = idx * 3
            pal.append((raw_pal[off], raw_pal[off + 1], raw_pal[off + 2]))

    # 휘도 오름차순 정렬 (주홍은 맨 뒤로 두어 깔끔하게 정리)
    if has_red:
        red_col = pal[0]
        rest = sorted(pal[1:], key=lambda c: 299 * c[0] + 587 * c[1] + 114 * c[2])
        pal = rest + [red_col]
    else:
        pal = sorted(pal, key=lambda c: 299 * c[0] + 587 * c[1] + 114 * c[2])

    pal_arr = np.array(pal, dtype=np.int32)  # (nc, 3)
    nc = len(pal)
    assert 1 <= nc <= max_colors

    indexed_frames = []
    for f in frames:
        h, w = f.shape[:2]
        out = np.zeros((h, w), dtype=np.uint8)
        m = f[..., 3] >= 128
        if np.any(m):
            pts = f[..., :3][m].astype(np.int32)  # (N, 3)
            # 유클리드 거리(적색 가중치 약간 부여)로 가장 가까운 팔레트 선택
            diff = pts[:, None, :] - pal_arr[None, :, :]
            dist = diff[..., 0] ** 2 * 3 + diff[..., 1] ** 2 * 4 + diff[..., 2] ** 2 * 2
            nearest = np.argmin(dist, axis=1) + 1  # 1..nc
            out[m] = nearest.astype(np.uint8)
        indexed_frames.append(out)

    return pal, indexed_frames


def rle_encode_frame(grid: np.ndarray) -> bytes:
    """바이트 하나 = (run << 3) | (idx & 7), run = 1..31."""
    flat = grid.reshape(-1).tolist()
    out = bytearray()
    i = 0
    n = len(flat)
    while i < n:
        v = flat[i] & 7
        run = 1
        while i + run < n and (flat[i + run] & 7) == v and run < 31:
            run += 1
        out.append((run << 3) | v)
        i += run
    return bytes(out)


def rle_decode_frame(data: bytes, off: int, total_px: int) -> list:
    """C 디코더와 동일한 로직으로 1프레임을 복원한다."""
    out = []
    pos = off
    while len(out) < total_px:
        b = data[pos]
        pos += 1
        run = b >> 3
        idx = b & 7
        assert run >= 1, f"Invalid RLE run=0 at {pos - 1}"
        out.extend([idx] * run)
    assert len(out) == total_px, f"Decoded length mismatch: {len(out)} != {total_px}"
    return out


def save_sheet_png(path: Path, pal, indexed_frames):
    """양자화된 프레임들을 가로 시트 RGBA PNG로 저장한다."""
    h, w = indexed_frames[0].shape
    nf = len(indexed_frames)
    sheet = np.zeros((h, w * nf, 4), dtype=np.uint8)
    for fi, g in enumerate(indexed_frames):
        for idx, col in enumerate(pal, start=1):
            m = g == idx
            sheet[:, fi * w : (fi + 1) * w, :3][m] = col
            sheet[:, fi * w : (fi + 1) * w, 3][m] = 255
    Image.fromarray(sheet, mode="RGBA").save(path)


def make_checker(w: int, h: int, cell: int = 8) -> Image.Image:
    yy, xx = np.indices((h, w))
    c = ((xx // cell) + (yy // cell)) % 2
    bg = np.where(c[..., None] == 0, 238, 222).astype(np.uint8)
    return Image.fromarray(np.repeat(bg, 3, axis=-1), mode="RGB")


def build_review_sheet(specs, results):
    """4종 스프라이트 6배 확대 + 팔레트 + 인페인트 3장 원본 대비 비교 검수 시트를 생성한다."""
    W = 1440
    # 상단: 4종 스프라이트 (각 행 높이 ~230px), 하단: 인페인트 3장 비교 (원본 vs 인페인트, 높이 ~310px)
    row_h = 235
    top_h = 56 + row_h * 4
    bot_h = 330
    H = top_h + bot_h

    canvas = Image.new("RGB", (W, H), (246, 243, 236))
    draw = ImageDraw.Draw(canvas)

    draw.rectangle([0, 0, W, 44], fill=(48, 44, 38))
    draw.text((18, 14), "FM-1 Ambient Track A: 4 Hero Ink RLE Sprites (6x) & 3 Inpainted Backgrounds", fill=(245, 240, 230))

    scale = 6
    for si, (sp, res) in enumerate(zip(specs, results)):
        y0 = 54 + si * row_h
        draw.rectangle([14, y0, W - 14, y0 + row_h - 10], outline=(190, 184, 172), fill=(252, 250, 246))
        pal = res["pal"]
        frames = res["frames"]
        rle = res["rle"]
        title = (
            f"[{si}] {sp['enum']}  ({sp['w']}x{sp['h']} px, {sp['nframe']} frames, "
            f"{len(pal)} colors, RLE {len(rle)} B + PAL {len(pal)*3} B)"
        )
        draw.text((26, y0 + 8), title, fill=(38, 34, 30))

        # 팔레트 스와치
        px0 = W - 26 - len(pal) * 24
        for ci, col in enumerate(pal):
            draw.rectangle([px0 + ci * 24, y0 + 6, px0 + ci * 24 + 18, y0 + 24], fill=col, outline=(80, 80, 80))

        # 각 프레임 6배 확대
        x_cur = 28
        for fi, g in enumerate(frames):
            fh, fw = g.shape
            sw, sh = fw * scale, fh * scale
            chk = make_checker(sw, sh, cell=6)
            # RGBA 생성 후 확대
            rgba = np.zeros((fh, fw, 4), dtype=np.uint8)
            for idx, col in enumerate(pal, start=1):
                m = g == idx
                rgba[..., :3][m] = col
                rgba[..., 3][m] = 255
            big_spr = Image.fromarray(rgba, mode="RGBA").resize((sw, sh), Image.Resampling.NEAREST)
            chk.paste(big_spr, (0, 0), big_spr)
            fy = y0 + 32 + (row_h - 48 - sh) // 2
            canvas.paste(chk, (x_cur, fy))
            draw.rectangle([x_cur - 1, fy - 1, x_cur + sw, fy + sh], outline=(150, 145, 138))
            draw.text((x_cur + 2, fy + sh + 2), f"F{fi}", fill=(90, 85, 78))
            x_cur += sw + 18

    # 하단: 인페인트 3장 (원본 vs 인페인트) 비교
    by0 = top_h + 6
    draw.text((18, by0), "Inpainted Backgrounds Comparison (Top: Original / Bottom: Inpainted)", fill=(38, 34, 30))
    inpaint_list = [("02_snow.png", "02 Snow"), ("03_aurora.png", "03 Aurora"), ("05_willow.png", "05 Willow")]
    cw = (W - 60) // 3
    ch = int(round(cw * 9 / 16)) // 2 + 24
    # 16:9 작은 썸네일 2단 (원본 위, 인페인트 아래)
    tw_img = 216
    th_img = 122
    for idx, (fname, lbl) in enumerate(inpaint_list):
        bx = 18 + idx * (tw_img * 2 + 42)
        orig_im = Image.open(BASE_DIR / fname).convert("RGB").resize((tw_img, th_img), Image.Resampling.LANCZOS)
        inp_im = Image.open(INP_DIR / fname).convert("RGB").resize((tw_img, th_img), Image.Resampling.LANCZOS)
        lay_im = Image.open(INP_DIR / "layer" / fname).convert("RGB").resize((tw_img, th_img), Image.Resampling.NEAREST)

        draw.text((bx, by0 + 22), f"{lbl}: Original", fill=(70, 65, 60))
        canvas.paste(orig_im, (bx, by0 + 38))
        draw.text((bx + tw_img + 8, by0 + 22), f"{lbl}: Inpainted", fill=(70, 65, 60))
        canvas.paste(inp_im, (bx + tw_img + 8, by0 + 38))
        draw.text((bx, by0 + 38 + th_img + 6), f"{lbl}: Updated Layer Map", fill=(70, 65, 60))
        canvas.paste(lay_im, (bx, by0 + 38 + th_img + 22))

    out_review = SPR_DIR / "스프라이트_검수.png"
    canvas.save(out_review)
    return out_review


def fmt_bytes(name, data, per=16):
    lines = [f"static const uint8_t {name}[{len(data)}] = {{"]
    for i in range(0, len(data), per):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i : i + per])
        lines.append(f"    {chunk},")
    lines.append("};")
    return lines


def main(out_path: str):
    SPR_DIR.mkdir(parents=True, exist_ok=True)

    specs = [
        {
            "enum": "SC_SPR_SEA_BOAT",
            "cname": "SEA_BOAT",
            "sheet": "sea_boat.png",
            "w": 24,
            "h": 18,
            "nc": 6,
            "nframe": 3,
            "builder": build_sea_boat_frames,
            "protect_red": True,
        },
        {
            "enum": "SC_SPR_SNOW_BERRY",
            "cname": "SNOW_BERRY",
            "sheet": "snow_berry.png",
            "w": 48,
            "h": 28,
            "nc": 7,
            "nframe": 3,
            "builder": build_snow_berry_frames,
            "protect_red": True,
        },
        {
            "enum": "SC_SPR_AU_BOAT",
            "cname": "AU_BOAT",
            "sheet": "au_boat.png",
            "w": 44,
            "h": 20,
            "nc": 7,
            "nframe": 4,
            "builder": build_au_boat_frames,
            "protect_red": True,
        },
        {
            "enum": "SC_SPR_WO_RIDER",
            "cname": "WO_RIDER",
            "sheet": "wo_rider.png",
            "w": 36,
            "h": 32,
            "nc": 7,
            "nframe": 5,
            "builder": build_wo_rider_frames,
            "protect_red": False,
        },
    ]

    results = []
    for sp in specs:
        rgba_frames = sp["builder"]()
        assert len(rgba_frames) == sp["nframe"]
        for f in rgba_frames:
            assert f.shape == (sp["h"], sp["w"], 4), f"{sp['enum']} shape mismatch: {f.shape}"

        pal, idx_frames = quantize_sprite_frames(rgba_frames, sp["nc"], protect_red=sp["protect_red"])
        save_sheet_png(SPR_DIR / sp["sheet"], pal, idx_frames)

        # RLE 인코딩 + 오프셋 기록
        rle_buf = bytearray()
        frame_off = [0] * 5
        for fi, g in enumerate(idx_frames):
            frame_off[fi] = len(rle_buf)
            rle_buf.extend(rle_encode_frame(g))

        rle_bytes = bytes(rle_buf)
        assert len(rle_bytes) <= 65535

        # 100% 라운드트립 디코딩 검증
        total_px = sp["w"] * sp["h"]
        for fi, g in enumerate(idx_frames):
            dec = rle_decode_frame(rle_bytes, frame_off[fi], total_px)
            exp = g.reshape(-1).tolist()
            if dec != exp:
                sys.exit(f"RLE 라운드트립 검증 실패: {sp['enum']} frame {fi}")

        pal_bytes = bytes(v for col in pal for v in col)
        results.append(
            {
                "pal": pal,
                "pal_bytes": pal_bytes,
                "frames": idx_frames,
                "rle": rle_bytes,
                "frame_off": frame_off,
            }
        )

    # C 헤더 생성
    L = [
        "/* SPDX-License-Identifier: GPL-3.0-only */",
        "/* Copyright (C) 2026 Uendeligh */",
        "/* tools/gen_scene_spr.py로 자동 생성됨: 직접 편집하지 마세요 */",
        "/* RLE 바이트 = (run << 3) | (idx & 7), run=1..31, idx=0 투명, 1..nc 팔레트 pal[(idx-1)*3] */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "#define SC_SPR_SEA_BOAT   0",
        "#define SC_SPR_SNOW_BERRY 1",
        "#define SC_SPR_AU_BOAT    2",
        "#define SC_SPR_WO_RIDER   3",
        "#define SC_SPR_N          4",
        "",
        "typedef struct {",
        "    uint8_t w, h, nc, nframe;",
        "    uint16_t frame_off[5];",
        "    const uint8_t *rle;",
        "    const uint8_t *pal;",
        "} sc_spr_t;",
        "",
    ]

    for sp, res in zip(specs, results):
        cname = sp["cname"]
        L += fmt_bytes(f"SC_SPR_PAL_{cname}", res["pal_bytes"], per=12)
        L += fmt_bytes(f"SC_SPR_RLE_{cname}", res["rle"], per=16)
        L.append("")

    L.append("static const sc_spr_t SC_SPR[SC_SPR_N] = {")
    for idx, (sp, res) in enumerate(zip(specs, results)):
        cname = sp["cname"]
        offs = ", ".join(str(v) for v in res["frame_off"])
        L.append(
            f"    {{ {sp['w']}, {sp['h']}, {len(res['pal'])}, {sp['nframe']}, "
            f"{{ {offs} }}, SC_SPR_RLE_{cname}, SC_SPR_PAL_{cname} }}, /* {idx}: {sp['enum']} */"
        )
    L.append("};")

    Path(out_path).write_text("\n".join(L) + "\n", encoding="utf-8")

    # 검수 시트 생성
    review_path = build_review_sheet(specs, results)

    # 크기 집계 (32-bit MCU 기준: sc_spr_t = 4 + 10 + 2(pad) + 4 + 4 = 24 B)
    rle_total = sum(len(r["rle"]) for r in results)
    pal_total = sum(len(r["pal_bytes"]) for r in results)
    table_bytes = len(specs) * 24
    total_bytes = rle_total + pal_total + table_bytes

    print(f"생성 완료: {out_path}")
    print(f"검수 시트: {review_path}")
    print(f"라운드트립 디코딩 검증: {len(specs)}/{len(specs)} 스프라이트 (총 {sum(s['nframe'] for s in specs)}프레임) 100% 일치")
    for idx, (sp, res) in enumerate(zip(specs, results)):
        raw_px = sp["w"] * sp["h"] * sp["nframe"]
        print(
            f"  [{idx}] {sp['enum']:17s}: {sp['w']:2d}x{sp['h']:2d} x{sp['nframe']}f, "
            f"{len(res['pal'])}색 | RLE {len(res['rle']):4d} B (원본 {raw_px} B, {len(res['rle'])*100.0/raw_px:4.1f}%) "
            f"+ PAL {len(res['pal_bytes']):2d} B"
        )
    print(f"총 플래시 크기: {total_bytes} B ({total_bytes / 1024:.2f} KB) [한도 {MAX_TOTAL_BYTES / 1024:.0f} KB]")
    if total_bytes > MAX_TOTAL_BYTES:
        sys.exit(f"오류: 총 플래시 크기가 한도({MAX_TOTAL_BYTES} B)를 초과했습니다!")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "firmware/src/app/scene_spr.h")
