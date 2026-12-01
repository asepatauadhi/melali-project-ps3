#ifndef MOD_MANAGER_H
#define MOD_MANAGER_H

#include <stdint.h>

#define MAX_GTAV_GAMES 6

typedef struct {
    char title_id[16];
    char region[40];
    char usrdir[128];
    int  found;
    int  has_eboot;
    int  has_update_rpf;
    int  has_backup;
    int  mod_installed;
} GtaGameInfo;

typedef struct {
    int fps_counter;
    int fps_unlock;
    int graphics_quality; /* 0..4 */
    int gta6_ui_style;
    int ios_animations;
    int menu_theme;       /* 0..3 */
    int auto_godmode;
    int never_wanted;
    int speedometer;
    int anti_ban_stealth;
} MelaliConfig;

typedef struct {
    GtaGameInfo games[MAX_GTAV_GAMES];
    int         found_count;
    int         selected_game;
    int         sprx_payload_ready;
    int         eboot_payload_ready;
    char        last_status[160];
} ModScannerState;

extern const char *g_graphics_names[5];
extern const char *g_theme_names[4];

void mod_config_defaults(MelaliConfig *cfg);
int  mod_config_load(MelaliConfig *cfg);
int  mod_config_save(const MelaliConfig *cfg);

void mod_scan_games(ModScannerState *st);
int  mod_install_selected(ModScannerState *st, const MelaliConfig *cfg, char *out_msg, int msg_len);
int  mod_uninstall_selected(ModScannerState *st, char *out_msg, int msg_len);

#endif
