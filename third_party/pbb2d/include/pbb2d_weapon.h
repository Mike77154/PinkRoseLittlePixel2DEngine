#ifndef PBB2D_WEAPON_H
#define PBB2D_WEAPON_H

#include "pbb2d_core.h"

enum PBB2D_WeaponFlags {
    PBB2D_WEAPON_CHARGE = 1,
    PBB2D_WEAPON_HOLD_TO_FIRE = 2,
    PBB2D_WEAPON_AUTO = 4,
    PBB2D_WEAPON_USE_CLIP = 8,
    PBB2D_WEAPON_USE_HEAT = 16,
    PBB2D_WEAPON_AUTO_RELOAD = 32,
    PBB2D_WEAPON_REQUIRE_FULL_VOLLEY = 64
};

enum PBB2D_WeaponFireMode {
    PBB2D_WEAPON_FIRE_SINGLE = 0,
    PBB2D_WEAPON_FIRE_AUTO,
    PBB2D_WEAPON_FIRE_BURST,
    PBB2D_WEAPON_FIRE_CHARGE,
    PBB2D_WEAPON_FIRE_BEAM_HOLD,
    PBB2D_WEAPON_FIRE_SHOTGUN,
    PBB2D_WEAPON_FIRE_RADIAL,
    PBB2D_WEAPON_FIRE_PATTERN
};

enum PBB2D_WeaponFailReason {
    PBB2D_WEAPON_FAIL_NONE = 0,
    PBB2D_WEAPON_FAIL_BAD_SLOT,
    PBB2D_WEAPON_FAIL_UNUSED,
    PBB2D_WEAPON_FAIL_COOLDOWN,
    PBB2D_WEAPON_FAIL_AMMO,
    PBB2D_WEAPON_FAIL_CLIP_EMPTY,
    PBB2D_WEAPON_FAIL_RELOADING,
    PBB2D_WEAPON_FAIL_OVERHEAT,
    PBB2D_WEAPON_FAIL_NO_PROJECTILE,
    PBB2D_WEAPON_FAIL_MAX_ACTIVE,
    PBB2D_WEAPON_FAIL_BAD_DEF,
    PBB2D_WEAPON_FAIL_SPAWN
};

typedef struct PBB2D_WeaponLevel {
    int threshold;
    int projectile_type;
} PBB2D_WeaponLevel;

typedef struct PBB2D_Weapon {
    int used;
    int id;
    int owner_id;
    int socket_id;

    int fire_mode;
    int shot_count;
    int burst_count;
    pbb2d_fp spread_step;
    pbb2d_fp random_spread;
    int radial_phase;
    int radial_phase_step;
    int radial_phase_advance;
    unsigned int seed;

    int ammo;
    int ammo_max;
    int ammo_per_shot;

    int clip_size;
    int clip;
    int reload_time;
    int reload_timer;

    int heat;
    int heat_max;
    int heat_per_shot;
    int heat_cool_rate;
    int overheat;

    int cooldown;
    int cooldown_timer;
    int max_active;
    int active_cache;
    int active_cache_serial;

    int charge;
    int charge_max;
    int charging;

    int level_count;
    PBB2D_WeaponLevel levels[PBB2D_MAX_WEAPON_LEVELS];

    int flags;
    int last_fail_reason;
    void *callback_user;
    void (*on_failed_fire)(void *user, const struct PBB2D_Weapon *weapon, int slot, int reason);
    int user_i[4];
} PBB2D_Weapon;

typedef struct PBB2D_WeaponSystem {
    PBB2D_Weapon items[PBB2D_MAX_WEAPONS];
} PBB2D_WeaponSystem;

void pbb2d_weapon_clear(PBB2D_Weapon *weapon);
void pbb2d_weapon_system_init(PBB2D_WeaponSystem *ws);
PBB2D_Weapon *pbb2d_weapon_get(PBB2D_WeaponSystem *ws, int slot);
void pbb2d_weapon_tick(PBB2D_WeaponSystem *ws);
void pbb2d_weapon_invalidate_cache(PBB2D_WeaponSystem *ws);
void pbb2d_weapon_start_charge(PBB2D_Weapon *weapon);
void pbb2d_weapon_hold_charge(PBB2D_Weapon *weapon);
void pbb2d_weapon_cancel_charge(PBB2D_Weapon *weapon);
void pbb2d_weapon_reload(PBB2D_Weapon *weapon);
int pbb2d_weapon_pick_projectile(const PBB2D_Weapon *weapon);
int pbb2d_weapon_active_count(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot);
int pbb2d_weapon_can_fire(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot);
int pbb2d_weapon_get_last_fail(const PBB2D_Weapon *weapon);
const char *pbb2d_weapon_fail_name(int reason);
PBB2D_Projectile *pbb2d_weapon_fire(PBB2D_WeaponSystem *ws, PBB2D_Context *ctx, int slot, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y);
int pbb2d_weapon_fire_many(PBB2D_WeaponSystem *ws, PBB2D_Context *ctx, int slot, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, PBB2D_Projectile **first_out);

#endif
