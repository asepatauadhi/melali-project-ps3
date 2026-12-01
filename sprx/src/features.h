#ifndef FEATURES_H
#define FEATURES_H

#include "menu_ios.h"

/*
 * Melali Project - GTA V PS3 1.27 Feature Implementations
 * Includes:
 *  - FPS Counter & FPS Unlock (VSync/Frame-Cap Patch)
 *  - Graphics Quality Presets (Ultra Perf -> GTA VI Vice Glow)
 *  - GTA 6 UI Style HUD Overlay
 *  - Player, Vehicle, Weapon, Teleport, World Controls
 */

static inline void apply_fps_unlock(bool enabled) {
    /*
     * Patch VSync/30FPS cap wait branch on GTA V PS3 1.27
     * Enabled:  0x60000000 (PPC NOP)
     * Disabled: 0x4BFFFE9C (Original branch)
     */
    if (enabled) {
        write_u32_mem(GTAV_127_VSYNC_PATCH_ADDR, 0x60000000);
    } else {
        write_u32_mem(GTAV_127_VSYNC_PATCH_ADDR, 0x4BFFFE9C);
    }
}

static inline void apply_graphics_quality(int preset) {
    /* Adjust global LOD multiplier + timecycle preset */
    static const float lod_table[5] = {
        0.55f, /* 0: Ultra Performance (Max FPS) */
        0.85f, /* 1: Balanced (PS3 Optimal) */
        1.00f, /* 2: High Quality */
        1.25f, /* 3: Cinematic */
        1.15f  /* 4: GTA VI Vice Glow */
    };
    if (preset < 0 || preset > 4) preset = 1;
    write_f32_mem(GTAV_127_LOD_SCALE_ADDR, lod_table[preset]);
}

typedef struct {
    const char *name;
    Vec3        pos;
} TeleportSpot;

static const TeleportSpot k_teleport_spots[8] = {
    { "Mount Chiliad Peak",  {  450.7f,  5566.6f, 806.2f } },
    { "LS International Airport", { -1034.6f, -2733.6f, 13.8f } },
    { "Maze Bank Roof",      {  -74.9f,  -818.6f, 326.2f } },
    { "Fort Zancudo Base",   { -2047.4f, 3132.1f,  32.8f } },
    { "Del Perro Pier",      { -1850.1f, -1231.7f, 13.0f } },
    { "Vinewood Sign",       {  711.4f,  1198.1f, 348.5f } },
    { "Sandy Shores Airfield", { 1747.0f, 3273.7f, 41.1f } },
    { "Vespucci Beach",      { -1374.8f, -1399.2f,  6.1f } }
};

#endif
