#ifndef MENU_IOS_H
#define MENU_IOS_H

#include "natives_127.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/*
 * Melali Project - iOS-Style Animated In-Game Menu Engine
 * Activation Combo: SQUARE + R1 (CELL_PAD_CTRL_SQUARE | CELL_PAD_CTRL_R1)
 */

enum SubMenuID {
    SUB_MAIN = 0,
    SUB_PERFORMANCE,
    SUB_GRAPHICS_UI,
    SUB_PLAYER,
    SUB_VEHICLE,
    SUB_WEAPON,
    SUB_TELEPORT,
    SUB_WORLD,
    SUB_SETTINGS
};

struct MelaliRuntimeState {
    bool  menuOpen;
    int   currentSub;
    int   currentOption;
    int   optionCount;

    /* Smooth iOS spring animations */
    float openAnim;     /* 0.0 (closed) -> 1.0 (open) */
    float cursorAnimY;  /* Smooth lerp highlight pill */
    float toastTimer;
    char  toastText[96];

    /* Real-time FPS Counter */
    float fpsValue;
    float fpsSmooth;
    int   frameAccum;

    /* Feature toggles (synced with /dev_hdd0/tmp/melaliproject.cfg) */
    bool  fpsCounter;
    bool  fpsUnlock;
    int   graphicsQuality; /* 0..4 */
    bool  gta6UiStyle;
    bool  iosAnimations;
    int   menuTheme;       /* 0..3 */
    bool  speedometer;

    /* Player */
    bool  godMode;
    bool  neverWanted;
    bool  superJump;
    bool  fastRun;
    bool  invisible;
    bool  noRagdoll;

    /* Vehicle */
    bool  vehGodMode;
    bool  vehRainbow;
    bool  vehBoostL3;
    bool  vehFlyMode;

    /* Weapon */
    bool  infAmmo;
    bool  explosiveAmmo;
    bool  fireAmmo;
    bool  rapidFire;

    /* World */
    bool  lowGravity;
    bool  slowMotion;
    bool  freezeTime;
};

static inline float ios_lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline void ios_show_toast(MelaliRuntimeState *st, const char *msg) {
    snprintf(st->toastText, sizeof(st->toastText), "%s", msg);
    st->toastTimer = 3.0f;
}

static inline void ios_load_config(MelaliRuntimeState *st) {
    FILE *f = fopen("/dev_hdd0/tmp/melaliproject.cfg", "r");
    if (!f) return;

    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char key[64];
        int val = 0;
        if (sscanf(line, "%63[^=]=%d", key, &val) == 2) {
            if (strcmp(key, "fps_counter") == 0)      st->fpsCounter = (val != 0);
            else if (strcmp(key, "fps_unlock") == 0)  st->fpsUnlock = (val != 0);
            else if (strcmp(key, "graphics_quality") == 0) st->graphicsQuality = val;
            else if (strcmp(key, "gta6_ui_style") == 0) st->gta6UiStyle = (val != 0);
            else if (strcmp(key, "ios_animations") == 0) st->iosAnimations = (val != 0);
            else if (strcmp(key, "menu_theme") == 0)  st->menuTheme = val;
            else if (strcmp(key, "auto_godmode") == 0) st->godMode = (val != 0);
            else if (strcmp(key, "never_wanted") == 0) st->neverWanted = (val != 0);
            else if (strcmp(key, "speedometer") == 0) st->speedometer = (val != 0);
        }
    }
    fclose(f);
}

#endif
