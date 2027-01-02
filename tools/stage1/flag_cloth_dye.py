#!/usr/bin/env python3
"""Decoded Construct Adjust HSL effect for Unity 3.0.2 flag cloth.

Object 1540 sync event 7013934960280697 sets hue rotate, saturation and
luminosity from pole var4. The root c2runtime.js hsladjust shader converts
RGB to HSL, adds hue rotate, scales saturation, adds (lumadjust-1)*alpha to
lightness, converts back to RGB and keeps the original alpha.
"""
from __future__ import annotations

MAX_DYE = 13
CLOTH_FRAMES = 3


def source_flag_cloth_color(dye: int) -> tuple[float, float, float]:
    """Return (hue_rotate 0..100, saturation 0..100, luminosity 0..200)."""
    if dye < 0 or dye > MAX_DYE:
        dye = 0
    hue = 0 < dye < MAX_DYE
    hue_rotate = (dye - 1) * 100.0 / 12.0 if hue else 0.0
    saturation = 100.0 if hue else 0.0
    if dye == 0:
        luminosity = 160.0
    elif dye == MAX_DYE:
        luminosity = 45.0
    else:
        luminosity = 100.0
    return hue_rotate, saturation, luminosity


def _rgb_to_hsl(r: float, g: float, b: float) -> tuple[float, float, float]:
    fmin = min(r, g, b)
    fmax = max(r, g, b)
    delta = fmax - fmin
    l = (fmax + fmin) / 2.0
    if delta == 0.0:
        return 0.0, 0.0, l
    if l < 0.5:
        s = delta / (fmax + fmin)
    else:
        s = delta / (2.0 - fmax - fmin)
    dr = (((fmax - r) / 6.0) + (delta / 2.0)) / delta
    dg = (((fmax - g) / 6.0) + (delta / 2.0)) / delta
    db = (((fmax - b) / 6.0) + (delta / 2.0)) / delta
    if r == fmax:
        h = db - dg
    elif g == fmax:
        h = (1.0 / 3.0) + dr - db
    else:
        h = (2.0 / 3.0) + dg - dr
    if h < 0.0:
        h += 1.0
    elif h > 1.0:
        h -= 1.0
    return h, s, l


def _hue_to_rgb(f1: float, f2: float, hue: float) -> float:
    if hue < 0.0:
        hue += 1.0
    elif hue > 1.0:
        hue -= 1.0
    if (6.0 * hue) < 1.0:
        return f1 + (f2 - f1) * 6.0 * hue
    if (2.0 * hue) < 1.0:
        return f2
    if (3.0 * hue) < 2.0:
        return f1 + (f2 - f1) * ((2.0 / 3.0) - hue) * 6.0
    return f1


def _hsl_to_rgb(h: float, s: float, l: float) -> tuple[float, float, float]:
    rgb = [l, l, l]
    if s != 0.0:
        if l < 0.5:
            f2 = l * (1.0 + s)
        else:
            f2 = (l + s) - (s * l)
        f1 = 2.0 * l - f2
        rgb[0] = _hue_to_rgb(f1, f2, h + (1.0 / 3.0))
        rgb[1] = _hue_to_rgb(f1, f2, h)
        rgb[2] = _hue_to_rgb(f1, f2, h - (1.0 / 3.0))
    return rgb[0], rgb[1], rgb[2]


def apply_hsladjust(r: int, g: int, b: int, a: int,
                    dye: int) -> tuple[int, int, int, int]:
    """Apply the decoded hsladjust shader to one 8-bit straight RGBA pixel."""
    hue_rotate, saturation, luminosity = source_flag_cloth_color(dye)
    huerotate = hue_rotate / 100.0
    satadjust = saturation / 100.0
    lumadjust = luminosity / 100.0
    alpha = a / 255.0
    h, s, l = _rgb_to_hsl(r / 255.0, g / 255.0, b / 255.0)
    h += huerotate
    l += (lumadjust - 1.0) * alpha
    s *= satadjust
    rr, gg, bb = _hsl_to_rgb(h, s, l)

    def quantize(value: float) -> int:
        return max(0, min(255, int(value * 255.0 + 0.5)))

    return quantize(rr), quantize(gg), quantize(bb), a


def dye_cloth_image(image, dye: int):
    """Return an RGBA copy of image with the source dye full-image effect."""
    image = image.convert("RGBA")
    out = image.copy()
    src = image.load()
    dst = out.load()
    w, h = image.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = src[x, y]
            dst[x, y] = apply_hsladjust(r, g, b, a, dye)
    return out
