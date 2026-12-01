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

/* Apple iOS Dark Mode System Palette */
#define COL_BG_TOP      ui_rgba(10, 11, 15, 255)
#define COL_BG_BOT      ui_rgba(15, 16, 22, 255)
#define COL_CARD        ui_rgba(24, 25, 32, 228)
#define COL_CARD_SUB    ui_rgba(16, 17, 23, 215)
#define COL_BORDER      ui_rgba(255, 255, 255, 30)
#define COL_BORDER_HI   ui_rgba(255, 255, 255, 78)
#define COL_DIVIDER     ui_rgba(255, 255, 255, 18)

#define COL_IOS_BLUE    ui_rgba(10, 132, 255, 255)
#define COL_IOS_GREEN   ui_rgba(48, 209, 88, 255)
#define COL_IOS_RED     ui_rgba(255, 69, 58, 255)
#define COL_IOS_ORANGE  ui_rgba(255, 159, 10, 255)
#define COL_IOS_INDIGO  ui_rgba(94, 92, 230, 255)

#define COL_TEXT_PRI    ui_rgba(255, 255, 255, 255)
#define COL_TEXT_SEC    ui_rgba(152, 158, 176, 255)
#define COL_TEXT_TER    ui_rgba(108, 114, 130, 255)

static volatile int g_running = 1;

static void sysutil_exit_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) {
        g_running = 0;
    }
}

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
    BTN_F_R2       = (1 << 11)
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
            break;
        }
    }

    ps->prev = ps->curr;
    ps->curr = mask;
    ps->pressed = mask & (~ps->prev);

    if (mask & (BTN_F_UP | BTN_F_DOWN)) {
        ps->hold_timer++;
        if (ps->hold_timer > 22 && (ps->hold_timer % 6 == 0)) {
            ps->pressed |= (mask & (BTN_F_UP | BTN_F_DOWN));
        }
    } else {
        ps->hold_timer = 0;
    }
}

typedef struct {
    char  text[160];
    u32   accent;
    float timer;
    float anim_y;
} Toast;

static void toast_show(Toast *t, const char *msg, u32 accent) {
    snprintf(t->text, sizeof(t->text), "%s", msg);
    t->accent = accent;
    t->timer = 3.5f;
}

/* ==================== TUTORIAL DATA (5 LANGKAH LENGKAP) ==================== */
typedef struct {
    const char *short_title;
    const char *title;
    const char *badge;
    const char *lines[5];
    const char *tip;
} TutorialStep;

#define NUM_TUTORIAL_STEPS 5

static const TutorialStep k_tutorial[NUM_TUTORIAL_STEPS] = {
    {
        "1. Persiapan HEN",
        "Langkah 1: Aktifkan PS3 HEN & Cek Game",
        "PERSIAPAN",
        {
            "1. Nyalakan PS3 lalu klik [Enable HEN] di menu Game XMB.",
            "2. Pastikan GTA V kamu (BLES01807 di luar mmCM) sudah terinstal.",
            "3. Melali Project otomatis memindai folder:",
            "   /dev_hdd0/game/BLES01807/USRDIR/",
            "4. Cek di tab Beranda apakah status game sudah Terdeteksi."
        },
        "Tips: Jika GTA V belum terdeteksi, tekan [Segitiga] untuk Scan Ulang."
    },
    {
        "2. Siapkan USB0",
        "Langkah 2: Siapkan File Mod di Flashdisk",
        "FLASHDISK",
        {
            "1. Format flashdisk ke FAT32 (MBR).",
            "2. Taruh file mod di folder utama (root) flashdisk:",
            "   - melaliproject.sprx  (file mod menu in-game)",
            "   - EBOOT_BLES01807_HEN.BIN  (EBOOT loader khusus HEN)",
            "   - update.rpf  (opsional, jika memakai mod update.rpf)"
        },
        "Tips: Colok flashdisk ke port USB paling kanan PS3 (USB0 / dev_usb000)."
    },
    {
        "3. Pasang Mod",
        "Langkah 3: Pasang Mod 1-Klik dengan Aman",
        "INSTALASI",
        {
            "1. Pindah ke tab [Beranda] (tekan L1).",
            "2. Pilih tombol biru [Pasang Mod Sekarang] lalu tekan [X].",
            "3. Tunggu proses progress bar selesai (jangan matikan PS3).",
            "4. EBOOT.BIN & update.rpf asli otomatis dibackup (.melali_bak).",
            "5. Pengaturan default di tab [Pengaturan] juga ikut tersimpan."
        },
        "Tips: Kamu bisa ubah FPS Unlock & GTA VI UI kapan saja di tab Pengaturan."
    },
    {
        "4. Buka Mod Menu",
        "Langkah 4: Aktifkan Mod Menu di GTA V",
        "IN-GAME",
        {
            "1. Tekan tombol [PS] -> Quit untuk keluar ke XMB PS3.",
            "2. Jalankan GTA V (BLES01807) langsung dari XMB seperti biasa.",
            "3. Tunggu sampai masuk ke Story Mode / karakter bisa digerakkan.",
            "4. Tekan tombol [KOTAK] + [R1] bersamaan untuk membuka Menu!",
            "5. Navigasi: D-Pad Atas/Bawah (pilih), [X] (aktif), [O] (tutup)."
        },
        "Tips: Jangan aktifkan terlalu banyak spawn kendaraan sekaligus agar stabil."
    },
    {
        "5. Cabut Mod",
        "Langkah 5: Cara Cabut Mod (Restore Original)",
        "UNINSTALL",
        {
            "1. Jika ingin main GTA V normal tanpa mod, buka Melali Project.",
            "2. Di tab [Beranda], pilih tombol merah [Cabut Mod (Restore)].",
            "3. Tekan [X] dan tunggu proses selesai.",
            "4. EBOOT.BIN & update.rpf asli dikembalikan, file .sprx dihapus.",
            "5. GTA V kamu kembali 100% bersih & original tanpa error!"
        },
        "Tips: Backup original tidak pernah ditimpa, jadi aman pasang-cabut berkali-kali."
    }
};

