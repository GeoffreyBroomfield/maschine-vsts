#!/usr/bin/env python3
"""Draw the Maschine+ panel pictures for the six custom VSTs.

Each panel is one 960 x 237 faceplate split into a left and right 480 x 237 display image,
plus a 66 x (66 * 64) knob strip. The layout matches PanelPage.lua: four knobs per display
at x = 60, 180, 300, 420, knob centre y = 124, labels at 176, value windows at y = 192.
"""

from __future__ import annotations

import math
import os
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
OUT = HERE / "pictures"
FONTS = Path(os.environ.get("WINDIR", r"C:\Windows")) / "Fonts"
S = 2  # supersampling for backgrounds

W, H = 960, 237
COLS = [60 + 120 * i for i in range(8)]
KNOB_Y = 124
SECTION_Y = 56
NAME_Y = 176
WIN_Y, WIN_W, WIN_H = 192, 80, 24
FRAMES = 64
FRAME = 66


def font(name: str, size: float) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(FONTS / name), int(round(size * S)))


def wordmark_font(size: float) -> ImageFont.FreeTypeFont:
    for name in ("bahnschrift.ttf", "seguisb.ttf", "arialbd.ttf"):
        try:
            return ImageFont.truetype(str(FONTS / name), int(round(size * S)))
        except OSError:
            continue
    return ImageFont.load_default()


def hex_rgb(value: str) -> tuple[int, int, int]:
    value = value.lstrip("#")
    return tuple(int(value[i : i + 2], 16) for i in (0, 2, 4))


def mix(a: tuple[int, int, int], b: tuple[int, int, int], t: float) -> tuple[int, int, int]:
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def rgba(value: str, alpha: int = 255) -> tuple[int, int, int, int]:
    r, g, b = hex_rgb(value)
    return r, g, b, alpha


def draw_tracked(draw: ImageDraw.ImageDraw, xy, text, font_obj, fill, tracking=1.2, anchor="ls", center=None):
    scale = S
    track = tracking * scale
    widths = [draw.textlength(ch, font=font_obj) for ch in text]
    total = sum(widths) + track * max(0, len(text) - 1)
    x, y = xy
    if center is not None:
        x = center * scale - total / 2
    elif anchor == "rs":
        x = xy[0] * scale - total
    else:
        x = xy[0] * scale
    for ch, width in zip(text, widths):
        draw.text((x, y * scale), ch, font=font_obj, fill=fill, anchor="ls")
        x += width + track
    return total / scale


def draw_tracked_center(draw, cx, y, text, font_obj, fill, tracking=1.2):
    draw_tracked(draw, (0, y), text, font_obj, fill, tracking=tracking, center=cx)


