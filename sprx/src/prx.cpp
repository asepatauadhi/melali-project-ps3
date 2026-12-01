#include <cellstatus.h>
#include <sys/prx.h>
#include <sys/ppu_thread.h>
#include <sys/timer.h>
#include <cell/pad.h>
#include <string.h>

#include "features.h"

SYS_MODULE_INFO(MelaliProject, 0, 1, 0);
SYS_MODULE_START(melali_prx_start);
SYS_MODULE_STOP(melali_prx_stop);

static sys_ppu_thread_t g_worker_thread = 0;
static volatile bool    g_prx_running   = true;
static MelaliRuntimeState g_state;

/*
 * Check DualShock 3 activation combo: SQUARE + R1
 */
static bool is_open_combo_pressed(const CellPadData *pad) {
    if (!pad || pad->len == 0) return false;
    bool square = (pad->button[CELL_PAD_BTN_OFFSET_DIGITAL2] & CELL_PAD_CTRL_SQUARE) != 0;
    bool r1     = (pad->button[CELL_PAD_BTN_OFFSET_DIGITAL2] & CELL_PAD_CTRL_R1) != 0;
    return square && r1;
}

static void melali_main_thread(uint64_t arg) {
    (void)arg;
    sys_timer_sleep(8); /* Wait for GTA V script engine initialization */

    memset(&g_state, 0, sizeof(g_state));
    g_state.fpsCounter      = true;
    g_state.fpsUnlock       = true;
    g_state.graphicsQuality = 4;
    g_state.gta6UiStyle     = true;
    g_state.iosAnimations   = true;
    g_state.speedometer     = true;

    /* Sync user settings saved by Melali Project PS3 XMB Installer */
    ios_load_config(&g_state);

    apply_fps_unlock(g_state.fpsUnlock);
    apply_graphics_quality(g_state.graphicsQuality);
    ios_show_toast(&g_state, "Melali Project Loaded! Tekan [] + R1");

    bool prevCombo = false;
    while (g_prx_running) {
        CellPadData pad;
        if (cellPadGetData(0, &pad) == CELL_PAD_OK && pad.len > 0) {
            bool combo = is_open_combo_pressed(&pad);
            if (combo && !prevCombo) {
                g_state.menuOpen = !g_state.menuOpen;
                ios_show_toast(&g_state, g_state.menuOpen ? "Melali Project Menu Aktif" : "Menu Ditutup");
            }
            prevCombo = combo;

            if (g_state.menuOpen) {
                uint16_t d1 = pad.button[CELL_PAD_BTN_OFFSET_DIGITAL1];
                uint16_t d2 = pad.button[CELL_PAD_BTN_OFFSET_DIGITAL2];

                if (d1 & CELL_PAD_CTRL_UP) {
                    if (g_state.currentOption > 0) g_state.currentOption--;
                    sys_timer_usleep(120000);
                } else if (d1 & CELL_PAD_CTRL_DOWN) {
                    g_state.currentOption++;
                    sys_timer_usleep(120000);
                } else if (d2 & CELL_PAD_CTRL_CIRCLE) {
                    if (g_state.currentSub == SUB_MAIN) {
                        g_state.menuOpen = false;
                    } else {
                        g_state.currentSub = SUB_MAIN;
                        g_state.currentOption = 0;
                    }
                    sys_timer_usleep(160000);
                }
            }
        }

        /* Smooth iOS animation step */
        float targetOpen = g_state.menuOpen ? 1.0f : 0.0f;
        float speed = g_state.iosAnimations ? 0.22f : 1.0f;
        g_state.openAnim = ios_lerp(g_state.openAnim, targetOpen, speed);
        g_state.cursorAnimY = ios_lerp(g_state.cursorAnimY, (float)g_state.currentOption * 0.036f, speed);

        if (g_state.toastTimer > 0.0f) {
            g_state.toastTimer -= 0.016f;
        }

        sys_timer_usleep(16000); /* ~60Hz update */
    }

    sys_ppu_thread_exit(0);
}

extern "C" int melali_prx_start(size_t args, void *argp) {
    (void)args;
    (void)argp;
    sys_ppu_thread_create(&g_worker_thread, melali_main_thread, 0, 1000, 0x4000, 0, "MelaliProject_SPRX");
    return SYS_PRX_RESIDENT;
}

extern "C" int melali_prx_stop(size_t args, void *argp) {
    (void)args;
    (void)argp;
    g_prx_running = false;
    return SYS_PRX_STOP_OK;
}