/* ==================== FEATURE CATALOG ==================== */
typedef struct {
    const char *title;
    const char *badge;
    const char *items[5];
} FeatureCategory;

static const FeatureCategory k_feature_cats[6] = {
    {
        "Performance & FPS", "CORE",
        {
            "Real-time FPS Counter Pill (Pojok Kanan Atas)",
            "FPS Unlock / VSync Frame-Cap Patch",
            "Dynamic LOD & Shadow Optimization",
            "Memory Cleaner Anti-Lag untuk PS3",
            "Frametime Stabilizer RSX"
        }
    },
    {
        "Graphics & GTA VI UI", "VISUAL",
        {
            "GTA VI Leonida Rounded Minimap & HUD",
            "5 Preset: Ultra Perf -> GTA VI Vice Glow",
            "Custom Timecycle & Sunset Lighting",
            "Menu iOS Glassmorphism + Spring Animation",
            "Digital KM/H Speedometer & Wanted Pill"
        }
    },
    {
        "Player & Protection", "PLAYER",
        {
            "God Mode / Auto Heal & Full Armor",
            "Never Wanted & Custom Wanted Level (0-5)",
            "Super Jump, Fast Run, Fast Swim, No Ragdoll",
            "Invisibility, Super Punch & Off Radar",
            "Model Changer & Wardrobe Presets"
        }
    },
    {
        "Vehicle & Tuning", "VEHICLE",
        {
            "Spawn Super, Sports, Muscle, Planes, Helis",
            "Vehicle God Mode, Instant Fix & Clean",
            "Full Max Upgrade + Rainbow Neon & Paint",
            "Nitro Speed Boost (L3) & Drift Mode",
            "Flying Car Mode & Seatbelt Lock"
        }
    },
    {
        "Weapons & Fun Guns", "WEAPON",
        {
            "Give All Weapons + Infinite Ammo",
            "No Reload & Rapid Fire Multiplier",
            "Explosive Ammo & Fire Bullets",
            "Teleport Gun, Gravity Gun & Delete Gun",
            "One-Hit Super Damage Toggle"
        }
    },
    {
        "Teleport & World", "WORLD",
        {
            "Instant Waypoint Teleport + 8 Lokasi Populer",
            "Mount Chiliad, LSIA, Maze Bank, Fort Zancudo",
            "Weather: Sunny, Rain, Thunder, Snow, Xmas",
            "Time Control, Freeze Time & Slow Motion",
            "Low Gravity, Clear Area & Traffic Control"
        }
    }
};

/* ==================== SETTINGS DATA ==================== */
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
    "Stealth / Safe Mode HEN"
};

