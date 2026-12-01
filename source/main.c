#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>

#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <sys/process.h>

#include "ui_gfx.h"
#include "mod_manager.h"

SYS_PROCESS_PARAM(1001, 0x100000);

static volatile int g_running = 1;

static void sysutil_exit_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) {
        g_running = 0;
    }
}

/* Input edge-detection helper */
typedef struct {
    u32 curr;
    u32 prev;
    u32 pressed;
    int hold_timer;
} PadState;

enum {
    BTN_F_UP       = (1 << 0),
    BTN_F_DOWN     = (1 << 1),
    BTN_F_LEFT     = (1 << 2),
    BTN_F_RIGHT    = (1 << 3),
    BTN_F_CROSS    = (1 << 4),
    BTN_F_CIRCLE   = (1 << 5),
    BTN_F_SQUARE   = (1 << 6),
    BTN_F_TRIANGLE = (1 << 7),
    BTN_F_L1       = (1 << 8),
    BTN_F_R1       = (1 << 9),
    BTN_F_L2       = (1 << 10),
    BTN_F_R2       = (1 << 11),
    BTN_F_START    = (1 << 12)
};

static void pad_poll(PadState *ps) {
    padInfo pinfo;
    padData pdata;
    u32 mask = 0;

    ioPadGetInfo(&pinfo);
    for (int i = 0; i < MAX_PADS; i++) {
        if (pinfo.status[i]) {
            ioPadGetData(i, &pdata);
            if (pdata.BTN_UP || pdata.ANA_L_V < 64)    mask |= BTN_F_UP;
            if (pdata.BTN_DOWN || pdata.ANA_L_V > 192) mask |= BTN_F_DOWN;
            if (pdata.BTN_LEFT || pdata.ANA_L_H < 64)  mask |= BTN_F_LEFT;
            if (pdata.BTN_RIGHT || pdata.ANA_L_H > 192) mask |= BTN_F_RIGHT;
            if (pdata.BTN_CROSS)    mask |= BTN_F_CROSS;
            if (pdata.BTN_CIRCLE)   mask |= BTN_F_CIRCLE;
            if (pdata.BTN_SQUARE)   mask |= BTN_F_SQUARE;
            if (pdata.BTN_TRIANGLE) mask |= BTN_F_TRIANGLE;
            if (pdata.BTN_L1)       mask |= BTN_F_L1;
            if (pdata.BTN_R1)       mask |= BTN_F_R1;
            if (pdata.BTN_L2)       mask |= BTN_F_L2;
            if (pdata.BTN_R2)       mask |= BTN_F_R2;
            if (pdata.BTN_START)    mask |= BTN_F_START;
            break;
        }
    }

    ps->prev = ps->curr;
    ps->curr = mask;
    ps->pressed = mask & (~ps->prev);

    /* Smooth repeat for up/down navigation */
    if (mask & (BTN_F_UP | BTN_F_DOWN)) {
        ps->hold_timer++;
        if (ps->hold_timer > 22 && (ps->hold_timer % 6 == 0)) {
            ps->pressed |= (mask & (BTN_F_UP | BTN_F_DOWN));
        }
    } else {
        ps->hold_timer = 0;
    }
}

/* Toast notification (Dynamic Island style) */
typedef struct {
    char  text[160];
    u32   accent;
    float timer;
    float anim_y;
} Toast;

static void toast_show(Toast *t, const char *msg, u32 accent) {
    snprintf(t->text, sizeof(t->text), "%s", msg);
    t->accent = accent;
    t->timer = 3.6f;
}

/* Feature catalog data */
typedef struct {
    const char *title;
    const char *badge;
    const char *items[5];
} FeatureCategory;

static const FeatureCategory k_feature_cats[6] = {
    {
        "Performance & FPS Engine", "CORE",
        {
            "Real-time FPS Counter Pill (Top-Right)",
            "FPS Unlock / VSync Frame-Cap Patch",
            "Dynamic LOD & Shadow Optimization",
            "Memory Garbage Cleaner (Anti-Lag)",
            "Frametime Stabilizer for PS3 RSX"
        }
    },
    {
        "Graphics & GTA VI UI Style", "VISUAL",
        {
            "GTA VI Leonida Rounded Minimap & HUD",
            "5 Presets: Ultra Perf -> GTA VI Vice Glow",
            "Custom Timecycle & Neon Sunset Bloom",
            "iOS Glassmorphism Menu + Smooth Spring FX",
            "Digital KM/H Speedometer & Wanted Pill"
        }
    },
    {
        "Player & Protection", "PLAYER",
        {
            "God Mode / Demigod / Auto Heal & Armor",
            "Never Wanted & Custom Wanted Level (0-5)",
            "Super Jump, Fast Run, Fast Swim, No Ragdoll",
            "Invisibility, Super Punch, Off Radar",
            "Model Changer & Wardrobe Presets"
        }
    },
    {
        "Vehicle Spawner & Tuning", "VEHICLE",
        {
            "Spawn Super, Sports, Muscle, Planes, Helis",
            "Vehicle God Mode, Instant Fix & Wash",
            "Full Max Upgrade + Rainbow Neon & Paint",
            "Nitro Speed Boost (L3) & Drift Handling",
            "Flying Car Mode & Seatbelt Lock"
        }
    },
    {
        "Weapons & Fun Guns", "WEAPON",
        {
            "Give All Weapons + Infinite Ammo",
            "No Reload & Rapid Fire Multiplier",
            "Explosive Ammo & Incendiary Fire Bullets",
            "Teleport Gun, Gravity Gun & Delete Gun",
            "One-Hit Super Damage Toggle"
        }
    },
    {
        "Teleport & World Control", "WORLD",
        {
            "Instant Waypoint Teleport + 12 Presets",
            "Mount Chiliad, LSIA, Maze Bank, Zancudo",
            "Weather: Sunny, Rain, Thunder, Snow, Xmas",
            "Time Control, Freeze Time & Slow Motion",
            "Low Gravity, Clear Area & Ped/Traffic Control"
        }
    }
};

