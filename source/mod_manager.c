#include "mod_manager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define APP_PAYLOAD_DIR "/dev_hdd0/game/MLPR00001/USRDIR/payload"
#define TMP_SPRX_PATH   "/dev_hdd0/tmp/melaliproject.sprx"
#define TMP_CFG_PATH    "/dev_hdd0/tmp/melaliproject.cfg"

const char *g_graphics_names[5] = {
    "Ultra Performance (Max FPS)",
    "Balanced (PS3 Optimal)",
    "High Quality",
    "Cinematic",
    "GTA VI Vice Glow"
};

const char *g_theme_names[4] = {
    "iOS Dark Glass",
    "iOS Frosted Light",
    "Vice Neon",
    "Midnight Obsidian"
};

typedef struct {
    const char *title_id;
    const char *region;
} KnownTitle;

static const KnownTitle k_gtav_titles[MAX_GTAV_GAMES] = {
    { "BLES01807", "BLES01807 (HEN XMB Direct)" },
    { "NPEB01283", "NPEB01283 (EUR PSN/PKG)" },
    { "BLUS31156", "BLUS31156 (USA Disc/XMB)" },
    { "NPUB31154", "NPUB31154 (USA PSN/PKG)" },
    { "BLJM61019", "BLJM61019 (JPN Disc)" },
    { "BLAS50639", "BLAS50639 (ASIA Disc)" }
};

static int file_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0);
}

static int copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) return -1;

    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -2;
    }

    static unsigned char buf[65536];
    size_t n;
    int err = 0;

    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            err = -3;
            break;
        }
    }

    fclose(out);
    fclose(in);
    return err;
}

