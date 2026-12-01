#ifndef UI_GFX_H
#define UI_GFX_H

#include <stdint.h>
#include <tiny3d.h>

#define SCREEN_W 848.0f
#define SCREEN_H 512.0f

static inline u32 ui_rgba(u8 r, u8 g, u8 b, u8 a) {
    return ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (u32)a;
}

static inline u32 ui_with_alpha(u32 rgba, float alpha_mul) {
    u8 a = (u8)(rgba & 0xFF);
    int na = (int)((float)a * alpha_mul);
    if (na < 0) na = 0;
    if (na > 255) na = 255;
    return (rgba & 0xFFFFFF00u) | (u32)na;
}

static inline float ui_lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float ui_clamp(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int  ui_init(void);
void ui_begin_frame(u32 clear_color);
void ui_end_frame(void);

void ui_draw_rect(float x, float y, float w, float h, u32 color);
void ui_draw_rect_grad_v(float x, float y, float w, float h, u32 top_col, u32 bot_col);
void ui_draw_rect_grad_h(float x, float y, float w, float h, u32 left_col, u32 right_col);

void ui_draw_circle(float cx, float cy, float r, u32 color, int segs);
void ui_draw_glow(float cx, float cy, float r, u32 center_col, int segs);

void ui_draw_rounded_rect(float x, float y, float w, float h, float r, u32 color);
void ui_draw_rounded_border(float x, float y, float w, float h, float r, u32 color);
void ui_draw_glass_card(float x, float y, float w, float h, float r, u32 fill_col, u32 border_col);

void ui_draw_ios_switch(float x, float y, float w, float h, float anim_t, u32 on_col);
void ui_draw_progress_bar(float x, float y, float w, float h, float progress, u32 bg_col, u32 fill_left, u32 fill_right);

float ui_measure_text(const char *text, float scale);
void  ui_draw_text(float x, float y, float scale, u32 color, const char *text);
void  ui_draw_text_centered(float cx, float y, float scale, u32 color, const char *text);
void  ui_draw_text_right(float rx, float y, float scale, u32 color, const char *text);

#endif