/* Settings definitions */
#define NUM_SETTINGS 10

static const char *k_setting_labels[NUM_SETTINGS] = {
    "FPS Counter Overlay",
    "FPS Unlock (VSync Patch)",
    "Graphics Quality Preset",
    "GTA 6 UI Style HUD",
    "iOS Smooth Animations",
    "Tema Menu In-Game",
    "Digital Speedometer",
    "Auto God Mode saat Load",
    "Never Wanted saat Load",
    "Stealth / Safe Mode"
};

static const char *k_setting_descs[NUM_SETTINGS] = {
    "Tampilkan penghitung FPS real-time di pojok layar",
    "Buka limit 30 FPS & optimasi frame pacing PS3",
    "Atur kualitas grafis, shadow, LOD & warna Vice",
    "Ubah HUD & minimap bergaya GTA VI modern",
    "Aktifkan animasi spring iOS saat buka/tutup menu",
    "Pilih tema kaca transparan untuk mod menu",
    "Tampilkan kecepatan KM/H bergaya iOS pill",
    "Langsung aktifkan kebal saat masuk ke GTA V",
    "Langsung nonaktifkan polisi saat masuk game",
    "Mode aman untuk stabilitas PS3 HEN / CFW"
};

static int setting_get_bool(const MelaliConfig *c, int idx) {
    switch (idx) {
        case 0: return c->fps_counter;
        case 1: return c->fps_unlock;
        case 3: return c->gta6_ui_style;
        case 4: return c->ios_animations;
        case 6: return c->speedometer;
        case 7: return c->auto_godmode;
        case 8: return c->never_wanted;
        case 9: return c->anti_ban_stealth;
        default: return 0;
    }
}

static void setting_toggle(MelaliConfig *c, int idx, int dir) {
    switch (idx) {
        case 0: c->fps_counter = !c->fps_counter; break;
        case 1: c->fps_unlock = !c->fps_unlock; break;
        case 2: c->graphics_quality = (c->graphics_quality + dir + 5) % 5; break;
        case 3: c->gta6_ui_style = !c->gta6_ui_style; break;
        case 4: c->ios_animations = !c->ios_animations; break;
        case 5: c->menu_theme = (c->menu_theme + dir + 4) % 4; break;
        case 6: c->speedometer = !c->speedometer; break;
        case 7: c->auto_godmode = !c->auto_godmode; break;
        case 8: c->never_wanted = !c->never_wanted; break;
        case 9: c->anti_ban_stealth = !c->anti_ban_stealth; break;
        default: break;
    }
}

/* Draw dynamic iOS aurora mesh background */
static void draw_aurora_bg(float t) {
    ui_draw_rect_grad_v(0, 0, SCREEN_W, SCREEN_H, ui_rgba(9, 11, 22, 255), ui_rgba(14, 16, 30, 255));

    float x1 = 180.0f + sinf(t * 0.45f) * 70.0f;
    float y1 = 120.0f + cosf(t * 0.35f) * 45.0f;
    ui_draw_glow(x1, y1, 260.0f, ui_rgba(255, 50, 145, 78), 28);

    float x2 = 680.0f + cosf(t * 0.40f) * 65.0f;
    float y2 = 380.0f + sinf(t * 0.50f) * 50.0f;
    ui_draw_glow(x2, y2, 290.0f, ui_rgba(24, 180, 255, 72), 28);

    float x3 = 440.0f + sinf(t * 0.30f + 1.5f) * 90.0f;
    float y3 = 210.0f + cosf(t * 0.42f) * 55.0f;
    ui_draw_glow(x3, y3, 240.0f, ui_rgba(130, 75, 255, 62), 28);
}