static const char *k_setting_descs[NUM_SETTINGS] = {
    "Tampilkan penghitung FPS real-time di pojok layar",
    "Buka limit 30 FPS & optimasi frame pacing PS3",
    "Pilih preset grafis, shadow, LOD & warna GTA VI",
    "Aktifkan gaya HUD & minimap modern ala GTA VI",
    "Animasi spring halus ala iOS saat buka/tutup menu",
    "Pilih tema tampilan kaca untuk mod menu in-game",
    "Tampilkan kecepatan KM/H saat mengemudi",
    "Langsung aktifkan kebal otomatis saat masuk GTA V",
    "Langsung nonaktifkan polisi otomatis saat masuk game",
    "Mode stabilitas ekstra untuk pengguna PS3 HEN"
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

/* Subtle, tasteful Apple-style dark ambient lighting (NO cheap neon) */
static void draw_ios_ambient_bg(float t) {
    ui_draw_rect_grad_v(0, 0, SCREEN_W, SCREEN_H, COL_BG_TOP, COL_BG_BOT);

    float x1 = 190.0f + sinf(t * 0.25f) * 35.0f;
    float y1 = 110.0f + cosf(t * 0.20f) * 22.0f;
    ui_draw_glow(x1, y1, 250.0f, ui_rgba(10, 132, 255, 36), 28);

    float x2 = 680.0f + cosf(t * 0.22f) * 38.0f;
    float y2 = 400.0f + sinf(t * 0.26f) * 24.0f;
    ui_draw_glow(x2, y2, 270.0f, ui_rgba(94, 92, 230, 32), 28);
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

    int active_tab = 0; /* 0: Beranda, 1: Tutorial, 2: Pengaturan, 3: Fitur */
    float tab_pill_x = 248.0f;
    float page_slide = 0.0f;

    int home_btn_idx = 0;
    float home_btn_anim = 0.0f;

    int tut_step = 0;
    float tut_cursor_y = 0.0f;
    float tut_slide_x = 0.0f;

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
    float splash_timer = 1.15f;
    float action_anim = 0.0f;
    int   action_busy = 0;
    int   action_type = 0; /* 1=install, 2=uninstall, 3=rescan */

    const char *tab_names[4] = { "Beranda", "Tutorial", "Pengaturan", "Fitur Mod" };

    while (g_running) {
        sysUtilCheckCallback();
        pad_poll(&pad);

        float dt = 1.0f / 60.0f;
        time_sec += dt;

        if (splash_timer > 0.0f) {
            splash_timer -= dt;
            if (splash_timer <= 0.0f) {
                splash_timer = 0.0f;
                toast_show(&toast, scanner.last_status,
                           scanner.found_count > 0 ? COL_IOS_GREEN : COL_IOS_ORANGE);
            }
        } else if (action_busy) {
            action_anim += dt * 1.9f;
            if (action_anim >= 1.0f) {
                char msg[160];
                int rc = 0;
                if (action_type == 1) {
                    rc = mod_install_selected(&scanner, &cfg, msg, sizeof(msg));
                    toast_show(&toast, msg, rc == 0 ? COL_IOS_GREEN : COL_IOS_RED);
                } else if (action_type == 2) {
                    rc = mod_uninstall_selected(&scanner, msg, sizeof(msg));
                    toast_show(&toast, msg, rc == 0 ? COL_IOS_BLUE : COL_IOS_RED);
                } else if (action_type == 3) {
                    mod_scan_games(&scanner);
                    toast_show(&toast, scanner.last_status,
                               scanner.found_count > 0 ? COL_IOS_GREEN : COL_IOS_ORANGE);
                }
                action_busy = 0;
                action_anim = 0.0f;
            }
        } else {
            /* Tab switching with smooth slide transition */
            if (pad.pressed & BTN_F_L1) {
                active_tab = (active_tab + 3) % 4;
                page_slide = -18.0f;
            }
            if (pad.pressed & BTN_F_R1) {
                active_tab = (active_tab + 1) % 4;
                page_slide = 18.0f;
            }
            if (pad.pressed & BTN_F_TRIANGLE) {
                action_busy = 1;
                action_type = 3;
                action_anim = 0.0f;
            }

            /* Tab 0: Beranda */
            if (active_tab == 0) {
                int installed = (scanner.selected_game >= 0 && scanner.games[scanner.selected_game].mod_installed);
                int max_btns = installed ? 3 : 2;
                if (home_btn_idx >= max_btns) home_btn_idx = max_btns - 1;

                if (pad.pressed & BTN_F_UP)   home_btn_idx = (home_btn_idx + max_btns - 1) % max_btns;
                if (pad.pressed & BTN_F_DOWN) home_btn_idx = (home_btn_idx + 1) % max_btns;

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
                    if (!installed) {
                        action_busy = 1;
                        action_type = (home_btn_idx == 0) ? 1 : 3;
                        action_anim = 0.0f;
                    } else {
                        action_busy = 1;
                        action_type = (home_btn_idx == 0) ? 2 : (home_btn_idx == 1 ? 1 : 3);
                        action_anim = 0.0f;
                    }
                }
            }
            /* Tab 1: Tutorial */
            else if (active_tab == 1) {
                if ((pad.pressed & BTN_F_UP) || (pad.pressed & BTN_F_LEFT)) {
                    tut_step = (tut_step + NUM_TUTORIAL_STEPS - 1) % NUM_TUTORIAL_STEPS;
                    tut_slide_x = -16.0f;
                }
                if ((pad.pressed & BTN_F_DOWN) || (pad.pressed & BTN_F_RIGHT) || (pad.pressed & BTN_F_CROSS)) {
                    tut_step = (tut_step + 1) % NUM_TUTORIAL_STEPS;
                    tut_slide_x = 16.0f;
                }
            }
            /* Tab 2: Pengaturan */
            else if (active_tab == 2) {
                if (pad.pressed & BTN_F_UP)   setting_idx = (setting_idx + NUM_SETTINGS - 1) % NUM_SETTINGS;
                if (pad.pressed & BTN_F_DOWN) setting_idx = (setting_idx + 1) % NUM_SETTINGS;

                if ((pad.pressed & BTN_F_CROSS) || (pad.pressed & BTN_F_RIGHT)) {
                    setting_toggle(&cfg, setting_idx, 1);
                    mod_config_save(&cfg);
                } else if (pad.pressed & BTN_F_LEFT) {
                    setting_toggle(&cfg, setting_idx, -1);
                    mod_config_save(&cfg);
                }
            }
            /* Tab 3: Fitur */
            else if (active_tab == 3) {
                if (pad.pressed & BTN_F_UP)   feat_cat_idx = (feat_cat_idx + 5) % 6;
                if (pad.pressed & BTN_F_DOWN) feat_cat_idx = (feat_cat_idx + 1) % 6;
            }
        }

        /* Smooth spring animations */
        float target_tab_x = 248.0f + (float)active_tab * 96.0f;
        tab_pill_x  = ui_lerp(tab_pill_x, target_tab_x, 0.24f);
        page_slide  = ui_lerp(page_slide, 0.0f, 0.22f);
        home_btn_anim = ui_lerp(home_btn_anim, (float)home_btn_idx, 0.25f);
        tut_cursor_y  = ui_lerp(tut_cursor_y, (float)tut_step * 52.0f, 0.25f);
        tut_slide_x   = ui_lerp(tut_slide_x, 0.0f, 0.22f);

        int vis_rows = 6;
        float desired_scroll = 0.0f;
        if (setting_idx >= vis_rows) desired_scroll = (float)(setting_idx - vis_rows + 1);
        setting_scroll   = ui_lerp(setting_scroll, desired_scroll, 0.24f);
        setting_cursor_y = ui_lerp(setting_cursor_y, ((float)setting_idx - setting_scroll) * 44.0f, 0.25f);

        for (int i = 0; i < NUM_SETTINGS; i++) {
            switch_anim[i] = ui_lerp(switch_anim[i], (float)setting_get_bool(&cfg, i), 0.26f);
        }

        feat_cursor_y = ui_lerp(feat_cursor_y, (float)feat_cat_idx * 46.0f, 0.25f);

        if (toast.timer > 0.0f) {
            toast.timer -= dt;
            toast.anim_y = ui_lerp(toast.anim_y, 12.0f, 0.22f);
        } else {
            toast.anim_y = ui_lerp(toast.anim_y, -60.0f, 0.20f);
        }

        /* ==================== RENDER FRAME ==================== */
        ui_begin_frame(COL_BG_TOP);
        draw_ios_ambient_bg(time_sec);

        /* Minimalist Apple Splash Screen */
        if (splash_timer > 0.0f) {
            float prog = 1.0f - (splash_timer / 1.15f);
            float lift = (1.0f - ui_clamp(prog * 3.0f, 0.0f, 1.0f)) * 18.0f;

            /* iOS App Squircle Icon */
            ui_draw_rounded_rect(392.0f, 140.0f + lift, 64.0f, 64.0f, 16.0f, COL_IOS_BLUE);
            ui_draw_rounded_border(392.0f, 140.0f + lift, 64.0f, 64.0f, 16.0f, ui_rgba(255, 255, 255, 95));
            ui_draw_text_centered(424.0f, 155.0f + lift, 1.45f, COL_TEXT_PRI, "M");

            ui_draw_text_centered(424.0f, 224.0f + lift, 1.25f, COL_TEXT_PRI, "Melali Project");
            ui_draw_text_centered(424.0f, 260.0f + lift, 0.62f, COL_TEXT_SEC, "Memindai GTA V BLES01807 (PS3 HEN)...");

            ui_draw_progress_bar(304.0f, 304.0f + lift, 240.0f, 6.0f, prog,
                                 ui_rgba(255, 255, 255, 24), COL_IOS_BLUE, COL_IOS_INDIGO);
            ui_end_frame();
            continue;
        }

        /* ==================== TOP iOS FLOATING NAVBAR ==================== */
        ui_draw_glass_card(24.0f, 16.0f, SCREEN_W - 48.0f, 52.0f, 18.0f, COL_CARD, COL_BORDER);

        /* Left App Squircle & Name */
        ui_draw_rounded_rect(38.0f, 27.0f, 30.0f, 30.0f, 8.0f, COL_IOS_BLUE);
        ui_draw_text_centered(53.0f, 33.0f, 0.72f, COL_TEXT_PRI, "M");
        ui_draw_text(78.0f, 32.0f, 0.80f, COL_TEXT_PRI, "Melali Project");

        /* Centered Segmented Control Pill */
        ui_draw_rounded_rect(244.0f, 24.0f, 392.0f, 36.0f, 12.0f, ui_rgba(255, 255, 255, 14));
        ui_draw_rounded_rect(tab_pill_x, 27.0f, 92.0f, 30.0f, 10.0f, ui_rgba(255, 255, 255, 38));
        ui_draw_rounded_border(tab_pill_x, 27.0f, 92.0f, 30.0f, 10.0f, ui_rgba(255, 255, 255, 70));

        for (int i = 0; i < 4; i++) {
            u32 tc = (i == active_tab) ? COL_TEXT_PRI : COL_TEXT_SEC;
            ui_draw_text_centered(248.0f + (float)i * 96.0f + 46.0f, 35.0f, 0.60f, tc, tab_names[i]);
        }

        /* Right Minimal Trigger Badge */
        ui_draw_rounded_rect(666.0f, 28.0f, 142.0f, 28.0f, 14.0f, ui_rgba(10, 132, 255, 32));
        ui_draw_rounded_border(666.0f, 28.0f, 142.0f, 28.0f, 14.0f, ui_rgba(10, 132, 255, 95));
        ui_draw_text_centered(737.0f, 35.0f, 0.56f, ui_rgba(130, 195, 255, 255), "Menu: [ ] + R1");

        float ox = page_slide;

        /* ==================== TAB 0: BERANDA (INSTALLER) ==================== */
        if (active_tab == 0) {
            /* Left Titanium Status Card */
            ui_draw_glass_card(24.0f + ox, 84.0f, 460.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);

            int has_game = (scanner.selected_game >= 0 && scanner.games[scanner.selected_game].found);
            GtaGameInfo *sel = has_game ? &scanner.games[scanner.selected_game] : NULL;

            ui_draw_text(44.0f + ox, 102.0f, 0.54f, COL_TEXT_SEC, "PS3 HEN  •  XMB DIRECT SCANNER");
            ui_draw_text(44.0f + ox, 122.0f, 1.05f, COL_TEXT_PRI, "Grand Theft Auto V");

            /* Status Pill */
            float pulse = 0.70f + 0.30f * sinf(time_sec * 3.5f);
            u32 dot_col = COL_IOS_RED;
            const char *st_text = "GTA V BLES01807 Tidak Ditemukan";
            if (has_game) {
                if (sel->mod_installed) {
                    dot_col = COL_IOS_GREEN;
                    st_text = "Mod Melali Project Terpasang";
                } else {
                    dot_col = COL_IOS_ORANGE;
                    st_text = "Game Terdeteksi  •  Belum Ada Mod";
                }
            }

            ui_draw_rounded_rect(44.0f + ox, 162.0f, 420.0f, 42.0f, 14.0f, COL_CARD_SUB);
            ui_draw_rounded_border(44.0f + ox, 162.0f, 420.0f, 42.0f, 14.0f, COL_BORDER);
            ui_draw_glow(66.0f + ox, 183.0f, 13.0f, ui_with_alpha(dot_col, pulse * 0.45f), 14);
            ui_draw_circle(66.0f + ox, 183.0f, 5.5f, dot_col, 14);
            ui_draw_text(82.0f + ox, 174.0f, 0.66f, COL_TEXT_PRI, st_text);

            /* iOS Grouped Info Rows */
            ui_draw_rounded_rect(44.0f + ox, 218.0f, 420.0f, 148.0f, 16.0f, COL_CARD_SUB);
            ui_draw_rounded_border(44.0f + ox, 218.0f, 420.0f, 148.0f, 16.0f, COL_BORDER);

            const char *reg_str  = has_game ? sel->region : "Tidak ada di /dev_hdd0/game/";
            const char *bak_str  = (has_game && sel->has_backup) ? "Tersedia (Aman)" : "Otomatis saat pasang";
            const char *urpf_str = (has_game && sel->has_update_rpf) ? "Terdeteksi" : "Tidak ditemukan";
            const char *sprx_str = scanner.sprx_payload_ready ? "Siap Dipasang" : "Siap (Drop USB0)";

            ui_draw_text(60.0f + ox, 230.0f, 0.58f, COL_TEXT_SEC, "Region Game");
            ui_draw_text_right(448.0f + ox, 230.0f, 0.58f, COL_TEXT_PRI, reg_str);
            ui_draw_rect(60.0f + ox, 255.0f, 388.0f, 1.0f, COL_DIVIDER);

            ui_draw_text(60.0f + ox, 266.0f, 0.58f, COL_TEXT_SEC, "Backup EBOOT");
            ui_draw_text_right(448.0f + ox, 266.0f, 0.58f, COL_IOS_GREEN, bak_str);
            ui_draw_rect(60.0f + ox, 291.0f, 388.0f, 1.0f, COL_DIVIDER);

            ui_draw_text(60.0f + ox, 302.0f, 0.58f, COL_TEXT_SEC, "update.rpf");
            ui_draw_text_right(448.0f + ox, 302.0f, 0.58f, COL_TEXT_PRI, urpf_str);
            ui_draw_rect(60.0f + ox, 327.0f, 388.0f, 1.0f, COL_DIVIDER);

            ui_draw_text(60.0f + ox, 338.0f, 0.58f, COL_TEXT_SEC, "Payload SPRX");
            ui_draw_text_right(448.0f + ox, 338.0f, 0.58f, ui_rgba(120, 195, 255, 255), sprx_str);

            /* Bottom Quick Tip */
            ui_draw_rounded_rect(44.0f + ox, 380.0f, 420.0f, 46.0f, 14.0f, ui_rgba(10, 132, 255, 22));
            ui_draw_text(60.0f + ox, 390.0f, 0.56f, ui_rgba(140, 200, 255, 255), "Bingung cara pasang? Tekan [R1] buka tab Tutorial!");
            ui_draw_text(60.0f + ox, 407.0f, 0.52f, COL_TEXT_SEC, "Panduan lengkap step-by-step PS3 HEN BLES01807 ada di dalam.");

            /* Right Action Card */
            ui_draw_glass_card(500.0f + ox, 84.0f, 324.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);

            ui_draw_text(520.0f + ox, 102.0f, 0.54f, COL_TEXT_SEC, "MANAJER MOD");
            ui_draw_text(520.0f + ox, 122.0f, 0.96f, COL_TEXT_PRI, "Aksi Cepat");

            int installed = (has_game && sel->mod_installed);
            int btn_count = installed ? 3 : 2;

            /* Subtle iOS focus ring */
            float sel_by = 172.0f + home_btn_anim * 66.0f;
            ui_draw_rounded_rect(516.0f + ox, sel_by - 4.0f, 292.0f, 58.0f, 17.0f, ui_rgba(255, 255, 255, 20));
            ui_draw_rounded_border(516.0f + ox, sel_by - 4.0f, 292.0f, 58.0f, 17.0f, COL_BORDER_HI);

            for (int b = 0; b < btn_count; b++) {
                float by = 172.0f + (float)b * 66.0f;
                u32 bg_col = ui_rgba(255, 255, 255, 22);
                const char *lbl = "";

                if (!installed) {
                    if (b == 0) { bg_col = COL_IOS_BLUE; lbl = "Pasang Mod Sekarang"; }
                    else        { bg_col = ui_rgba(255, 255, 255, 24); lbl = "Scan Ulang Game"; }
                } else {
                    if (b == 0)      { bg_col = COL_IOS_RED;   lbl = "Cabut Mod (Restore)"; }
                    else if (b == 1) { bg_col = COL_IOS_GREEN; lbl = "Update / Pasang Ulang"; }
                    else             { bg_col = ui_rgba(255, 255, 255, 24); lbl = "Scan Ulang Game"; }
                }

                ui_draw_rounded_rect(520.0f + ox, by, 284.0f, 50.0f, 14.0f, bg_col);
                ui_draw_text_centered(662.0f + ox, by + 16.0f, 0.70f, COL_TEXT_PRI, lbl);
            }

            /* Active Preset Summary Box */
            ui_draw_rounded_rect(520.0f + ox, 376.0f, 284.0f, 50.0f, 14.0f, COL_CARD_SUB);
            ui_draw_rounded_border(520.0f + ox, 376.0f, 284.0f, 50.0f, 14.0f, COL_BORDER);
            ui_draw_text(534.0f + ox, 385.0f, 0.52f, COL_TEXT_SEC, "Preset Grafis & HUD:");
            ui_draw_text(534.0f + ox, 403.0f, 0.56f, COL_TEXT_PRI, g_graphics_names[cfg.graphics_quality]);
        }

        /* ==================== TAB 1: TUTORIAL PASANG MOD ==================== */
        else if (active_tab == 1) {
            /* Left Step Sidebar */
            ui_draw_glass_card(24.0f + ox, 84.0f, 248.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);
            ui_draw_text(44.0f + ox, 102.0f, 0.54f, COL_TEXT_SEC, "PANDUAN PS3 HEN");
            ui_draw_text(44.0f + ox, 122.0f, 0.88f, COL_TEXT_PRI, "5 Langkah Mudah");

            /* Animated active step pill */
            ui_draw_rounded_rect(38.0f + ox, 162.0f + tut_cursor_y, 220.0f, 44.0f, 13.0f, ui_rgba(10, 132, 255, 52));
            ui_draw_rounded_border(38.0f + ox, 162.0f + tut_cursor_y, 220.0f, 44.0f, 13.0f, ui_rgba(10, 132, 255, 145));

            for (int s = 0; s < NUM_TUTORIAL_STEPS; s++) {
                float sy = 162.0f + (float)s * 52.0f;
                u32 dot = (s == tut_step) ? COL_IOS_BLUE : (s < tut_step ? COL_IOS_GREEN : ui_rgba(255, 255, 255, 45));
                u32 tc  = (s == tut_step) ? COL_TEXT_PRI : COL_TEXT_SEC;
                ui_draw_circle(54.0f + ox, sy + 22.0f, 5.0f, dot, 12);
                ui_draw_text(68.0f + ox, sy + 14.0f, 0.62f, tc, k_tutorial[s].short_title);
            }

            /* Right Step Detail Card */
            float rx = 288.0f + ox + tut_slide_x;
            ui_draw_glass_card(rx, 84.0f, 536.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);

            const TutorialStep *ts = &k_tutorial[tut_step];

            /* Step badge + counter */
            ui_draw_rounded_rect(rx + 22.0f, 104.0f, 108.0f, 24.0f, 12.0f, ui_rgba(10, 132, 255, 42));
            ui_draw_text_centered(rx + 76.0f, 109.0f, 0.52f, ui_rgba(130, 195, 255, 255), ts->badge);

            char step_cnt[24];
            snprintf(step_cnt, sizeof(step_cnt), "Langkah %d / %d", tut_step + 1, NUM_TUTORIAL_STEPS);
            ui_draw_text_right(rx + 514.0f, 109.0f, 0.56f, COL_TEXT_SEC, step_cnt);

            ui_draw_text(rx + 22.0f, 140.0f, 0.90f, COL_TEXT_PRI, ts->title);
            ui_draw_rect(rx + 22.0f, 174.0f, 492.0f, 1.0f, COL_DIVIDER);

            /* Instruction lines */
            ui_draw_rounded_rect(rx + 22.0f, 188.0f, 492.0f, 174.0f, 16.0f, COL_CARD_SUB);
            ui_draw_rounded_border(rx + 22.0f, 188.0f, 492.0f, 174.0f, 16.0f, COL_BORDER);
            for (int l = 0; l < 5; l++) {
                ui_draw_text(rx + 38.0f, 202.0f + (float)l * 31.0f, 0.58f, COL_TEXT_PRI, ts->lines[l]);
            }

            /* Bottom Tip Box */
            ui_draw_rounded_rect(rx + 22.0f, 374.0f, 492.0f, 34.0f, 11.0f, ui_rgba(48, 209, 88, 26));
            ui_draw_text(rx + 36.0f, 383.0f, 0.54f, ui_rgba(135, 235, 160, 255), ts->tip);

            /* Progress Dots */
            for (int d = 0; d < NUM_TUTORIAL_STEPS; d++) {
                float dx = rx + 236.0f + (float)d * 16.0f;
                float r  = (d == tut_step) ? 4.5f : 3.0f;
                u32 dc   = (d == tut_step) ? COL_IOS_BLUE : ui_rgba(255, 255, 255, 45);
                ui_draw_circle(dx, 426.0f, r, dc, 10);
            }
        }

        /* ==================== TAB 2: PENGATURAN (iOS SETTINGS) ==================== */
        else if (active_tab == 2) {
            ui_draw_glass_card(24.0f + ox, 84.0f, SCREEN_W - 48.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);

            ui_draw_text(44.0f + ox, 102.0f, 0.88f, COL_TEXT_PRI, "Pengaturan Default Mod");
            ui_draw_text_right(SCREEN_W - 44.0f + ox, 108.0f, 0.54f, COL_TEXT_SEC,
                               "Disimpan otomatis ke /dev_hdd0/tmp/melaliproject.cfg");

            float list_y = 140.0f;
            ui_draw_rounded_rect(40.0f + ox, list_y + setting_cursor_y, SCREEN_W - 80.0f, 40.0f, 12.0f,
                                 ui_rgba(255, 255, 255, 20));
            ui_draw_rounded_border(40.0f + ox, list_y + setting_cursor_y, SCREEN_W - 80.0f, 40.0f, 12.0f,
                                   ui_rgba(255, 255, 255, 58));

            for (int i = 0; i < NUM_SETTINGS; i++) {
                float ry = list_y + ((float)i - setting_scroll) * 44.0f;
                if (ry < list_y - 10.0f || ry > list_y + 235.0f) continue;

                u32 tc = (i == setting_idx) ? COL_TEXT_PRI : ui_rgba(205, 210, 225, 230);
                ui_draw_text(56.0f + ox, ry + 11.0f, 0.66f, tc, k_setting_labels[i]);

                if (i == 2) {
                    ui_draw_rounded_rect(544.0f + ox, ry + 6.0f, 248.0f, 28.0f, 10.0f, ui_rgba(10, 132, 255, 40));
                    ui_draw_text_centered(668.0f + ox, ry + 12.0f, 0.56f, ui_rgba(135, 200, 255, 255),
                                          g_graphics_names[cfg.graphics_quality]);
                } else if (i == 5) {
                    ui_draw_rounded_rect(592.0f + ox, ry + 6.0f, 200.0f, 28.0f, 10.0f, ui_rgba(94, 92, 230, 48));
                    ui_draw_text_centered(692.0f + ox, ry + 12.0f, 0.56f, ui_rgba(190, 190, 255, 255),
                                          g_theme_names[cfg.menu_theme]);
                } else {
                    ui_draw_ios_switch(742.0f + ox, ry + 8.0f, 48.0f, 24.0f, switch_anim[i], COL_IOS_GREEN);
                }
            }

            ui_draw_rounded_rect(40.0f + ox, 404.0f, SCREEN_W - 80.0f, 28.0f, 10.0f, COL_CARD_SUB);
            ui_draw_text(54.0f + ox, 410.0f, 0.55f, COL_TEXT_SEC, k_setting_descs[setting_idx]);
        }

        /* ==================== TAB 3: FITUR MOD ==================== */
        else {
            ui_draw_glass_card(24.0f + ox, 84.0f, 288.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);
            ui_draw_text(44.0f + ox, 102.0f, 0.54f, COL_TEXT_SEC, "KATALOG 50+ FITUR");
            ui_draw_text(44.0f + ox, 122.0f, 0.86f, COL_TEXT_PRI, "Kategori Menu");

            ui_draw_rounded_rect(38.0f + ox, 158.0f + feat_cursor_y, 260.0f, 40.0f, 12.0f, ui_rgba(10, 132, 255, 52));
            ui_draw_rounded_border(38.0f + ox, 158.0f + feat_cursor_y, 260.0f, 40.0f, 12.0f, ui_rgba(10, 132, 255, 145));

            for (int c = 0; c < 6; c++) {
                float cy = 158.0f + (float)c * 46.0f;
                u32 tc = (c == feat_cat_idx) ? COL_TEXT_PRI : COL_TEXT_SEC;
                ui_draw_text(54.0f + ox, cy + 12.0f, 0.62f, tc, k_feature_cats[c].title);
            }

            ui_draw_glass_card(328.0f + ox, 84.0f, 496.0f, 360.0f, 22.0f, COL_CARD, COL_BORDER);
            const FeatureCategory *fc = &k_feature_cats[feat_cat_idx];

            ui_draw_rounded_rect(350.0f + ox, 104.0f, 76.0f, 24.0f, 12.0f, ui_rgba(10, 132, 255, 42));
            ui_draw_text_centered(388.0f + ox, 109.0f, 0.52f, ui_rgba(130, 195, 255, 255), fc->badge);
            ui_draw_text(350.0f + ox, 138.0f, 0.96f, COL_TEXT_PRI, fc->title);

            for (int j = 0; j < 5; j++) {
                float iy = 186.0f + (float)j * 46.0f;
                ui_draw_rounded_rect(350.0f + ox, iy, 452.0f, 38.0f, 12.0f, COL_CARD_SUB);
                ui_draw_rounded_border(350.0f + ox, iy, 452.0f, 38.0f, 12.0f, COL_BORDER);
                ui_draw_circle(368.0f + ox, iy + 19.0f, 4.0f, COL_IOS_BLUE, 10);
                ui_draw_text(384.0f + ox, iy + 11.0f, 0.60f, COL_TEXT_PRI, fc->items[j]);
            }
        }

        /* ==================== BOTTOM FOOTER ==================== */
        ui_draw_glass_card(24.0f, 456.0f, SCREEN_W - 48.0f, 40.0f, 14.0f, COL_CARD, COL_BORDER);
        const char *hint = (active_tab == 1)
            ? "[Kiri/Kanan/X] Ganti Langkah   [L1/R1] Ganti Tab   [PS] Keluar"
            : "[X] Pilih   [L1/R1] Ganti Tab   [Segitiga] Scan Ulang   [PS] Keluar";
        ui_draw_text(44.0f, 468.0f, 0.56f, COL_TEXT_SEC, hint);
        ui_draw_text_right(SCREEN_W - 44.0f, 468.0f, 0.56f, COL_TEXT_TER, "Melali Project v1.1 • PS3 HEN");

        /* Processing Modal Overlay */
        if (action_busy) {
            ui_draw_rect(0, 0, SCREEN_W, SCREEN_H, ui_rgba(6, 7, 10, 185));
            ui_draw_glass_card(224.0f, 178.0f, 400.0f, 152.0f, 22.0f, COL_CARD, COL_BORDER_HI);
            const char *act_title = (action_type == 1) ? "Memasang Melali Project..."
                                  : (action_type == 2) ? "Mencabut Mod & Restore..."
                                                       : "Memindai Game GTA V...";
            ui_draw_text_centered(424.0f, 206.0f, 0.84f, COL_TEXT_PRI, act_title);
            ui_draw_text_centered(424.0f, 238.0f, 0.58f, COL_TEXT_SEC, "Mohon tunggu, jangan matikan PS3...");
            ui_draw_progress_bar(264.0f, 278.0f, 320.0f, 8.0f, action_anim,
                                 ui_rgba(255, 255, 255, 22), COL_IOS_BLUE, COL_IOS_INDIGO);
        }

        /* Dynamic Island Toast */
        if (toast.anim_y > -50.0f) {
            float tw = ui_measure_text(toast.text, 0.56f) + 52.0f;
            if (tw < 220.0f) tw = 220.0f;
            if (tw > 760.0f) tw = 760.0f;
            float tx = (SCREEN_W - tw) * 0.5f;
            ui_draw_glass_card(tx, toast.anim_y, tw, 34.0f, 17.0f,
                               ui_rgba(18, 19, 26, 245), COL_BORDER_HI);
            ui_draw_circle(tx + 18.0f, toast.anim_y + 17.0f, 5.0f, toast.accent, 12);
            ui_draw_text(tx + 32.0f, toast.anim_y + 9.0f, 0.56f, COL_TEXT_PRI, toast.text);
        }

        ui_end_frame();
    }

    return 0;
}