static int find_sprx_source(char *out_path, int max_len) {
    const char *candidates[] = {
        "/dev_usb000/melaliproject.sprx",
        "/dev_usb001/melaliproject.sprx",
        APP_PAYLOAD_DIR "/melaliproject.sprx"
    };
    for (int i = 0; i < 3; i++) {
        if (file_exists(candidates[i])) {
            snprintf(out_path, max_len, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

static int find_eboot_source(const char *title_id, char *out_path, int max_len) {
    char p[192];
    const char *roots[] = { "/dev_usb000", "/dev_usb001", APP_PAYLOAD_DIR };
    for (int i = 0; i < 3; i++) {
        snprintf(p, sizeof(p), "%s/EBOOT_%s_HEN.BIN", roots[i], title_id);
        if (file_exists(p)) { snprintf(out_path, max_len, "%s", p); return 1; }

        snprintf(p, sizeof(p), "%s/EBOOT_%s.BIN", roots[i], title_id);
        if (file_exists(p)) { snprintf(out_path, max_len, "%s", p); return 1; }

        snprintf(p, sizeof(p), "%s/EBOOT_HEN.BIN", roots[i]);
        if (file_exists(p)) { snprintf(out_path, max_len, "%s", p); return 1; }

        snprintf(p, sizeof(p), "%s/EBOOT_MOD.BIN", roots[i]);
        if (file_exists(p)) { snprintf(out_path, max_len, "%s", p); return 1; }
    }
    return 0;
}

static int find_update_rpf_source(char *out_path, int max_len) {
    const char *candidates[] = {
        "/dev_usb000/update.rpf",
        "/dev_usb001/update.rpf",
        APP_PAYLOAD_DIR "/update.rpf"
    };
    for (int i = 0; i < 3; i++) {
        if (file_exists(candidates[i])) {
            snprintf(out_path, max_len, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

void mod_config_defaults(MelaliConfig *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->fps_counter      = 1;
    cfg->fps_unlock       = 1;
    cfg->graphics_quality = 4; /* GTA VI Vice Glow */
    cfg->gta6_ui_style    = 1;
    cfg->ios_animations   = 1;
    cfg->menu_theme       = 0; /* iOS Dark Glass */
    cfg->auto_godmode     = 0;
    cfg->never_wanted     = 0;
    cfg->speedometer      = 1;
    cfg->anti_ban_stealth = 1;
}

int mod_config_load(MelaliConfig *cfg) {
    mod_config_defaults(cfg);
    FILE *f = fopen(TMP_CFG_PATH, "r");
    if (!f) return -1;

    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char key[64];
        int val = 0;
        if (sscanf(line, "%63[^=]=%d", key, &val) == 2) {
            if (strcmp(key, "fps_counter") == 0) cfg->fps_counter = val ? 1 : 0;
            else if (strcmp(key, "fps_unlock") == 0) cfg->fps_unlock = val ? 1 : 0;
            else if (strcmp(key, "graphics_quality") == 0) cfg->graphics_quality = (val >= 0 && val <= 4) ? val : 1;
            else if (strcmp(key, "gta6_ui_style") == 0) cfg->gta6_ui_style = val ? 1 : 0;
            else if (strcmp(key, "ios_animations") == 0) cfg->ios_animations = val ? 1 : 0;
            else if (strcmp(key, "menu_theme") == 0) cfg->menu_theme = (val >= 0 && val <= 3) ? val : 0;
            else if (strcmp(key, "auto_godmode") == 0) cfg->auto_godmode = val ? 1 : 0;
            else if (strcmp(key, "never_wanted") == 0) cfg->never_wanted = val ? 1 : 0;
            else if (strcmp(key, "speedometer") == 0) cfg->speedometer = val ? 1 : 0;
            else if (strcmp(key, "anti_ban_stealth") == 0) cfg->anti_ban_stealth = val ? 1 : 0;
        }
    }
    fclose(f);
    return 0;
}

int mod_config_save(const MelaliConfig *cfg) {
    FILE *f = fopen(TMP_CFG_PATH, "w");
    if (!f) return -1;

    fprintf(f, "# Melali Project GTA V PS3 Config\n");
    fprintf(f, "trigger=SQUARE+R1\n");
    fprintf(f, "fps_counter=%d\n", cfg->fps_counter);
    fprintf(f, "fps_unlock=%d\n", cfg->fps_unlock);
    fprintf(f, "graphics_quality=%d\n", cfg->graphics_quality);
    fprintf(f, "gta6_ui_style=%d\n", cfg->gta6_ui_style);
    fprintf(f, "ios_animations=%d\n", cfg->ios_animations);
    fprintf(f, "menu_theme=%d\n", cfg->menu_theme);
    fprintf(f, "auto_godmode=%d\n", cfg->auto_godmode);
    fprintf(f, "never_wanted=%d\n", cfg->never_wanted);
    fprintf(f, "speedometer=%d\n", cfg->speedometer);
    fprintf(f, "anti_ban_stealth=%d\n", cfg->anti_ban_stealth);
    fclose(f);
    return 0;
}

void mod_scan_games(ModScannerState *st) {
    memset(st, 0, sizeof(*st));
    st->selected_game = -1;

    char tmp[192];
    st->sprx_payload_ready = find_sprx_source(tmp, sizeof(tmp));

    for (int i = 0; i < MAX_GTAV_GAMES; i++) {
        GtaGameInfo *g = &st->games[i];
        snprintf(g->title_id, sizeof(g->title_id), "%s", k_gtav_titles[i].title_id);
        snprintf(g->region,   sizeof(g->region),   "%s", k_gtav_titles[i].region);
        snprintf(g->usrdir,   sizeof(g->usrdir),   "/dev_hdd0/game/%s/USRDIR", g->title_id);

        if (file_exists(g->usrdir)) {
            g->found = 1;
            st->found_count++;
            if (st->selected_game < 0) st->selected_game = i;

            char eboot[192], bak[192], flag[192], urpf[192], urpf_bak[192];
            snprintf(eboot,    sizeof(eboot),    "%s/EBOOT.BIN", g->usrdir);
            snprintf(bak,      sizeof(bak),      "%s/EBOOT.BIN.melali_bak", g->usrdir);
            snprintf(urpf,     sizeof(urpf),     "%s/update.rpf", g->usrdir);
            snprintf(urpf_bak, sizeof(urpf_bak), "%s/update.rpf.melali_bak", g->usrdir);
            snprintf(flag,     sizeof(flag),     "%s/melali_installed.flag", g->usrdir);

            g->has_eboot      = file_exists(eboot);
            g->has_update_rpf = file_exists(urpf);
            g->has_backup     = (file_exists(bak) || file_exists(urpf_bak));
            g->mod_installed  = (file_exists(flag) || file_exists(TMP_SPRX_PATH) || g->has_backup);

            if (find_eboot_source(g->title_id, tmp, sizeof(tmp))) {
                st->eboot_payload_ready = 1;
            }
        }
    }

    if (st->found_count == 0) {
        snprintf(st->last_status, sizeof(st->last_status),
                 "GTA V PS3 tidak terdeteksi di /dev_hdd0/game/");
    } else {
        GtaGameInfo *sel = &st->games[st->selected_game];
        snprintf(st->last_status, sizeof(st->last_status),
                 "Terdeteksi %s - Status: %s",
                 sel->title_id,
                 sel->mod_installed ? "Mod Terpasang" : "Belum Terpasang");
    }
}

int mod_install_selected(ModScannerState *st, const MelaliConfig *cfg, char *out_msg, int msg_len) {
    if (st->selected_game < 0 || st->selected_game >= MAX_GTAV_GAMES || !st->games[st->selected_game].found) {
        snprintf(out_msg, msg_len, "Gagal: GTA V tidak ditemukan di HDD PS3.");
        return -1;
    }

    GtaGameInfo *g = &st->games[st->selected_game];
    char eboot[192], bak[192], urpf[192], urpf_bak[192], flag[192];
    char src_sprx[192], src_eboot[192], src_urpf[192];

    snprintf(eboot,    sizeof(eboot),    "%s/EBOOT.BIN", g->usrdir);
    snprintf(bak,      sizeof(bak),      "%s/EBOOT.BIN.melali_bak", g->usrdir);
    snprintf(urpf,     sizeof(urpf),     "%s/update.rpf", g->usrdir);
    snprintf(urpf_bak, sizeof(urpf_bak), "%s/update.rpf.melali_bak", g->usrdir);
    snprintf(flag,     sizeof(flag),     "%s/melali_installed.flag", g->usrdir);

    /* 1. Safe backup of original EBOOT.BIN */
    if (file_exists(eboot) && !file_exists(bak)) {
        if (copy_file(eboot, bak) != 0) {
            snprintf(out_msg, msg_len, "Gagal backup EBOOT.BIN asli!");
            return -2;
        }
    }

    /* 2. Save Melali Project Config */
    if (mod_config_save(cfg) != 0) {
        snprintf(out_msg, msg_len, "Gagal menulis konfigurasi ke /dev_hdd0/tmp/");
        return -3;
    }

    /* 3. Install SPRX payload if present (bundled or USB) */
    int installed_sprx = 0;
    if (find_sprx_source(src_sprx, sizeof(src_sprx))) {
        if (copy_file(src_sprx, TMP_SPRX_PATH) == 0) {
            installed_sprx = 1;
        }
    }

    /* 4. Install HEN-signed SPRX-loader EBOOT if present (bundled or USB) */
    int installed_eboot = 0;
    if (find_eboot_source(g->title_id, src_eboot, sizeof(src_eboot))) {
        if (copy_file(src_eboot, eboot) == 0) {
            installed_eboot = 1;
        }
    }

    /* 5. Install modded update.rpf if present (bundled or USB) with safe backup */
    int installed_urpf = 0;
    if (find_update_rpf_source(src_urpf, sizeof(src_urpf))) {
        if (file_exists(urpf) && !file_exists(urpf_bak)) {
            copy_file(urpf, urpf_bak);
        }
        if (copy_file(src_urpf, urpf) == 0) {
            installed_urpf = 1;
        }
    }

    /* 6. Write installation marker */
    FILE *ff = fopen(flag, "w");
    if (ff) {
        fprintf(ff, "MELALI_PROJECT_V1\nMODE=PS3_HEN_XMB\nTITLE=%s\nTRIGGER=SQUARE+R1\n", g->title_id);
        fclose(ff);
    }

    mod_scan_games(st);

    if (installed_sprx && installed_eboot) {
        snprintf(out_msg, msg_len, "Mod Melali Project (HEN) terpasang penuh! Buka GTA V & tekan [] + R1.");
    } else if (installed_urpf) {
        snprintf(out_msg, msg_len, "update.rpf & Config terpasang (HEN)! Buka GTA V dari XMB.");
    } else if (installed_sprx) {
        snprintf(out_msg, msg_len, "SPRX & Config terpasang! Pastikan EBOOT HEN SPRX loader aktif.");
    } else {
        snprintf(out_msg, msg_len, "Config & Backup HEN siap! Taruh melaliproject.sprx / EBOOT_HEN di USB0.");
    }
    return 0;
}

int mod_uninstall_selected(ModScannerState *st, char *out_msg, int msg_len) {
    if (st->selected_game < 0 || st->selected_game >= MAX_GTAV_GAMES || !st->games[st->selected_game].found) {
        snprintf(out_msg, msg_len, "Gagal: GTA V tidak ditemukan di HDD PS3.");
        return -1;
    }

    GtaGameInfo *g = &st->games[st->selected_game];
    char eboot[192], bak[192], urpf[192], urpf_bak[192], flag[192];

    snprintf(eboot,    sizeof(eboot),    "%s/EBOOT.BIN", g->usrdir);
    snprintf(bak,      sizeof(bak),      "%s/EBOOT.BIN.melali_bak", g->usrdir);
    snprintf(urpf,     sizeof(urpf),     "%s/update.rpf", g->usrdir);
    snprintf(urpf_bak, sizeof(urpf_bak), "%s/update.rpf.melali_bak", g->usrdir);
    snprintf(flag,     sizeof(flag),     "%s/melali_installed.flag", g->usrdir);

    /* Restore original EBOOT.BIN if backup exists */
    if (file_exists(bak)) {
        if (copy_file(bak, eboot) == 0) {
            unlink(bak);
        } else {
            snprintf(out_msg, msg_len, "Gagal mengembalikan EBOOT.BIN asli!");
            return -2;
        }
    }

    /* Restore original update.rpf if backup exists */
    if (file_exists(urpf_bak)) {
        if (copy_file(urpf_bak, urpf) == 0) {
            unlink(urpf_bak);
        } else {
            snprintf(out_msg, msg_len, "Gagal mengembalikan update.rpf asli!");
            return -3;
        }
    }

    unlink(TMP_SPRX_PATH);
    unlink(TMP_CFG_PATH);
    unlink(flag);

    mod_scan_games(st);
    snprintf(out_msg, msg_len, "Mod berhasil dicabut! GTA V %s kembali original.", g->title_id);
    return 0;
}
