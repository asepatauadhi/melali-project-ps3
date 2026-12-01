#include "ui_gfx.h"
#include "font_atlas.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static u32 *g_font_tex_mem = NULL;
static u32  g_font_tex_off = 0;

int ui_init(void) {
    if (tiny3d_Init(1024 * 1024) < 0) {
        return -1;
    }

    /* Allocate ARGB8888 texture in RSX VRAM for our anti-aliased font atlas */
    u32 tex_bytes = FONT_ATLAS_W * FONT_ATLAS_H * 4;
    g_font_tex_mem = (u32 *)tiny3d_AllocTexture(tex_bytes);
    if (g_font_tex_mem) {
        u32 total = FONT_ATLAS_W * FONT_ATLAS_H;
        for (u32 i = 0; i < total; i++) {
            u32 a = (u32)g_font_alpha[i];
            g_font_tex_mem[i] = (a << 24) | 0x00FFFFFFu;
        }
        g_font_tex_off = tiny3d_TextureOffset(g_font_tex_mem);
    }

    return 0;
}

void ui_begin_frame(u32 clear_color) {
    tiny3d_Clear(clear_color, TINY3D_CLEAR_ALL);

    tiny3d_BlendFunc(
        1,
        TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
        TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ZERO,
        TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD
    );

    tiny3d_Project2D();
}

void ui_end_frame(void) {
    tiny3d_Flip();
}

void ui_draw_rect(float x, float y, float w, float h, u32 color) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_End();
}

void ui_draw_rect_grad_v(float x, float y, float w, float h, u32 top_col, u32 bot_col) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(top_col);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(top_col);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(bot_col);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(bot_col);
    tiny3d_End();
}

void ui_draw_rect_grad_h(float x, float y, float w, float h, u32 left_col, u32 right_col) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(left_col);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(right_col);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(right_col);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(left_col);
    tiny3d_End();
}

void ui_draw_circle(float cx, float cy, float r, u32 color, int segs) {
    if (segs < 8) segs = 8;
    tiny3d_SetPolygon(TINY3D_TRIANGLE_FAN);
    tiny3d_VertexPos(cx, cy, 0.0f);
    tiny3d_VertexColor(color);
    for (int i = 0; i <= segs; i++) {
        float ang = (2.0f * (float)M_PI * (float)i) / (float)segs;
        tiny3d_VertexPos(cx + cosf(ang) * r, cy + sinf(ang) * r, 0.0f);
        tiny3d_VertexColor(color);
    }
    tiny3d_End();
}

void ui_draw_glow(float cx, float cy, float r, u32 center_col, int segs) {
    if (segs < 12) segs = 12;
    u32 edge_col = center_col & 0xFFFFFF00u; /* alpha = 0 */
    tiny3d_SetPolygon(TINY3D_TRIANGLE_FAN);
    tiny3d_VertexPos(cx, cy, 0.0f);
    tiny3d_VertexColor(center_col);
    for (int i = 0; i <= segs; i++) {
        float ang = (2.0f * (float)M_PI * (float)i) / (float)segs;
        tiny3d_VertexPos(cx + cosf(ang) * r, cy + sinf(ang) * r, 0.0f);
        tiny3d_VertexColor(edge_col);
    }
    tiny3d_End();
}

void ui_draw_rounded_rect(float x, float y, float w, float h, float r, u32 color) {
    if (r <= 0.5f) {
        ui_draw_rect(x, y, w, h, color);
        return;
    }
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;

    const int segs = 7;
    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;

    float corners[4][2] = {
        { x + w - r, y + r     }, /* top-right */
        { x + w - r, y + h - r }, /* bottom-right */
        { x + r,     y + h - r }, /* bottom-left */
        { x + r,     y + r     }  /* top-left */
    };
    float start_ang[4] = {
        -(float)M_PI * 0.5f,
        0.0f,
        (float)M_PI * 0.5f,
        (float)M_PI
    };

    tiny3d_SetPolygon(TINY3D_TRIANGLE_FAN);
    tiny3d_VertexPos(cx, cy, 0.0f);
    tiny3d_VertexColor(color);

    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= segs; i++) {
            float a = start_ang[c] + ((float)M_PI * 0.5f) * ((float)i / (float)segs);
            tiny3d_VertexPos(corners[c][0] + cosf(a) * r, corners[c][1] + sinf(a) * r, 0.0f);
            tiny3d_VertexColor(color);
        }
    }
    /* Close fan */
    tiny3d_VertexPos(corners[0][0], corners[0][1] - r, 0.0f);
    tiny3d_VertexColor(color);
    tiny3d_End();
}

void ui_draw_rounded_border(float x, float y, float w, float h, float r, u32 color) {
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;

    const int segs = 7;
    float corners[4][2] = {
        { x + w - r, y + r     },
        { x + w - r, y + h - r },
        { x + r,     y + h - r },
        { x + r,     y + r     }
    };
    float start_ang[4] = {
        -(float)M_PI * 0.5f,
        0.0f,
        (float)M_PI * 0.5f,
        (float)M_PI
    };

    tiny3d_SetPolygon(TINY3D_LINE_LOOP);
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= segs; i++) {
            float a = start_ang[c] + ((float)M_PI * 0.5f) * ((float)i / (float)segs);
            tiny3d_VertexPos(corners[c][0] + cosf(a) * r, corners[c][1] + sinf(a) * r, 0.0f);
            tiny3d_VertexColor(color);
        }
    }
    tiny3d_End();
}

