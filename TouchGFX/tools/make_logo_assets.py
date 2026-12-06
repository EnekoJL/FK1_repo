#!/usr/bin/env python3
"""Builds the boot animation (splash) images from the team logo.

Input : logos/AMS Logo Blanco.png (white logo on transparent, 1075x614)
Output: TouchGFX/assets/images/
          splash_logo.png   the logo scaled to LOGO_WIDTH (white + alpha)
          splash_mask.png   its inverse: black where the logo is transparent
                            (outside the bike and inside the AMS letters),
                            so the glint drawn under it shows only on the bike
          splash_glint.png  a slanted soft band (cyan + alpha) for the glint
          splash_edge.png   the vertical light edge that leads the reveal
Prints the wheel circles in logo pixels (copy them into SplashView.hpp).

Run from the repo root after changing the logo or LOGO_WIDTH:
    python3 TouchGFX/tools/make_logo_assets.py
Needs Pillow + numpy. TouchGFX converts the PNGs to ARGB8888 in QSPI.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "logos" / "AMS Logo Blanco.png"
OUT = ROOT / "TouchGFX" / "assets" / "images"

LOGO_WIDTH = 520          # px on the 800x480 screen
GLINT_WIDTH = 160         # px, image width of the glint band
GLINT_CORE = 56          # px, half width of the band (alpha falls to 0 there)
GLINT_SLANT = 0.35        # x shift per y pixel (band leans right at the top)
ACCENT = (0x00, 0xC8, 0xFF)  # DashboardStyle::RGB_ACCENT
GLINT_MAX_ALPHA = 130
EDGE_WIDTH = 48           # px, light edge image width (core in the middle)
EDGE_OVERHANG = 12        # px above and below the logo


def fit_circle(points):
    """Least-squares circle through edge points -> (cx, cy, r)."""
    pts = np.asarray(points, dtype=float)
    x, y = pts[:, 0], pts[:, 1]
    a = np.c_[2 * x, 2 * y, np.ones(len(x))]
    c = np.linalg.lstsq(a, x * x + y * y, rcond=None)[0]
    return c[0], c[1], float(np.sqrt(c[2] + c[0] ** 2 + c[1] ** 2))


def wheel_circles(alpha):
    """Outer edge of each wheel: leftmost / rightmost pixel per row and
    lowest pixel per column, in the lower part of the logo."""
    h, w = alpha.shape
    solid = alpha > 128
    split = w // 2
    left, right = [], []
    for y in range(int(h * 0.54), int(h * 0.98)):
        row = np.nonzero(solid[y, :split])[0]
        if len(row):
            left.append((row.min(), y))
        row = np.nonzero(solid[y, split:])[0]
        if len(row):
            right.append((split + row.max(), y))
    for x in range(int(w * 0.03), int(w * 0.31)):
        col = np.nonzero(solid[:, x])[0]
        if len(col):
            left.append((x, col.max()))
    for x in range(int(w * 0.74), int(w * 0.98)):
        col = np.nonzero(solid[:, x])[0]
        if len(col):
            right.append((x, col.max()))
    return fit_circle(left), fit_circle(right)


def glint_band(height):
    """Soft slanted band: alpha falls off with the distance to the centre line."""
    ys, xs = np.mgrid[0:height, 0:GLINT_WIDTH].astype(float)
    centre = GLINT_WIDTH / 2 + (height / 2 - ys) * GLINT_SLANT
    dist = np.abs(xs - centre)
    alpha = np.clip(1.0 - dist / GLINT_CORE, 0.0, 1.0) ** 2.2 * GLINT_MAX_ALPHA
    rgba = np.zeros((height, GLINT_WIDTH, 4), dtype=np.uint8)
    rgba[..., 0], rgba[..., 1], rgba[..., 2] = ACCENT
    rgba[..., 3] = alpha.astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def light_edge(height):
    """Vertical light line: white-cyan 3 px core + cyan glow fading sideways
    and towards both ends."""
    ys, xs = np.mgrid[0:height, 0:EDGE_WIDTH].astype(float)
    dist = np.abs(xs - (EDGE_WIDTH - 1) / 2)
    glow = np.exp(-((dist / 9.0) ** 2)) * 150
    core = np.clip(1.6 - dist, 0.0, 1.0) * 255
    ends = np.clip(np.minimum(ys, height - 1 - ys) / (EDGE_OVERHANG * 2.0), 0.0, 1.0)
    alpha = np.maximum(glow, core) * ends
    white = np.clip(1.6 - dist, 0.0, 1.0)[..., None]
    rgb = np.array(ACCENT, dtype=float) * (1 - white) + 255 * white
    rgba = np.zeros((height, EDGE_WIDTH, 4), dtype=np.uint8)
    rgba[..., :3] = rgb.astype(np.uint8)
    rgba[..., 3] = alpha.astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def main():
    if not SRC.exists():
        sys.exit(f"missing {SRC}")
    src = Image.open(SRC).convert("RGBA")
    scale = LOGO_WIDTH / src.width
    size = (LOGO_WIDTH, round(src.height * scale))
    logo = src.resize(size, Image.LANCZOS)
    alpha = np.asarray(logo)[..., 3]

    rgba = np.zeros((size[1], size[0], 4), dtype=np.uint8)
    rgba[..., :3] = 255
    rgba[..., 3] = alpha
    OUT.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgba, "RGBA").save(OUT / "splash_logo.png")

    mask = np.zeros_like(rgba)
    mask[..., 3] = 255 - alpha
    Image.fromarray(mask, "RGBA").save(OUT / "splash_mask.png")

    glint_band(size[1]).save(OUT / "splash_glint.png")
    light_edge(size[1] + 2 * EDGE_OVERHANG).save(OUT / "splash_edge.png")

    full_alpha = np.asarray(src)[..., 3]
    print(f"logo {size[0]}x{size[1]}")
    for name, (cx, cy, r) in zip(("left", "right"), wheel_circles(full_alpha)):
        print(f"{name} wheel: centre ({cx * scale:.1f}, {cy * scale:.1f}) radius {r * scale:.1f}")


if __name__ == "__main__":
    main()
