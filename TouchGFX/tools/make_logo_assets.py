#!/usr/bin/env python3
"""Builds the boot animation (splash) images from the team logo.

Input : logos/AMS Logo Blanco.png (white logo on transparent, 1075x614)
Output: TouchGFX/assets/images/
          splash_logo.png     the logo scaled to LOGO_WIDTH (white + alpha)
          splash_outline.png  its contour (bike + AMS letters) in team green,
                              OUTLINE_MARGIN px larger on every side

Run from the repo root after changing the logo, LOGO_WIDTH or the colours:
    python3 TouchGFX/tools/make_logo_assets.py
then `tgfx generate`. Needs Pillow + numpy. TouchGFX stores the PNGs as
ARGB8888 in QSPI. Sizes printed here must match SplashView.hpp.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "logos" / "AMS Logo Blanco.png"
OUT = ROOT / "TouchGFX" / "assets" / "images"

# Team colour (user, 2026-12-06): Kawasaki green. Same value as
# SplashView.hpp TEAM_GREEN.
TEAM_GREEN = (0x66, 0xCC, 0x33)

LOGO_WIDTH = 520          # px on the 800x480 screen
OUTLINE_MARGIN = 4        # px around the logo in splash_outline.png
OUTLINE_FILTER = 7        # px (source resolution) of dilation / erosion


def solid_rgba(alpha, rgb):
    rgba = np.zeros(alpha.shape + (4,), dtype=np.uint8)
    rgba[..., :3] = rgb
    rgba[..., 3] = alpha
    return Image.fromarray(rgba, "RGBA")


def outline(src_alpha, scale):
    """Contour band (dilated - eroded alpha) at the source resolution, then
    scaled like the logo, with OUTLINE_MARGIN px of room on every side."""
    margin_src = int(round(OUTLINE_MARGIN / scale))
    padded = Image.new("L", (src_alpha.width + 2 * margin_src, src_alpha.height + 2 * margin_src), 0)
    padded.paste(src_alpha, (margin_src, margin_src))
    grown = np.asarray(padded.filter(ImageFilter.MaxFilter(OUTLINE_FILTER)), dtype=float)
    shrunk = np.asarray(padded.filter(ImageFilter.MinFilter(OUTLINE_FILTER)), dtype=float)
    band = Image.fromarray(np.clip(grown - shrunk, 0, 255).astype(np.uint8), "L")
    size = (LOGO_WIDTH + 2 * OUTLINE_MARGIN, round(src_alpha.height * scale) + 2 * OUTLINE_MARGIN)
    return np.asarray(band.resize(size, Image.LANCZOS))


def main():
    if not SRC.exists():
        sys.exit(f"missing {SRC}")
    src = Image.open(SRC).convert("RGBA")
    scale = LOGO_WIDTH / src.width
    size = (LOGO_WIDTH, round(src.height * scale))
    alpha = np.asarray(src.resize(size, Image.LANCZOS))[..., 3]

    OUT.mkdir(parents=True, exist_ok=True)
    solid_rgba(alpha, (255, 255, 255)).save(OUT / "splash_logo.png")
    band = outline(src.getchannel("A"), scale)
    solid_rgba(band, TEAM_GREEN).save(OUT / "splash_outline.png")

    print(f"logo {size[0]}x{size[1]}, outline {band.shape[1]}x{band.shape[0]} "
          f"(margin {OUTLINE_MARGIN})")


if __name__ == "__main__":
    main()
