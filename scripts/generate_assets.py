#!/usr/bin/env python3
"""
Melali Project PS3 - Asset & Font Atlas Generator
Generates:
  1. pkgfiles/ICON0.PNG (320x176) - PS3 XMB Game Icon
  2. pkgfiles/PIC1.PNG  (1920x1080) - PS3 XMB Background
  3. include/font_atlas.h & source/font_atlas.c - Crisp anti-aliased RGBA font atlas for Tiny3D
"""

import os
import math
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PKGFILES = os.path.join(ROOT, "pkgfiles")
INCLUDE_DIR = os.path.join(ROOT, "include")
SOURCE_DIR = os.path.join(ROOT, "source")

os.makedirs(PKGFILES, exist_ok=True)
os.makedirs(os.path.join(PKGFILES, "USRDIR", "payload"), exist_ok=True)
os.makedirs(INCLUDE_DIR, exist_ok=True)
os.makedirs(SOURCE_DIR, exist_ok=True)

FONT_PATH = "/system/fonts/Roboto-Regular.ttf"
if not os.path.exists(FONT_PATH):
    FONT_PATH = None


def load_font(size):
    if FONT_PATH:
        return ImageFont.truetype(FONT_PATH, size)
    return ImageFont.load_default()


def draw_glow_circle(base, cx, cy, radius, color_rgb, max_alpha):
    overlay = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    r, g, b = color_rgb
    steps = 18
    for i in range(steps, 0, -1):
        frac = i / steps
        rad = int(radius * frac)
        alpha = int(max_alpha * ((1.0 - frac) ** 1.6) * 0.32)
        if alpha > 0 and rad > 0:
            draw.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], fill=(r, g, b, alpha))
    return Image.alpha_composite(base, overlay)


def draw_rounded_glass_card(base, box, radius, fill_rgba, border_rgba):
    overlay = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    draw.rounded_rectangle(box, radius=radius, fill=fill_rgba, outline=border_rgba, width=2)
    return Image.alpha_composite(base, overlay)


def generate_icon0():
    w, h = 320, 176
    img = Image.new("RGBA", (w, h), (10, 12, 22, 255))

    # Rich iOS + GTA VI Vice aurora blobs
    img = draw_glow_circle(img, 70, 40, 140, (255, 55, 145), 220)   # Vice Pink
    img = draw_glow_circle(img, 260, 140, 150, (30, 185, 255), 210) # iOS Cyan-Blue
    img = draw_glow_circle(img, 170, 90, 120, (130, 70, 255), 160)  # Deep Violet

    # Subtle glass card
    img = draw_rounded_glass_card(
        img, [14, 14, w - 14, h - 14], 24,
        (18, 22, 38, 155), (255, 255, 255, 70)
    )

    draw = ImageDraw.Draw(img)

    # Top pill badge
    draw.rounded_rectangle([92, 26, 228, 48], radius=11, fill=(255, 255, 255, 32), outline=(255, 255, 255, 65), width=1)
    f_badge = load_font(12)
    draw.text((160, 37), "GTA V PS3 MOD", font=f_badge, fill=(225, 238, 255, 240), anchor="mm")

    # Main Title
    f_title = load_font(34)
    draw.text((161, 84), "MELALI", font=f_title, fill=(0, 0, 0, 110), anchor="mm")
    draw.text((160, 82), "MELALI", font=f_title, fill=(255, 255, 255, 255), anchor="mm")

    f_sub = load_font(18)
    draw.text((160, 116), "PROJECT", font=f_sub, fill=(130, 220, 255, 255), anchor="mm")

    # Bottom trigger hint
    f_small = load_font(11)
    draw.text((160, 146), "iOS UI  •  v1.0  •  [ ] + R1", font=f_small, fill=(210, 215, 235, 210), anchor="mm")

    out_path = os.path.join(PKGFILES, "ICON0.PNG")
    img.convert("RGBA").save(out_path, "PNG")
    print(f"Generated {out_path} ({w}x{h})")


