#ifndef NATIVES_127_H
#define NATIVES_127_H

#include <stdint.h>
#include <cell/pad.h>
#include <sys/ppu_thread.h>
#include <sys/timer.h>

/*
 * Melali Project - GTA V PS3 1.27 Native & Memory Interface
 * Target: BLES01807 / BLUS31156 / NPEB01283 / NPUB31154 (Title Update 1.27)
 */

typedef uint32_t Hash;
typedef int      Entity;
typedef int      Ped;
typedef int      Vehicle;
typedef int      Player;
typedef int      Blip;

typedef struct {
    float x;
    float y;
    float z;
} Vec3;

/* GTA V 1.27 PS3 Native Invoker TOC / Stub Structure */
struct NativeArg_s {
    uint64_t *returnValue;
    uint32_t  argCount;
    uint64_t *argValues;
    uint32_t  vectorCount;
    float    *vectorSpace[4];
};

/* Standard GTA V 1.27 PS3 TOC & Native Registration Table */
#define GTAV_127_TOC              0x01C85330
#define GTAV_127_NATIVE_TABLE     0x01E70374
#define GTAV_127_VSYNC_PATCH_ADDR 0x00414A9C /* Frame sync / VSync wait branch */
#define GTAV_127_LOD_SCALE_ADDR   0x01D54B20 /* Global LOD distance multiplier */

/* Common GTA V 1.27 Native Hashes */
#define NATIVE_PLAYER_ID                    0x8AEA886C
#define NATIVE_PLAYER_PED_ID                0xFA92E226
#define NATIVE_SET_PLAYER_INVINCIBLE        0xDFB9A2A2
#define NATIVE_CLEAR_PLAYER_WANTED_LEVEL    0x54EA5BCC
#define NATIVE_SET_PLAYER_WANTED_LEVEL      0xB7A0914B
#define NATIVE_SET_PLAYER_WANTED_LEVEL_NOW  0xAF3AFD83
#define NATIVE_SET_SUPER_JUMP_THIS_FRAME    0x86745EF3
#define NATIVE_SET_RUN_SPRINT_MULT          0x825423C2
#define NATIVE_SET_SWIM_MULT                0xB986FF47
#define NATIVE_SET_ENTITY_VISIBLE           0xD043E8E1
#define NATIVE_SET_PED_CAN_RAGDOLL          0xCF1384C4
#define NATIVE_SET_ENTITY_HEALTH            0xFBCD1831
#define NATIVE_SET_PED_ARMOUR               0x4E3A0CC4
#define NATIVE_GET_ENTITY_COORDS            0x1647F1CB
#define NATIVE_SET_ENTITY_COORDS            0xDF70B41B
#define NATIVE_GET_VEHICLE_PED_IS_IN        0xAFE92319
#define NATIVE_IS_PED_IN_ANY_VEHICLE        0x3B0171EE
#define NATIVE_SET_VEHICLE_FIXED            0x17469AA1
#define NATIVE_SET_VEHICLE_DIRT_LEVEL       0x2B39128B
#define NATIVE_SET_ENTITY_INVINCIBLE        0xC1213A21
#define NATIVE_SET_VEHICLE_FORWARD_SPEED    0x69880D14
#define NATIVE_GET_ENTITY_SPEED             0x9E1E4798
#define NATIVE_GIVE_DELAYED_WEAPON_TO_PED   0x5868D20D
#define NATIVE_SET_PED_INFINITE_AMMO_CLIP   0x5A5E3B67
#define NATIVE_SET_EXPLOSIVE_AMMO_THIS_FRAME 0x2EAFA1D1
#define NATIVE_SET_FIRE_AMMO_THIS_FRAME     0x7C18FC8A
#define NATIVE_SET_WEATHER_TYPE_NOW_PERSIST 0xC869FE97
#define NATIVE_NETWORK_OVERRIDE_CLOCK_TIME  0xC077BCD6
#define NATIVE_SET_GRAVITY_LEVEL            0x2D833F4A
#define NATIVE_SET_TIME_SCALE               0xA7F84694
#define NATIVE_SET_TIMECYCLE_MODIFIER       0x51C5B718
#define NATIVE_CLEAR_TIMECYCLE_MODIFIER     0x8D8DF8EE
#define NATIVE_DRAW_RECT                    0xDD2BFC77
#define NATIVE_SET_TEXT_FONT                0x80BC530D
#define NATIVE_SET_TEXT_SCALE               0xB6E15B23
#define NATIVE_SET_TEXT_COLOUR              0xE54DD2C8
#define NATIVE_SET_TEXT_CENTRE              0xE26D39A1
#define NATIVE_BEGIN_TEXT_COMMAND_DISPLAY   0x3E35563E
#define NATIVE_ADD_TEXT_COMPONENT_STRING    0x27A244D8
#define NATIVE_END_TEXT_COMMAND_DISPLAY     0x6F8350CE
#define NATIVE_GET_FRAME_TIME               0x96374262

/* Helper to safely write PS3 process memory (LV2 poke / sys_dbg_write_process_memory) */
static inline void write_u32_mem(uint32_t addr, uint32_t val) {
    *(volatile uint32_t *)addr = val;
}

static inline void write_f32_mem(uint32_t addr, float val) {
    *(volatile float *)addr = val;
}

#endif