def gradient_plate(top: str, bottom: str, accent: str, glow_xy=(760, 80), glow_r=260, grain=0.05) -> Image.Image:
    top_rgb, bottom_rgb = hex_rgb(top), hex_rgb(bottom)
    w, h = W * S, H * S
    base = Image.new("RGB", (w, h))
    draw = ImageDraw.Draw(base)
    for y in range(h):
        t = y / max(1, h - 1)
        draw.line([(0, y), (w, y)], fill=mix(top_rgb, bottom_rgb, t))
    # brushed metal grain
    rng = random.Random(17)
    for _ in range(420):
        y = rng.randrange(h)
        alpha = rng.randrange(4, 16)
        c = (255, 255, 255) if rng.random() > 0.45 else (0, 0, 0)
        draw.line([(0, y), (w, y)], fill=mix(base.getpixel((10, y)), c, alpha / 100))
    # soft accent glow
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gx, gy = glow_xy[0] * S, glow_xy[1] * S
    radius = glow_r * S
    gd.ellipse([gx - radius, gy - radius, gx + radius, gy + radius], fill=rgba(accent, 95))
    glow = glow.filter(ImageFilter.GaussianBlur(radius // 2))
    base = Image.alpha_composite(base.convert("RGBA"), glow)
    # vignette
    vignette = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    vd = ImageDraw.Draw(vignette)
    vd.rectangle([0, 0, w, h], outline=(0, 0, 0, 150), width=60 * S)
    vignette = vignette.filter(ImageFilter.GaussianBlur(42 * S))
    base = Image.alpha_composite(base, vignette)
    if grain > 0:
        noise = Image.effect_noise((w, h), 24).convert("L")
        noise_rgb = Image.merge("RGB", (noise, noise, noise))
        blended = ImageChops.add(base.convert("RGB"), noise_rgb, scale=1.0, offset=-128)
        base = Image.blend(base.convert("RGB"), blended, grain).convert("RGBA")
    return base


def soft_line(overlay: Image.Image, points, color, width, blur=0, alpha=255):
    layer = Image.new("RGBA", overlay.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(layer)
    draw.line([(x * S, y * S) for x, y in points], fill=rgba(color, alpha), width=int(width * S), joint="curve")
    if blur:
        layer = layer.filter(ImageFilter.GaussianBlur(blur * S))
    overlay.alpha_composite(layer)


def draw_waveform(overlay, x0, x1, y, amp, cycles, color, width=1.4, kind="sine", phase=0.0, glow=True):
    pts = []
    steps = 240
    for i in range(steps + 1):
        t = i / steps
        x = x0 + (x1 - x0) * t
        a = 2 * math.pi * cycles * t + phase
        if kind == "sine":
            v = math.sin(a)
        elif kind == "saw":
            v = 2 * ((cycles * t + phase / (2 * math.pi)) % 1.0) - 1
        elif kind == "pump":
            p = (t * cycles) % 1.0
            v = -1 + 2 * (p ** 0.35)
            v = v if p < 0.78 else -1 + 2 * (p ** 0.35) * (1 - (p - 0.78) / 0.22)
        else:
            v = math.sin(a) * math.exp(-3.2 * t)
        pts.append((x, y - amp * v))
    if glow:
        soft_line(overlay, pts, color, width * 3.4, blur=2.4, alpha=70)
    soft_line(overlay, pts, color, width, alpha=235)


def draw_sections(draw, sections, ink, accent):
    for word, first, last in sections:
        x0 = COLS[first] - 46
        x1 = COLS[last] + 46
        f = font("bahnschrift.ttf", 7.8)
        width = draw_tracked(draw, (x0, SECTION_Y + 7), word, f, rgba(ink, 190), tracking=1.4)
        y = (SECTION_Y + 4) * S
        draw.line([((x0 + width + 7) * S, y), (x1 * S, y)], fill=rgba(ink, 95), width=max(1, int(1.1 * S)))
        draw.line([((x0 + width + 7) * S, y + 4 * S), (x1 * S, y + 4 * S)], fill=rgba(accent, 120), width=max(1, int(1.1 * S)))


def draw_knob_static(draw, cx, ink, accent, accent_ring):
    cy = KNOB_Y
    # cast shadow
    draw.ellipse([(cx - 28) * S, (cy - 25) * S, (cx + 33) * S, (cy + 32) * S], fill=(0, 0, 0, 130))
    # scale ticks: 11 marks over 270 degrees
    for i in range(11):
        angle = math.radians(135 + 270 * i / 10)
        r0, r1 = 32.5, 36.5
        x0 = cx + math.cos(angle) * r0
        y0 = cy + math.sin(angle) * r0
        x1 = cx + math.cos(angle) * r1
        y1 = cy + math.sin(angle) * r1
        color = accent if i in (0, 10) else ink
        alpha = 220 if i in (0, 10) else 115
        draw.line([(x0 * S, y0 * S), (x1 * S, y1 * S)], fill=rgba(color, alpha), width=max(1, int(1.2 * S)))
    if accent_ring:
        draw.arc([(cx - 10.8) * S, (cy - 10.8) * S, (cx + 10.8) * S, (cy + 10.8) * S], 132, 408,
                 fill=rgba(accent, 150), width=max(1, int(1.4 * S)))


def draw_value_window(draw, cx, accent):
    x0, y0 = cx - WIN_W / 2, WIN_Y
    # recess shadow
    draw.rounded_rectangle([(x0 - 2) * S, (y0 - 2) * S, (x0 + WIN_W + 2) * S, (y0 + WIN_H + 3) * S],
                           radius=4 * S, fill=(0, 0, 0, 130))
    # bezel
    draw.rounded_rectangle([(x0 - 1) * S, (y0 - 1) * S, (x0 + WIN_W + 1) * S, (y0 + WIN_H + 1) * S],
                           radius=3 * S, fill=rgba("#2a2a2d", 200))
    # window
    draw.rounded_rectangle([x0 * S, y0 * S, (x0 + WIN_W) * S, (y0 + WIN_H) * S],
                           radius=2.5 * S, fill=(10, 10, 12, 246))
    # accent under-line and top glint
    draw.line([(x0 + 8) * S, (y0 + WIN_H - 1.6) * S, (x0 + WIN_W - 8) * S, (y0 + WIN_H - 1.6) * S],
              fill=rgba(accent, 130), width=max(1, int(0.8 * S)))
    draw.line([(x0 + 4) * S, (y0 + 1.4) * S, (x0 + WIN_W - 4) * S, (y0 + 1.4) * S],
              fill=(255, 255, 255, 34), width=max(1, int(0.7 * S)))


def draw_screws(draw, ink):
    positions = [(16, 14, 25), (W - 16, 14, -35), (16, H - 14, 70), (W - 16, H - 14, 5)]
    for x, y, slot in positions:
        draw.ellipse([(x - 3.2) * S, (y - 3.2) * S, (x + 3.2) * S, (y + 3.2) * S], fill=(0, 0, 0, 150))
        draw.ellipse([(x - 2.5) * S, (y - 2.5) * S, (x + 2.5) * S, (y + 2.5) * S], fill=(168, 166, 158, 255))
        draw.ellipse([(x - 1.9) * S, (y - 1.9) * S, (x + 1.9) * S, (y + 1.9) * S], fill=(210, 207, 197, 255))
        if slot:
            a = math.radians(slot)
            dx, dy = math.cos(a) * 2.0 * S, math.sin(a) * 2.0 * S
            draw.line([(x * S - dx, y * S - dy), (x * S + dx, y * S + dy)], fill=(24, 22, 20, 235), width=max(1, int(0.9 * S)))


def header(draw, spec):
    ink = spec["ink"]
    accent = spec["accent"]
    draw_tracked(draw, (30, 34), spec["name"], wordmark_font(spec.get("word_size", 29)), rgba(ink, 245), tracking=2.2)
    draw_tracked(draw, (32, 47), spec["subtitle"], font("bahnschrift.ttf", 8.2), rgba(spec.get("sub_ink", ink), 190), tracking=1.8)
    draw_tracked(draw, (W - 30, 20), "GEOFFREY BROOMFIELD", font("consola.ttf", 7.4), rgba(ink, 130), tracking=1.2,
                 anchor="rs")
    draw_tracked(draw, (W - 30, 31), "MASCHINE+  CUSTOM VST", font("consola.ttf", 6.6), rgba(ink, 95), tracking=1.2,
                 anchor="rs")
    draw.line([(30) * S, (50) * S, (W - 30) * S, (50) * S], fill=rgba(accent, 150), width=max(1, int(1.2 * S)))


def finish_panel(spec) -> Image.Image:
    ink = spec["ink"]
    accent = spec["accent"]
    base, overlay = spec["base"]()
    base.alpha_composite(overlay)
    draw = ImageDraw.Draw(base)
    draw_screws(draw, ink)
    header(draw, spec)
    draw_sections(draw, spec["sections"], ink, accent)

    for i, label in enumerate(spec["knobs"]):
        cx = COLS[i]
        draw_knob_static(draw, cx, ink, accent, spec.get("accent_ring", True))
        draw_tracked_center(draw, cx, NAME_Y, label, font("bahnschrift.ttf", 9.4), rgba(ink, 235), tracking=1.35)
        draw_value_window(draw, cx, accent)

    # subtle outer edge trim
    draw.line([0, 0, W * S, 0], fill=rgba(accent, 90), width=max(1, int(1.0 * S)))
    draw.line([0, H * S - 1, W * S, H * S - 1], fill=(0, 0, 0, 190), width=max(1, int(1.0 * S)))
    return base.convert("RGB").resize((W, H), Image.Resampling.LANCZOS)


def afterglow_base():
    base = gradient_plate("#181126", "#2b1424", "#ff8a5b", glow_xy=(795, 52), glow_r=235, grain=0.04)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    # a low sun and a horizon line behind the knobs
    sun = Image.new("RGBA", base.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(sun)
    cx, cy, r = 812 * S, 62 * S, 24 * S
    sd.ellipse([cx - r, cy - r, cx + r, cy + r], fill=rgba("#ffb36b", 160))
    sd.ellipse([cx - r * 0.8, cy - r * 0.8, cx + r * 0.8, cy + r * 0.8], fill=rgba("#ffe0a6", 190))
    sun = sun.filter(ImageFilter.GaussianBlur(4 * S))
    ov.alpha_composite(sun)
    for k, y in enumerate((70, 76, 82, 88)):
        soft_line(ov, [(0, y), (W, y)], "#ff9d6a", 0.9, alpha=45 - k * 7)
    draw_waveform(ov, 560, 930, 76, 8, 2.5, "#ffbe86", 1.0, kind="sine", glow=True)
    return base, ov


def soulchords_base():
    base = gradient_plate("#f1e4c8", "#d9c69f", "#c79a3f", glow_xy=(790, 20), glow_r=260, grain=0.03)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    # a strip of ivory/teal keys along the top right, and a soft chord stack
    x0, y0 = 535, 12
    draw = ImageDraw.Draw(ov)
    for i in range(12):
        x = x0 + i * 19
        draw.rounded_rectangle([x * S, y0 * S, (x + 17) * S, (y0 + 27) * S], radius=2 * S,
                               fill=(248, 242, 226, 210), outline=(86, 63, 36, 150), width=S)
        if i not in (2, 6, 9):
            draw.rectangle([(x + 11) * S, y0 * S, (x + 17) * S, (y0 + 17) * S], fill=(34, 62, 66, 235))
    draw_waveform(ov, 560, 920, 76, 8, 3, "#a87622", 1.0, kind="sine", glow=False)
    return base, ov


def darkpluck_base():
    base = gradient_plate("#0b1020", "#18102c", "#7b5cff", glow_xy=(820, 66), glow_r=240, grain=0.05)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    for i, y in enumerate((68, 76, 84)):
        soft_line(ov, [(540, y), (930, y)], "#5d4ab5", 0.6, alpha=42)
    draw_waveform(ov, 560, 932, 74, 11, 2.0, "#6fe6ff", 1.3, kind="sine", glow=True)
    draw_waveform(ov, 560, 932, 74, 11, 5.0, "#a988ff", 0.75, kind="sine", phase=0.8, glow=False)
    for i in range(11):
        x = 570 + i * 34
        h = 3 + (i % 4) * 3
        soft_line(ov, [(x, 78), (x, 78 + h)], "#6fe6ff", 1.0, alpha=100)
    return base, ov


def lowend_base():
    base = gradient_plate("#15171a", "#24262a", "#ff6a1a", glow_xy=(810, 80), glow_r=250, grain=0.06)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw_waveform(ov, 560, 930, 75, 11, 1.0, "#ff7a2d", 1.4, kind="sine", glow=True)
    for i in range(24):
        x = 562 + i * 15.5
        h = 3 + (math.sin(i * 0.7) * 0.5 + 0.5) * 8 + (i % 3) * 0.5
        soft_line(ov, [(x, 80), (x, 80 + h)], "#ff9a4d", 1.0, alpha=75 + i * 2)
    return base, ov


def pump_base():
    base = gradient_plate("#191a20", "#2a1618", "#ff3b30", glow_xy=(800, 62), glow_r=245, grain=0.05)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    for y in (68, 76, 84):
        soft_line(ov, [(560, y), (930, y)], "#8d4a4a", 0.6, alpha=45)
    draw_waveform(ov, 562, 928, 75, 13, 2.0, "#ff5a45", 1.4, kind="pump", glow=True)
    # beat markers
    for x in (562, 745, 928):
        soft_line(ov, [(x, 64), (x, 88)], "#ffb16b", 0.8, alpha=95)
    return base, ov


def rumble_base():
    base = gradient_plate("#10211f", "#162b27", "#5fd3c4", glow_xy=(805, 72), glow_r=265, grain=0.06)
    ov = Image.new("RGBA", base.size, (0, 0, 0, 0))
    # reverb rings and decaying echoes
    layer = Image.new("RGBA", base.size, (0, 0, 0, 0))
    ld = ImageDraw.Draw(layer)
    cx, cy = 812 * S, 58 * S
    for radius in (9, 16, 23, 30):
        ld.ellipse([cx - radius * S, cy - radius * S, cx + radius * S, cy + radius * S],
                   outline=rgba("#76e0d0", max(36, 120 - radius * 2)), width=max(1, int(1.0 * S)))
    ov.alpha_composite(layer)
    for i in range(8):
        x0 = 560 + i * 46
        soft_line(ov, [(x0, 78), (x0 + 44, 78)], "#5fd3c4", 1.4 - i * 0.1, alpha=130 - i * 13)
        soft_line(ov, [(x0, 84 + i), (x0 + 44, 84 + i)], "#3d958b", 0.8, alpha=60 - i * 5)
    return base, ov


def make_base(spec):
    return finish_panel(spec)


def render_knob_strip(path: Path, accent: str, body: str = "#242225"):
    frame_out = Image.new("RGBA", (FRAME, FRAME * FRAMES), (0, 0, 0, 0))
    accent_rgb = hex_rgb(accent)
    body_rgb = hex_rgb(body)
    K = 4  # supersampling for the knob
    for f in range(FRAMES):
        img = Image.new("RGBA", (FRAME * K, FRAME * K), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        cx = cy = FRAME * K / 2
        # skirt with knurl ticks
        r = 28 * K
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=body_rgb + (255,))
        d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(70, 67, 64, 230), width=K)
        for t in range(48):
            a = math.radians(t * 360 / 48)
            x0, y0 = cx + math.cos(a) * 23.5 * K, cy + math.sin(a) * 23.5 * K
            x1, y1 = cx + math.cos(a) * 27.5 * K, cy + math.sin(a) * 27.5 * K
            col = (84, 80, 76, 130) if t % 2 else (8, 8, 9, 150)
            d.line([(x0, y0), (x1, y1)], fill=col, width=K)
        # body and insert
        r2 = 21.5 * K
        d.ellipse([cx - r2, cy - r2, cx + r2, cy + r2], fill=(13, 12, 12, 255), outline=(80, 76, 72, 200), width=K)
        r3 = 17.5 * K
        inset_dark = mix(accent_rgb, (0, 0, 0), 0.30)
        inset_light = mix(accent_rgb, (255, 255, 255), 0.30)
        d.ellipse([cx - r3, cy - r3, cx + r3, cy + r3], fill=inset_dark + (255,))
        d.ellipse([cx - r3 * 0.82, cy - r3 * 0.82, cx + r3 * 0.82, cy + r3 * 0.82], fill=accent_rgb + (255,))
        d.ellipse([cx - r3 * 0.62, cy - r3 * 0.62, cx + r3 * 0.62, cy + r3 * 0.62], fill=inset_light + (255,))
        d.ellipse([cx - r3 * 0.45, cy - r3 * 0.45, cx + r3 * 0.45, cy + r3 * 0.45], fill=accent_rgb + (255,))
        d.ellipse([cx - r3, cy - r3, cx + r3, cy + r3], outline=(0, 0, 0, 120), width=K)
        # pointer
        angle = math.radians(-135 + 270 * f / (FRAMES - 1))
        p0 = (cx + math.cos(angle) * 7.0 * K, cy + math.sin(angle) * 7.0 * K)
        p1 = (cx + math.cos(angle) * 25.5 * K, cy + math.sin(angle) * 25.5 * K)
        d.line([(p0[0] + K, p0[1] + K), (p1[0] + K, p1[1] + K)], fill=(0, 0, 0, 150), width=3 * K)
        d.line([p0, p1], fill=(246, 240, 226, 255), width=2 * K)
        for p in (p0, p1):
            rr = 1.1 * K
            d.ellipse([p[0] - rr, p[1] - rr, p[0] + rr, p[1] + rr], fill=(246, 240, 226, 255))
        small = img.resize((FRAME, FRAME), Image.Resampling.LANCZOS)
        frame_out.paste(small, (0, f * FRAME))
    frame_out.save(path)


SPECS = {
    "afterglow": {
        "name": "AFTERGLOW", "subtitle": "POLYPHONIC PAD SYNTHESIZER", "word_size": 29,
        "ink": "#ffe8cf", "sub_ink": "#f6c39f", "accent": "#ff9a5c", "text": "rgb(255, 210, 160)",
        "sections": [("TIME", 0, 1), ("TONE", 2, 3), ("MOTION", 4, 5), ("VOICE", 6, 7)],
        "knobs": ["ATTACK", "RELEASE", "CUTOFF", "MOVEMENT", "DETUNE", "CHORUS", "WAVE", "LEVEL"],
        "base": afterglow_base, "knob_accent": "#ff9a5c", "knob_body": "#2a2224", "accent_ring": True,
    },
    "soulchords": {
        "name": "SOULCHORDS", "subtitle": "16-PAD CHORD BANK", "word_size": 28,
        "ink": "#203c3f", "sub_ink": "#3e5d5f", "accent": "#a87822", "text": "rgb(186, 236, 224)",
        "sections": [("CHORD", 0, 2), ("FEEL", 3, 5), ("VOICE", 6, 7)],
        "knobs": ["KEY", "BANK", "VOICING", "STRUM", "ATTACK", "RELEASE", "TONE", "CHORUS"],
        "base": soulchords_base, "knob_accent": "#c79a3f", "knob_body": "#202c2d", "accent_ring": True,
    },
    "darkpluck": {
        "name": "DARKPLUCK", "subtitle": "FM PLUCK / BELL", "word_size": 28,
        "ink": "#dce7ff", "sub_ink": "#a5b8ef", "accent": "#7b5cff", "text": "rgb(160, 224, 255)",
        "sections": [("FM", 0, 2), ("BODY", 3, 5), ("OUT", 6, 7)],
        "knobs": ["MOD", "DECAY", "TONE", "DRIVE", "SUB", "WIDTH", "ATTACK", "LEVEL"],
        "base": darkpluck_base, "knob_accent": "#7b5cff", "knob_body": "#1a1726", "accent_ring": True,
    },
    "lowend": {
        "name": "LOWEND", "subtitle": "BASS ENGINE", "word_size": 30,
        "ink": "#f0ece4", "sub_ink": "#d2c8b8", "accent": "#ff7a2d", "text": "rgb(255, 190, 135)",
        "sections": [("SOURCE", 0, 1), ("ENVELOPE", 2, 5), ("FEEL", 6, 7)],
        "knobs": ["MODE", "CUTOFF", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "GLIDE", "DRIVE"],
        "base": lowend_base, "knob_accent": "#ff7a2d", "knob_body": "#1e2022", "accent_ring": True,
    },
    "pump": {
        "name": "PUMP", "subtitle": "TEMPO DUCKING", "word_size": 31,
        "ink": "#ffefe8", "sub_ink": "#ffc8bb", "accent": "#ff4a3d", "text": "rgb(255, 178, 150)",
        "sections": [("RATE", 0, 1), ("SHAPE", 2, 4), ("MIX", 5, 7)],
        "knobs": ["RATE", "DEPTH", "SHAPE", "OFFSET", "RELEASE", "MIX", "MAKEUP", "SMOOTH"],
        "base": pump_base, "knob_accent": "#ff4a3d", "knob_body": "#292326", "accent_ring": True,
    },
    "rumble": {
        "name": "RUMBLE", "subtitle": "FDN REVERB", "word_size": 30,
        "ink": "#dcf4ee", "sub_ink": "#a8d6cb", "accent": "#5fd3c4", "text": "rgb(155, 240, 221)",
        "sections": [("SPACE", 0, 2), ("TONE", 3, 4), ("MIX", 5, 7)],
        "knobs": ["SIZE", "DECAY", "TONE", "PREDELAY", "DRIVE", "WIDTH", "MIX", "LEVEL"],
        "base": rumble_base, "knob_accent": "#5fd3c4", "knob_body": "#182a28", "accent_ring": True,
    },
}


DIRS = {
    "afterglow": "Afterglow",
    "soulchords": "SoulChords",
    "darkpluck": "DarkPluck",
    "lowend": "LowEnd",
    "pump": "Pump",
    "rumble": "Rumble",
}


def make_icons(key: str, full: Image.Image) -> None:
    """Slot-stack and browser icons, the sizes the Maschine overlay uses."""
    icon_dir = HERE / "icons" / DIRS[key]
    icon_dir.mkdir(parents=True, exist_ok=True)
    front = full.copy()
    strip = Image.open(OUT / f"{key}-knob.png")
    for cx in COLS[:4]:
        frame = strip.crop((0, 32 * FRAME, FRAME, 33 * FRAME))
        front.paste(frame, (cx - FRAME // 2, KNOB_Y - FRAME // 2), frame)
    left = front.crop((0, 0, 480, H))
    left.resize((134, 66), Image.Resampling.LANCZOS).save(icon_dir / "MST_artwork_v2.png")
    crop = front.crop((25, 0, 455, H))
    crop.resize((127, 70), Image.Resampling.LANCZOS).save(icon_dir / "MST_plugin_v2.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for key, spec in SPECS.items():
        full = make_base(spec)
        left = full.crop((0, 0, 480, H))
        right = full.crop((480, 0, 960, H))
        left.save(OUT / f"{key}-background-left.png")
        right.save(OUT / f"{key}-background-right.png")
        render_knob_strip(OUT / f"{key}-knob.png", spec["knob_accent"], spec["knob_body"])
        make_icons(key, full)
        print("wrote", key, flush=True)


if __name__ == "__main__":
    main()