def generate_pic1():
    w, h = 1920, 1080
    img = Image.new("RGBA", (w, h), (7, 9, 18, 255))

    # Mesh aurora glows
    img = draw_glow_circle(img, 360, 260, 680, (255, 50, 140), 210)
    img = draw_glow_circle(img, 1580, 820, 740, (20, 175, 255), 210)
    img = draw_glow_circle(img, 1050, 320, 600, (125, 65, 255), 170)
    img = draw_glow_circle(img, 540, 880, 500, (255, 140, 60), 120)

    # Glass hero card on right side (PS3 XMB icons sit on the left)
    img = draw_rounded_glass_card(
        img, [980, 220, 1780, 840], 44,
        (16, 20, 34, 165), (255, 255, 255, 60)
    )

    draw = ImageDraw.Draw(img)

    # Pill
    draw.rounded_rectangle([1040, 280, 1340, 328], radius=24, fill=(255, 255, 255, 28), outline=(255, 255, 255, 70), width=2)
    draw.text((1190, 304), "iOS ENGINE  •  PS3 EDITION", font=load_font(20), fill=(190, 235, 255, 255), anchor="mm")

    draw.text((1040, 380), "Melali Project", font=load_font(86), fill=(255, 255, 255, 255))
    draw.text((1040, 488), "GTA V PS3 All-in-One Mod Installer & Menu", font=load_font(30), fill=(200, 215, 240, 230))

    # Feature chips
    chips = [
        "FPS Counter & Unlock",
        "Graphics Quality Presets",
        "GTA VI UI Style",
        "Auto Scan & 1-Click Install",
        "Safe Backup & Uninstall",
        "Trigger: Square + R1",
    ]
    cy = 570
    for idx, text in enumerate(chips):
        col = idx % 2
        row = idx // 2
        x0 = 1040 + col * 350
        y0 = cy + row * 74
        draw.rounded_rectangle([x0, y0, x0 + 330, y0 + 56], radius=18, fill=(255, 255, 255, 22), outline=(255, 255, 255, 45), width=1)
        draw.ellipse([x0 + 18, y0 + 21, x0 + 32, y0 + 35], fill=(90, 215, 255, 255))
        draw.text((x0 + 46, y0 + 28), text, font=load_font(21), fill=(240, 246, 255, 245), anchor="lm")

    out_path = os.path.join(PKGFILES, "PIC1.PNG")
    img.convert("RGB").save(out_path, "PNG", optimize=True)
    print(f"Generated {out_path} ({w}x{h})")


def generate_font_atlas():
    """
    Generate a 512x256 anti-aliased glyph atlas for ASCII 32..126.
    Stored as u8 alpha array in C (only 128 KB!) and expanded to ARGB8888
    in RSX VRAM at startup for tiny binary size & razor-sharp text.
    """
    atlas_w, atlas_h = 512, 256
    font_size = 24
    font = load_font(font_size)

    atlas = Image.new("L", (atlas_w, atlas_h), 0)
    draw = ImageDraw.Draw(atlas)

    glyphs = []
    pen_x, pen_y = 2, 2
    row_h = 0

    for code in range(32, 127):
        ch = chr(code)
        bbox = font.getbbox(ch)
        if bbox is None:
            bx0, by0, bx1, by1 = 0, 0, 0, 0
        else:
            bx0, by0, bx1, by1 = bbox
        gw = max(0, bx1 - bx0)
        gh = max(0, by1 - by0)
        adv = int(round(font.getlength(ch)))

        if pen_x + gw + 4 >= atlas_w:
            pen_x = 2
            pen_y += row_h + 4
            row_h = 0

        if gw > 0 and gh > 0:
            draw.text((pen_x - bx0, pen_y - by0), ch, font=font, fill=255)

        glyphs.append({
            "code": code,
            "x": pen_x,
            "y": pen_y,
            "w": gw,
            "h": gh,
            "xoff": bx0,
            "yoff": by0,
            "adv": adv,
        })

        pen_x += gw + 4
        if gh > row_h:
            row_h = gh

    assert pen_y + row_h < atlas_h, f"Atlas overflow: {pen_y + row_h} >= {atlas_h}"

    # Write include/font_atlas.h
    h_path = os.path.join(INCLUDE_DIR, "font_atlas.h")
    with open(h_path, "w") as f:
        f.write("""#ifndef FONT_ATLAS_H
#define FONT_ATLAS_H

#include <stdint.h>

#define FONT_ATLAS_W 512
#define FONT_ATLAS_H 256
#define FONT_BASE_SIZE 24
#define FONT_FIRST_CHAR 32
#define FONT_LAST_CHAR 126
#define FONT_NUM_CHARS 95

typedef struct {
    uint16_t x;
    uint16_t y;
    uint8_t  w;
    uint8_t  h;
    int8_t   xoff;
    int8_t   yoff;
    uint8_t  adv;
} FontGlyph;

extern const FontGlyph g_font_glyphs[FONT_NUM_CHARS];
extern const uint8_t   g_font_alpha[FONT_ATLAS_W * FONT_ATLAS_H];

#endif
""")

    # Write source/font_atlas.c
    c_path = os.path.join(SOURCE_DIR, "font_atlas.c")
    pixels = list(atlas.getdata())
    with open(c_path, "w") as f:
        f.write('#include "font_atlas.h"\n\n')
        f.write("const FontGlyph g_font_glyphs[FONT_NUM_CHARS] = {\n")
        for g in glyphs:
            f.write(
                f"    {{ {g['x']}, {g['y']}, {g['w']}, {g['h']}, {g['xoff']}, {g['yoff']}, {g['adv']} }},\n"
            )
        f.write("};\n\n")
        f.write("const uint8_t g_font_alpha[FONT_ATLAS_W * FONT_ATLAS_H] = {\n")
        for i in range(0, len(pixels), 24):
            chunk = pixels[i:i+24]
            f.write("    " + ",".join(str(p) for p in chunk) + ",\n")
        f.write("};\n")

    print(f"Generated {h_path} & {c_path} ({atlas_w}x{atlas_h}, used height {pen_y + row_h}px)")


if __name__ == "__main__":
    generate_icon0()
    generate_pic1()
    generate_font_atlas()
