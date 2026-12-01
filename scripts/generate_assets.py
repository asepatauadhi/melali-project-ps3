#!/usr/bin/env python3
"""
Melali Project PS3 - Revamped Apple iOS Minimalist Asset & Font Atlas Generator
Generates:
  1. pkgfiles/ICON0.PNG (320x176)  - Sleek iOS Titanium & Glass XMB Icon
  2. pkgfiles/PIC1.PNG  (1920x1080) - Ultra-clean iOS Dark Wallpaper for PS3 XMB
  3. include/font_atlas.h & source/font_atlas.c - Crisp anti-aliased RGBA font atlas
"""

import os
from PIL import Image, ImageDraw, ImageFont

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


def draw_soft_ambient(base, cx, cy, radius, color_rgb, max_alpha):
    overlay = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    r, g, b = color_rgb
    steps = 24
    for i in range(steps, 0, -1):
        frac = i / steps
        rad = int(radius * frac)
        alpha = int(max_alpha * ((1.0 - frac) ** 2.0) * 0.22)
        if alpha > 0 and rad > 0:
            draw.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], fill=(r, g, b, alpha))
    return Image.alpha_composite(base, overlay)


def draw_ios_card(base, box, radius, fill_rgba, border_rgba, border_w=1):
    overlay = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    draw.rounded_rectangle(box, radius=radius, fill=fill_rgba, outline=border_rgba, width=border_w)
    return Image.alpha_composite(base, overlay)


def generate_icon0():
    w, h = 320, 176
    img = Image.new("RGBA", (w, h), (10, 11, 15, 255))

    # Subtle Apple-style sapphire & indigo ambient light (no cheap neon)
    img = draw_soft_ambient(img, 85, 50, 150, (10, 132, 255), 185)
    img = draw_soft_ambient(img, 255, 135, 145, (94, 92, 230), 165)

    # Main frosted dark titanium card
    img = draw_ios_card(
        img, [10, 10, w - 10, h - 10], 28,
        (24, 25, 32, 210), (255, 255, 255, 42), border_w=1
    )

    # Left iOS App Squircle Badge
    img = draw_ios_card(
        img, [28, 44, 116, 132], 22,
        (10, 132, 255, 235), (255, 255, 255, 90), border_w=1
    )

    draw = ImageDraw.Draw(img)
    # Minimalist geometric 'M' inside squircle
    draw.text((72, 88), "M", font=load_font(52), fill=(255, 255, 255, 255), anchor="mm")

    # Right side clean Apple typography
    draw.text((136, 56), "Melali", font=load_font(30), fill=(255, 255, 255, 255), anchor="lm")
    draw.text((136, 86), "Project", font=load_font(24), fill=(152, 162, 184, 255), anchor="lm")

    # Minimalist pill tag
    draw.rounded_rectangle([136, 106, 286, 130], radius=12, fill=(255, 255, 255, 20), outline=(255, 255, 255, 38), width=1)
    draw.ellipse([146, 114, 154, 122], fill=(48, 209, 88, 255))
    draw.text((162, 118), "PS3 HEN  •  BLES", font=load_font(12), fill=(235, 240, 250, 240), anchor="lm")

    out_path = os.path.join(PKGFILES, "ICON0.PNG")
    img.convert("RGBA").save(out_path, "PNG")
    print(f"Generated revamped {out_path} ({w}x{h})")


def generate_pic1():
    w, h = 1920, 1080
    img = Image.new("RGBA", (w, h), (9, 10, 14, 255))

    # Ultra-clean subtle iOS wallpaper lighting
    img = draw_soft_ambient(img, 1420, 340, 680, (10, 132, 255), 170)
    img = draw_soft_ambient(img, 1180, 760, 640, (94, 92, 230), 140)
    img = draw_soft_ambient(img, 360, 820, 520, (48, 209, 88), 75)

    # Clean floating iOS Control Center / Hero Card on the right
    img = draw_ios_card(
        img, [1020, 210, 1790, 870], 48,
        (22, 23, 30, 205), (255, 255, 255, 42), border_w=2
    )

    # Squircle emblem inside card
    img = draw_ios_card(
        img, [1085, 275, 1195, 385], 28,
        (10, 132, 255, 240), (255, 255, 255, 95), border_w=2
    )

    draw = ImageDraw.Draw(img)
    draw.text((1140, 330), "M", font=load_font(62), fill=(255, 255, 255, 255), anchor="mm")

    draw.text((1225, 305), "Melali Project", font=load_font(60), fill=(255, 255, 255, 255), anchor="lm")
    draw.text((1225, 362), "GTA V Mod Manager  •  PS3 HEN BLES01807", font=load_font(24), fill=(142, 148, 168, 255), anchor="lm")

    # Subtle hairline divider
    draw.rectangle([1085, 425, 1725, 427], fill=(255, 255, 255, 24))

    # Clean iOS grouped info rows
    rows = [
        ("Mode Instalasi", "1-Klik Pasang & Cabut Mod", (48, 209, 88, 255)),
        ("Aktivasi Menu", "Tekan KOTAK ([ ]) + R1", (10, 132, 255, 255)),
        ("Fitur Unggulan", "FPS Unlock  •  Graphics  •  GTA VI UI", (191, 90, 242, 255)),
        ("Keamanan", "Backup Otomatis EBOOT & update.rpf", (255, 159, 10, 255)),
    ]
    ry = 468
    for title, desc, dot_col in rows:
        draw.rounded_rectangle([1085, ry, 1725, ry + 78], radius=22, fill=(255, 255, 255, 14), outline=(255, 255, 255, 24), width=1)
        draw.ellipse([1112, ry + 31, 1128, ry + 47], fill=dot_col)
        draw.text((1148, ry + 26), title, font=load_font(22), fill=(255, 255, 255, 245), anchor="lm")
        draw.text((1148, ry + 54), desc, font=load_font(19), fill=(152, 160, 180, 240), anchor="lm")
        ry += 94

    out_path = os.path.join(PKGFILES, "PIC1.PNG")
    img.convert("RGB").save(out_path, "PNG", optimize=True)
    print(f"Generated revamped {out_path} ({w}x{h})")


def generate_font_atlas():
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

    print(f"Font atlas ready ({atlas_w}x{atlas_h})")


if __name__ == "__main__":
    generate_icon0()
    generate_pic1()
    generate_font_atlas()