int main(int argc, const char *argv[]) {
    (void)argc;
    (void)argv;

    sysUtilRegisterCallback(0, sysutil_exit_callback, NULL);
    ioPadInit(7);

    if (ui_init() < 0) {
        return -1;
    }

    ModScannerState scanner;
    MelaliConfig cfg;
    mod_config_load(&cfg);
    mod_scan_games(&scanner);

    PadState pad;
    memset(&pad, 0, sizeof(pad));

    Toast toast;
    memset(&toast, 0, sizeof(toast));
    toast.anim_y = -60.0f;

    int active_tab = 0; /* 0: Beranda, 1: Pengaturan, 2: Fitur, 3: Info */
    float tab_pill_x = 0.0f;

    int home_btn_idx = 0;
    float home_btn_anim = 0.0f;

    int setting_idx = 0;
    float setting_scroll = 0.0f;
    float setting_cursor_y = 0.0f;
    float switch_anim[NUM_SETTINGS];
    for (int i = 0; i < NUM_SETTINGS; i++) {
        switch_anim[i] = (float)setting_get_bool(&cfg, i);
    }

    int feat_cat_idx = 0;
    float feat_cursor_y = 0.0f;

    float time_sec = 0.0f;
    float splash_timer = 1.35f;
    float action_anim = 0.0f;
    int   action_busy = 0;
    int   action_type = 0; /* 1=install, 2=uninstall, 3=rescan */

    const char *tab_names[4] = { "Beranda", "Pengaturan", "Fitur Mod", "Kontrol" };

    while (g_running) {
        sysUtilCheckCallback();
        pad_poll(&pad);

        float dt = 1.0f / 60.0f;
        time_sec += dt;

        /* Splash screen phase */
        if (splash_timer > 0.0f) {
            splash_timer -= dt;
            if (splash_timer <= 0.0f) {
                splash_timer = 0.0f;
                toast_show(&toast, scanner.last_status,
                           scanner.found_count > 0 ? ui_rgba(52, 199, 89, 255) : ui_rgba(255, 159, 10, 255));
            }
        } else if (action_busy) {
            action_anim += dt * 1.9f;
            if (action_anim >= 1.0f) {
                char msg[160];
                int rc = 0;
                if (action_type == 1) {
                    rc = mod_install_selected(&scanner, &cfg, msg, sizeof(msg));
                    toast_show(&toast, msg, rc == 0 ? ui_rgba(52, 199, 89, 255) : ui_rgba(255, 69, 58, 255));
                } else if (action_type == 2) {
                    rc = mod_uninstall_selected(&scanner, msg, sizeof(msg));
                    toast_show(&toast, msg, rc == 0 ? ui_rgba(10, 132, 255, 255) : ui_rgba(255, 69, 58, 255));
                } else if (action_type == 3) {
                    mod_scan_games(&scanner);
                    toast_show(&toast, scanner.last_status,
                               scanner.found_count > 0 ? ui_rgba(52, 199, 89, 255) : ui_rgba(255, 159, 10, 255));
                }
                action_busy = 0;
                action_anim = 0.0f;
            }
        } else {
            /* Global tab switching */
            if (pad.pressed & BTN_F_L1) {
                active_tab = (active_tab + 3) % 4;
            }
            if (pad.pressed & BTN_F_R1) {
                active_tab = (active_tab + 1) % 4;
            }
            if (pad.pressed & BTN_F_TRIANGLE) {
                action_busy = 1;
                action_type = 3;
                action_anim = 0.0f;
            }

            /* Tab-specific controls */
            if (active_tab == 0) {
                int max_btns = (scanner.selected_game >= 0 && scanner.games[scanner.selected_game].mod_installed) ? 3 : 2;
                if (home_btn_idx >= max_btns) home_btn_idx = max_btns - 1;

                if (pad.pressed & BTN_F_UP)   home_btn_idx = (home_btn_idx + max_btns - 1) % max_btns;
                if (pad.pressed & BTN_F_DOWN) home_btn_idx = (home_btn_idx + 1) % max_btns;

                /* Switch detected region if multiple GTA V copies exist */
                if ((pad.pressed & BTN_F_L2) || (pad.pressed & BTN_F_R2)) {
                    if (scanner.found_count > 1) {
                        int start = scanner.selected_game;
                        for (int step = 1; step <= MAX_GTAV_GAMES; step++) {
                            int idx = (start + step) % MAX_GTAV_GAMES;
                            if (scanner.games[idx].found) {
                                scanner.selected_game = idx;
                                break;
                            }
                        }
                    }
                }

                if (pad.pressed & BTN_F_CROSS) {
                    int installed = (scanner.selected_game >= 0 && scanner.games[scanner.selected_game].mod_installed);
                    if (!installed) {
                        if (home_btn_idx == 0) {
                            action_busy = 1; action_type = 1; action_anim = 0.0f;
                        } else {
                            action_busy = 1; action_type = 3; action_anim = 0.0f;
                        }
                    } else {
                        if (home_btn_idx == 0) {
                            action_busy = 1; action_type = 2; action_anim = 0.0f;
                        } else if (home_btn_idx == 1) {
                            action_busy = 1; action_type = 1; action_anim = 0.0f;
                        } else {
                            action_busy = 1; action_type = 3; action_anim = 0.0f;
                        }
                    }
                }
            } else if (active_tab == 1) {
                if (pad.pressed & BTN_F_UP)   setting_idx = (setting_idx + NUM_SETTINGS - 1) % NUM_SETTINGS;
                if (pad.pressed & BTN_F_DOWN) setting_idx = (setting_idx + 1) % NUM_SETTINGS;

                if ((pad.pressed & BTN_F_CROSS) || (pad.pressed & BTN_F_RIGHT)) {
                    setting_toggle(&cfg, setting_idx, 1);
                    mod_config_save(&cfg);
                } else if (pad.pressed & BTN_F_LEFT) {
                    setting_toggle(&cfg, setting_idx, -1);
                    mod_config_save(&cfg);
                }
            } else if (active_tab == 2) {
                if (pad.pressed & BTN_F_UP)   feat_cat_idx = (feat_cat_idx + 5) % 6;
                if (pad.pressed & BTN_F_DOWN) feat_cat_idx = (feat_cat_idx + 1) % 6;
            }
        }

        /* Smooth spring / lerp UI animations */
        float target_tab_x = 244.0f + (float)active_tab * 96.0f;
        tab_pill_x = ui_lerp(tab_pill_x == 0.0f ? target_tab_x : tab_pill_x, target_tab_x, 0.22f);
        home_btn_anim = ui_lerp(home_btn_anim, (float)home_btn_idx, 0.24f);

        int vis_rows = 6;
        float desired_scroll = 0.0f;
        if (setting_idx >= vis_rows) desired_scroll = (float)(setting_idx - vis_rows + 1);
        setting_scroll = ui_lerp(setting_scroll, desired_scroll, 0.22f);
        setting_cursor_y = ui_lerp(setting_cursor_y, ((float)setting_idx - setting_scroll) * 44.0f, 0.24f);

        for (int i = 0; i < NUM_SETTINGS; i++) {
            float target = (float)setting_get_bool(&cfg, i);
            switch_anim[i] = ui_lerp(switch_anim[i], target, 0.25f);
        }

        feat_cursor_y = ui_lerp(feat_cursor_y, (float)feat_cat_idx * 46.0f, 0.24f);

        if (toast.timer > 0.0f) {
            toast.timer -= dt;
            toast.anim_y = ui_lerp(toast.anim_y, 14.0f, 0.22f);
        } else {
            toast.anim_y = ui_lerp(toast.anim_y, -60.0f, 0.20f);
        }

        /* ==================== RENDER FRAME ==================== */
        ui_begin_frame(ui_rgba(9, 11, 22, 255));
        draw_aurora_bg(time_sec);

        if (splash_timer > 0.0f) {
            float prog = 1.0f - (splash_timer / 1.35f);
            float card_y = 148.0f + (1.0f - ui_clamp(prog * 3.0f, 0.0f, 1.0f)) * 24.0f;

            ui_draw_glass_card(204.0f, card_y, 440.0f, 206.0f, 24.0f,
                               ui_rgba(18, 22, 38, 195), ui_rgba(255, 255, 255, 70));

            ui_draw_rounded_rect(354.0f, card_y + 22.0f, 140.0f, 22.0f, 11.0f, ui_rgba(255, 255, 255, 28));
            ui_draw_text_centered(424.0f, card_y + 25.0f, 0.56f, ui_rgba(140, 225, 255, 255), "PS3 MOD ENGINE");

            ui_draw_text_centered(424.0f, card_y + 62.0f, 1.35f, ui_rgba(255, 255, 255, 255), "Melali Project");
            ui_draw_text_centered(424.0f, card_y + 104.0f, 0.65f, ui_rgba(195, 210, 235, 220), "Memindai instalasi GTA V di HDD PS3...");

            ui_draw_progress_bar(264.0f, card_y + 148.0f, 320.0f, 10.0f, prog,
                                 ui_rgba(255, 255, 255, 28),
                                 ui_rgba(255, 65, 155, 255),
                                 ui_rgba(30, 195, 255, 255));
            ui_end_frame();
            continue;
        }

        /* Top Header Bar (iOS Frosted Navigation) */
        ui_draw_glass_card(24.0f, 18.0f, SCREEN_W - 48.0f, 54.0f, 18.0f,
                           ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 55));

        ui_draw_circle(48.0f, 45.0f, 11.0f, ui_rgba(255, 55, 145, 230), 16);
        ui_draw_circle(54.0f, 45.0f, 9.0f,  ui_rgba(30, 190, 255, 220), 16);
        ui_draw_text(72.0f, 32.0f, 0.88f, ui_rgba(255, 255, 255, 255), "Melali Project");

        /* Segmented iOS Tab Pill */
        ui_draw_rounded_rect(240.0f, 26.0f, 392.0f, 38.0f, 14.0f, ui_rgba(255, 255, 255, 18));
        ui_draw_rounded_rect(tab_pill_x, 29.0f, 92.0f, 32.0f, 12.0f, ui_rgba(255, 255, 255, 48));
        ui_draw_rounded_border(tab_pill_x, 29.0f, 92.0f, 32.0f, 12.0f, ui_rgba(255, 255, 255, 90));

        for (int i = 0; i < 4; i++) {
            u32 tc = (i == active_tab) ? ui_rgba(255, 255, 255, 255) : ui_rgba(185, 198, 225, 200);
            ui_draw_text_centered(244.0f + (float)i * 96.0f + 46.0f, 37.0f, 0.62f, tc, tab_names[i]);
        }

        /* Trigger pill on top right */
        ui_draw_rounded_rect(662.0f, 30.0f, 146.0f, 30.0f, 15.0f, ui_rgba(30, 190, 255, 38));
        ui_draw_rounded_border(662.0f, 30.0f, 146.0f, 30.0f, 15.0f, ui_rgba(100, 215, 255, 90));
        ui_draw_text_centered(735.0f, 38.0f, 0.58f, ui_rgba(185, 240, 255, 255), "Menu: [ ] + R1");

        /* ==================== TAB 0: BERANDA (INSTALLER) ==================== */
        if (active_tab == 0) {
            /* Left Card: Game Scanner Status */
            ui_draw_glass_card(24.0f, 88.0f, 456.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            ui_draw_text(44.0f, 106.0f, 0.62f, ui_rgba(140, 215, 255, 235), "PEMINDAI GAME GTA V PS3");
            ui_draw_text(44.0f, 128.0f, 1.02f, ui_rgba(255, 255, 255, 255), "Grand Theft Auto V");

            int has_game = (scanner.selected_game >= 0 && scanner.games[scanner.selected_game].found);
            GtaGameInfo *sel = has_game ? &scanner.games[scanner.selected_game] : NULL;

            /* Animated status pill */
            float pulse = 0.72f + 0.28f * sinf(time_sec * 4.0f);
            u32 dot_col = ui_rgba(255, 69, 58, 255);
            const char *status_label = "GTA V Tidak Ditemukan";
            if (has_game) {
                if (sel->mod_installed) {
                    dot_col = ui_rgba(52, 199, 89, 255);
                    status_label = "Mod Melali Project Terpasang";
                } else {
                    dot_col = ui_rgba(255, 159, 10, 255);
                    status_label = "Siap Dipasang (Belum Ada Mod)";
                }
            }

            ui_draw_rounded_rect(44.0f, 168.0f, 416.0f, 44.0f, 14.0f, ui_rgba(255, 255, 255, 18));
            ui_draw_glow(66.0f, 190.0f, 14.0f, ui_with_alpha(dot_col, pulse * 0.55f), 16);
            ui_draw_circle(66.0f, 190.0f, 6.0f, dot_col, 14);
            ui_draw_text(84.0f, 181.0f, 0.70f, ui_rgba(245, 248, 255, 255), status_label);

            /* Game info rows */
            ui_draw_rounded_rect(44.0f, 224.0f, 416.0f, 126.0f, 16.0f, ui_rgba(10, 13, 24, 155));
            ui_draw_rounded_border(44.0f, 224.0f, 416.0f, 126.0f, 16.0f, ui_rgba(255, 255, 255, 28));

            const char *reg_str = has_game ? sel->region : "Tidak ada di /dev_hdd0/game/";
            const char *bak_str = (has_game && sel->has_backup) ? "Tersedia (Aman)" : "Akan dibuat otomatis";
            const char *sprx_str = scanner.sprx_payload_ready ? "Siap (Terdeteksi)" : "Mode Config + USB Ready";

            ui_draw_text(60.0f, 238.0f, 0.60f, ui_rgba(165, 180, 210, 220), "Region / Title ID");
            ui_draw_text_right(444.0f, 238.0f, 0.60f, ui_rgba(255, 255, 255, 255), reg_str);

            ui_draw_rect(60.0f, 264.0f, 384.0f, 1.0f, ui_rgba(255, 255, 255, 22));
            ui_draw_text(60.0f, 274.0f, 0.60f, ui_rgba(165, 180, 210, 220), "Backup EBOOT Asli");
            ui_draw_text_right(444.0f, 274.0f, 0.60f, ui_rgba(130, 230, 165, 255), bak_str);

            ui_draw_rect(60.0f, 300.0f, 384.0f, 1.0f, ui_rgba(255, 255, 255, 22));
            ui_draw_text(60.0f, 310.0f, 0.60f, ui_rgba(165, 180, 210, 220), "Payload SPRX Mod");
            ui_draw_text_right(444.0f, 310.0f, 0.60f, ui_rgba(135, 220, 255, 255), sprx_str);

            /* Feature badges strip */
            const char *chips[3] = { "FPS Unlock", "GTA VI UI", "iOS Anim" };
            for (int i = 0; i < 3; i++) {
                float cx = 44.0f + (float)i * 141.0f;
                ui_draw_rounded_rect(cx, 366.0f, 132.0f, 32.0f, 12.0f, ui_rgba(255, 255, 255, 22));
                ui_draw_circle(cx + 16.0f, 382.0f, 4.0f, ui_rgba(52, 199, 89, 255), 10);
                ui_draw_text(cx + 28.0f, 374.0f, 0.58f, ui_rgba(235, 242, 255, 245), chips[i]);
            }

            ui_draw_text(44.0f, 412.0f, 0.54f, ui_rgba(175, 190, 220, 195),
                         "Aktifkan Mod Menu di dalam GTA V: Tekan KOTAK ([ ]) + R1");

            /* Right Card: Action Controls */
            ui_draw_glass_card(496.0f, 88.0f, 328.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            ui_draw_text(516.0f, 106.0f, 0.62f, ui_rgba(255, 135, 195, 240), "AKSI CEPAT");
            ui_draw_text(516.0f, 128.0f, 0.92f, ui_rgba(255, 255, 255, 255), "Kelola Mod");

            int installed = (has_game && sel->mod_installed);
            int btn_count = installed ? 3 : 2;

            /* Animated selection glow behind active button */
            float sel_by = 178.0f + home_btn_anim * 66.0f;
            ui_draw_rounded_rect(512.0f, sel_by - 4.0f, 296.0f, 58.0f, 18.0f, ui_rgba(255, 255, 255, 30));
            ui_draw_rounded_border(512.0f, sel_by - 4.0f, 296.0f, 58.0f, 18.0f, ui_rgba(255, 255, 255, 130));

            for (int b = 0; b < btn_count; b++) {
                float by = 178.0f + (float)b * 66.0f;
                u32 bg_col = ui_rgba(255, 255, 255, 24);
                const char *lbl = "";

                if (!installed) {
                    if (b == 0) { bg_col = ui_rgba(10, 132, 255, 235); lbl = "Pasang Mod Sekarang"; }
                    else        { bg_col = ui_rgba(255, 255, 255, 28); lbl = "Scan Ulang Game"; }
                } else {
                    if (b == 0)      { bg_col = ui_rgba(255, 69, 58, 230);  lbl = "Cabut Mod (Restore)"; }
                    else if (b == 1) { bg_col = ui_rgba(48, 209, 88, 220);  lbl = "Update / Pasang Ulang"; }
                    else             { bg_col = ui_rgba(255, 255, 255, 28); lbl = "Scan Ulang Game"; }
                }

                ui_draw_rounded_rect(516.0f, by, 288.0f, 50.0f, 15.0f, bg_col);
                ui_draw_text_centered(660.0f, by + 16.0f, 0.72f, ui_rgba(255, 255, 255, 255), lbl);
            }

            /* Summary config mini box */
            ui_draw_rounded_rect(516.0f, 382.0f, 288.0f, 44.0f, 13.0f, ui_rgba(10, 13, 24, 150));
            ui_draw_text(528.0f, 390.0f, 0.52f, ui_rgba(165, 180, 210, 220), "Grafis Aktif:");
            ui_draw_text(528.0f, 406.0f, 0.56f, ui_rgba(130, 225, 255, 255), g_graphics_names[cfg.graphics_quality]);
        }

        /* ==================== TAB 1: PENGATURAN MOD ==================== */
        else if (active_tab == 1) {
            ui_draw_glass_card(24.0f, 88.0f, SCREEN_W - 48.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            ui_draw_text(44.0f, 104.0f, 0.85f, ui_rgba(255, 255, 255, 255), "Pengaturan Default Mod Menu");
            ui_draw_text_right(SCREEN_W - 44.0f, 110.0f, 0.56f, ui_rgba(155, 225, 255, 225),
                               "Tersimpan otomatis ke /dev_hdd0/tmp/melaliproject.cfg");

            float list_y = 142.0f;
            /* Animated iOS highlight pill */
            ui_draw_rounded_rect(40.0f, list_y + setting_cursor_y, SCREEN_W - 80.0f, 40.0f, 13.0f,
                                 ui_rgba(255, 255, 255, 28));
            ui_draw_rounded_border(40.0f, list_y + setting_cursor_y, SCREEN_W - 80.0f, 40.0f, 13.0f,
                                   ui_rgba(255, 255, 255, 75));

            for (int i = 0; i < NUM_SETTINGS; i++) {
                float ry = list_y + ((float)i - setting_scroll) * 44.0f;
                if (ry < list_y - 10.0f || ry > list_y + 235.0f) continue;

                u32 tc = (i == setting_idx) ? ui_rgba(255, 255, 255, 255) : ui_rgba(210, 220, 240, 220);
                ui_draw_text(56.0f, ry + 11.0f, 0.68f, tc, k_setting_labels[i]);

                if (i == 2) {
                    /* Graphics preset selector pill */
                    ui_draw_rounded_rect(546.0f, ry + 6.0f, 246.0f, 28.0f, 14.0f, ui_rgba(10, 132, 255, 55));
                    ui_draw_text_centered(669.0f, ry + 12.0f, 0.56f, ui_rgba(165, 230, 255, 255),
                                          g_graphics_names[cfg.graphics_quality]);
                } else if (i == 5) {
                    /* Theme selector pill */
                    ui_draw_rounded_rect(592.0f, ry + 6.0f, 200.0f, 28.0f, 14.0f, ui_rgba(255, 55, 145, 55));
                    ui_draw_text_centered(692.0f, ry + 12.0f, 0.56f, ui_rgba(255, 195, 225, 255),
                                          g_theme_names[cfg.menu_theme]);
                } else {
                    ui_draw_ios_switch(742.0f, ry + 8.0f, 48.0f, 24.0f, switch_anim[i], ui_rgba(52, 199, 89, 255));
                }
            }

            /* Description bar at bottom of card */
            ui_draw_rounded_rect(40.0f, 404.0f, SCREEN_W - 80.0f, 28.0f, 10.0f, ui_rgba(10, 13, 24, 160));
            ui_draw_text(54.0f, 411.0f, 0.56f, ui_rgba(190, 210, 240, 235), k_setting_descs[setting_idx]);
        }

        /* ==================== TAB 2: FITUR MOD ==================== */
        else if (active_tab == 2) {
            /* Left list of categories */
            ui_draw_glass_card(24.0f, 88.0f, 300.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            ui_draw_text(44.0f, 104.0f, 0.72f, ui_rgba(140, 220, 255, 240), "KATEGORI FITUR (50+)");

            ui_draw_rounded_rect(38.0f, 140.0f + feat_cursor_y, 272.0f, 40.0f, 13.0f, ui_rgba(10, 132, 255, 85));
            ui_draw_rounded_border(38.0f, 140.0f + feat_cursor_y, 272.0f, 40.0f, 13.0f, ui_rgba(120, 210, 255, 140));

            for (int c = 0; c < 6; c++) {
                float cy = 140.0f + (float)c * 46.0f;
                u32 tc = (c == feat_cat_idx) ? ui_rgba(255, 255, 255, 255) : ui_rgba(195, 208, 235, 215);
                ui_draw_text(52.0f, cy + 12.0f, 0.62f, tc, k_feature_cats[c].title);
            }

            /* Right detail panel */
            ui_draw_glass_card(340.0f, 88.0f, 484.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            const FeatureCategory *fc = &k_feature_cats[feat_cat_idx];
            ui_draw_rounded_rect(360.0f, 108.0f, 78.0f, 24.0f, 12.0f, ui_rgba(255, 55, 145, 75));
            ui_draw_text_centered(399.0f, 113.0f, 0.54f, ui_rgba(255, 210, 235, 255), fc->badge);
            ui_draw_text(360.0f, 140.0f, 0.96f, ui_rgba(255, 255, 255, 255), fc->title);

            for (int j = 0; j < 5; j++) {
                float iy = 186.0f + (float)j * 46.0f;
                ui_draw_rounded_rect(360.0f, iy, 444.0f, 38.0f, 12.0f, ui_rgba(255, 255, 255, 16));
                ui_draw_circle(378.0f, iy + 19.0f, 4.5f, ui_rgba(30, 195, 255, 255), 10);
                ui_draw_text(394.0f, iy + 11.0f, 0.62f, ui_rgba(240, 246, 255, 245), fc->items[j]);
            }
        }

        /* ==================== TAB 3: KONTROL & INFO ==================== */
        else {
            ui_draw_glass_card(24.0f, 88.0f, SCREEN_W - 48.0f, 356.0f, 22.0f,
                               ui_rgba(18, 22, 38, 185), ui_rgba(255, 255, 255, 52));

            ui_draw_text(48.0f, 108.0f, 1.00f, ui_rgba(255, 255, 255, 255), "Kontrol Mod Menu In-Game");

            ui_draw_rounded_rect(48.0f, 152.0f, 360.0f, 126.0f, 18.0f, ui_rgba(10, 132, 255, 45));
            ui_draw_rounded_border(48.0f, 152.0f, 360.0f, 126.0f, 18.0f, ui_rgba(90, 200, 255, 110));
            ui_draw_text(68.0f, 168.0f, 0.62f, ui_rgba(170, 230, 255, 255), "TOMBOL AKTIVASI MENU");
            ui_draw_text(68.0f, 198.0f, 1.25f, ui_rgba(255, 255, 255, 255), "KOTAK ([ ]) + R1");
            ui_draw_text(68.0f, 244.0f, 0.56f, ui_rgba(215, 230, 250, 225), "Tekan bersamaan saat di dalam GTA V");

            ui_draw_rounded_rect(424.0f, 152.0f, 376.0f, 126.0f, 18.0f, ui_rgba(255, 255, 255, 16));
            ui_draw_text(444.0f, 168.0f, 0.62f, ui_rgba(255, 160, 210, 255), "NAVIGASI DI DALAM MENU");
            ui_draw_text(444.0f, 196.0f, 0.60f, ui_rgba(240, 245, 255, 245), "D-Pad Atas / Bawah  : Pilih Menu");
            ui_draw_text(444.0f, 220.0f, 0.60f, ui_rgba(240, 245, 255, 245), "X (Silang)          : Aktifkan / Toggle");
            ui_draw_text(444.0f, 244.0f, 0.60f, ui_rgba(240, 245, 255, 245), "O (Bulat)           : Kembali / Tutup");

            ui_draw_rounded_rect(48.0f, 296.0f, 752.0f, 124.0f, 18.0f, ui_rgba(10, 13, 24, 165));
            ui_draw_text(68.0f, 312.0f, 0.68f, ui_rgba(255, 255, 255, 255), "Melali Project v1.0 - PS3 HEN (BLES01807 XMB Direct)");
            ui_draw_text(68.0f, 340.0f, 0.58f, ui_rgba(190, 205, 235, 230),
                         "Prioritas: GTA V BLES01807 di luar mmCM (/dev_hdd0/game/BLES01807/USRDIR/).");
            ui_draw_text(68.0f, 364.0f, 0.58f, ui_rgba(190, 205, 235, 230),
                         "Drop-in USB0: melaliproject.sprx, EBOOT_BLES01807_HEN.BIN, & update.rpf (opsional).");
            ui_draw_text(68.0f, 388.0f, 0.56f, ui_rgba(130, 230, 165, 240),
                         "Keamanan HEN: EBOOT.BIN & update.rpf asli otomatis dibackup & bisa direstore 1-klik.");
        }

        /* Bottom Footer Bar */
        ui_draw_glass_card(24.0f, 456.0f, SCREEN_W - 48.0f, 40.0f, 14.0f,
                           ui_rgba(18, 22, 38, 175), ui_rgba(255, 255, 255, 42));
        ui_draw_text(44.0f, 468.0f, 0.58f, ui_rgba(215, 225, 245, 235),
                     "[X] Pilih   [L1/R1] Ganti Tab   [Segitiga] Scan Ulang   [PS] Keluar");
        ui_draw_text_right(SCREEN_W - 44.0f, 468.0f, 0.58f, ui_rgba(130, 220, 255, 235),
                           "Melali Project v1.0");

        /* Processing Modal Overlay */
        if (action_busy) {
            ui_draw_rect(0, 0, SCREEN_W, SCREEN_H, ui_rgba(4, 6, 14, 160));
            ui_draw_glass_card(224.0f, 178.0f, 400.0f, 152.0f, 22.0f,
                               ui_rgba(22, 26, 44, 235), ui_rgba(255, 255, 255, 85));
            const char *act_title = (action_type == 1) ? "Memasang Melali Project..."
                                  : (action_type == 2) ? "Mencabut Mod & Restore..."
                                                       : "Memindai Game GTA V...";
            ui_draw_text_centered(424.0f, 206.0f, 0.85f, ui_rgba(255, 255, 255, 255), act_title);
            ui_draw_text_centered(424.0f, 238.0f, 0.58f, ui_rgba(185, 205, 235, 220), "Mohon tunggu, jangan matikan PS3...");
            ui_draw_progress_bar(264.0f, 276.0f, 320.0f, 12.0f, action_anim,
                                 ui_rgba(255, 255, 255, 28),
                                 ui_rgba(255, 65, 155, 255),
                                 ui_rgba(30, 195, 255, 255));
        }

        /* Dynamic Island Toast Notification */
        if (toast.anim_y > -50.0f) {
            float tw = ui_measure_text(toast.text, 0.58f) + 56.0f;
            if (tw < 240.0f) tw = 240.0f;
            if (tw > 760.0f) tw = 760.0f;
            float tx = (SCREEN_W - tw) * 0.5f;
            ui_draw_glass_card(tx, toast.anim_y, tw, 34.0f, 17.0f,
                               ui_rgba(12, 15, 26, 235), ui_rgba(255, 255, 255, 80));
            ui_draw_circle(tx + 18.0f, toast.anim_y + 17.0f, 5.5f, toast.accent, 12);
            ui_draw_text(tx + 32.0f, toast.anim_y + 9.0f, 0.58f, ui_rgba(255, 255, 255, 255), toast.text);
        }

        ui_end_frame();
    }

    return 0;
}