void ui_draw_glass_card(float x, float y, float w, float h, float r, u32 fill_col, u32 border_col) {
    /* Subtle drop shadow */
    ui_draw_rounded_rect(x + 2.0f, y + 4.0f, w, h, r, ui_rgba(0, 0, 0, 75));
    /* Main glass fill */
    ui_draw_rounded_rect(x, y, w, h, r, fill_col);
    /* Top specular highlight strip */
    ui_draw_rounded_rect(x + 2.0f, y + 1.0f, w - 4.0f, 2.0f, 1.0f, ui_rgba(255, 255, 255, 28));
    /* Crisp iOS border */
    ui_draw_rounded_border(x, y, w, h, r, border_col);
}

void ui_draw_ios_switch(float x, float y, float w, float h, float anim_t, u32 on_col) {
    anim_t = ui_clamp(anim_t, 0.0f, 1.0f);
    u8 off_r = 68, off_g = 72, off_b = 88;
    u8 on_r = (u8)((on_col >> 24) & 0xFF);
    u8 on_g = (u8)((on_col >> 16) & 0xFF);
    u8 on_b = (u8)((on_col >> 8)  & 0xFF);

    u8 r = (u8)ui_lerp((float)off_r, (float)on_r, anim_t);
    u8 g = (u8)ui_lerp((float)off_g, (float)on_g, anim_t);
    u8 b = (u8)ui_lerp((float)off_b, (float)on_b, anim_t);

    ui_draw_rounded_rect(x, y, w, h, h * 0.5f, ui_rgba(r, g, b, 240));
    ui_draw_rounded_border(x, y, w, h, h * 0.5f, ui_rgba(255, 255, 255, 45));

    float pad = 2.5f;
    float knob_r = (h - pad * 2.0f) * 0.5f;
    float kx = ui_lerp(x + pad + knob_r, x + w - pad - knob_r, anim_t);
    float ky = y + h * 0.5f;

    ui_draw_circle(kx, ky + 1.0f, knob_r, ui_rgba(0, 0, 0, 70), 14);
    ui_draw_circle(kx, ky, knob_r, ui_rgba(255, 255, 255, 255), 14);
}

void ui_draw_progress_bar(float x, float y, float w, float h, float progress, u32 bg_col, u32 fill_left, u32 fill_right) {
    progress = ui_clamp(progress, 0.0f, 1.0f);
    ui_draw_rounded_rect(x, y, w, h, h * 0.5f, bg_col);
    float fw = w * progress;
    if (fw >= h) {
        ui_draw_rounded_rect(x, y, fw, h, h * 0.5f, fill_left);
        ui_draw_rect_grad_h(x + h * 0.4f, y, fw - h * 0.8f, h, fill_left, fill_right);
    } else if (fw > 2.0f) {
        ui_draw_rounded_rect(x, y, fw, h, fw * 0.5f, fill_left);
    }
    ui_draw_rounded_border(x, y, w, h, h * 0.5f, ui_rgba(255, 255, 255, 40));
}

float ui_measure_text(const char *text, float scale) {
    if (!text) return 0.0f;
    float w = 0.0f;
    while (*text) {
        unsigned char c = (unsigned char)*text++;
        if (c < FONT_FIRST_CHAR || c > FONT_LAST_CHAR) c = ' ';
        const FontGlyph *g = &g_font_glyphs[c - FONT_FIRST_CHAR];
        w += (float)g->adv * scale;
    }
    return w;
}

void ui_draw_text(float x, float y, float scale, u32 color, const char *text) {
    if (!text || !g_font_tex_mem) return;

    tiny3d_SetTexture(
        0,
        g_font_tex_off,
        FONT_ATLAS_W,
        FONT_ATLAS_H,
        FONT_ATLAS_W * 4,
        TINY3D_TEX_FORMAT_A8R8G8B8,
        TEXTURE_LINEAR
    );

    float pen_x = x;
    float inv_w = 1.0f / (float)FONT_ATLAS_W;
    float inv_h = 1.0f / (float)FONT_ATLAS_H;

    tiny3d_SetPolygon(TINY3D_QUADS);
    while (*text) {
        unsigned char c = (unsigned char)*text++;
        if (c < FONT_FIRST_CHAR || c > FONT_LAST_CHAR) c = ' ';
        const FontGlyph *g = &g_font_glyphs[c - FONT_FIRST_CHAR];

        if (g->w > 0 && g->h > 0) {
            float x0 = pen_x + (float)g->xoff * scale;
            float y0 = y     + (float)g->yoff * scale;
            float x1 = x0    + (float)g->w    * scale;
            float y1 = y0    + (float)g->h    * scale;

            float u0 = (float)g->x * inv_w;
            float v0 = (float)g->y * inv_h;
            float u1 = (float)(g->x + g->w) * inv_w;
            float v1 = (float)(g->y + g->h) * inv_h;

            tiny3d_VertexPos(x0, y0, 0.0f); tiny3d_VertexColor(color); tiny3d_VertexTexture(u0, v0);
            tiny3d_VertexPos(x1, y0, 0.0f); tiny3d_VertexColor(color); tiny3d_VertexTexture(u1, v0);
            tiny3d_VertexPos(x1, y1, 0.0f); tiny3d_VertexColor(color); tiny3d_VertexTexture(u1, v1);
            tiny3d_VertexPos(x0, y1, 0.0f); tiny3d_VertexColor(color); tiny3d_VertexTexture(u0, v1);
        }

        pen_x += (float)g->adv * scale;
    }
    tiny3d_End();
}

void ui_draw_text_centered(float cx, float y, float scale, u32 color, const char *text) {
    float w = ui_measure_text(text, scale);
    ui_draw_text(cx - w * 0.5f, y, scale, color, text);
}

void ui_draw_text_right(float rx, float y, float scale, u32 color, const char *text) {
    float w = ui_measure_text(text, scale);
    ui_draw_text(rx - w, y, scale, color, text);
}
