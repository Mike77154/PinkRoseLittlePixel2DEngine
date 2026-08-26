#include "pbb2d_weapon.h"
#include "pbb2d_mem.h"

void pbb2d_weapon_clear(PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return;
    }
    pbb2d_memzero(weapon, sizeof(PBB2D_Weapon));
    weapon->used = 1;
    weapon->fire_mode = PBB2D_WEAPON_FIRE_SINGLE;
    weapon->shot_count = 1;
    weapon->burst_count = 3;
    weapon->radial_phase_step = 0;
    weapon->seed = PBB2D_RNG_DEFAULT_SEED;
    weapon->ammo = -1;
    weapon->ammo_max = -1;
    weapon->ammo_per_shot = 1;
    weapon->clip_size = 0;
    weapon->clip = -1;
    weapon->heat_max = 0;
    weapon->heat_per_shot = 0;
    weapon->heat_cool_rate = 1;
    weapon->max_active = -1;
    weapon->active_cache = 0;
    weapon->active_cache_serial = -1;
}

void pbb2d_weapon_system_init(PBB2D_WeaponSystem *ws)
{
    if (ws == 0) {
        return;
    }
    pbb2d_memzero(ws, sizeof(PBB2D_WeaponSystem));
}

PBB2D_Weapon *pbb2d_weapon_get(PBB2D_WeaponSystem *ws, int slot)
{
    if (ws == 0) {
        return 0;
    }
    if (slot < 0 || slot >= PBB2D_MAX_WEAPONS) {
        return 0;
    }
    return &ws->items[slot];
}

static void pbb2d_weapon_finish_reload(PBB2D_Weapon *w)
{
    int need;
    int take;

    if (w == 0 || w->clip_size <= 0) {
        return;
    }
    need = w->clip_size;
    if (w->ammo < 0) {
        w->clip = need;
        return;
    }
    if (w->ammo <= 0) {
        w->clip = 0;
        return;
    }
    take = w->ammo;
    if (take > need) {
        take = need;
    }
    w->clip = take;
    w->ammo -= take;
}

void pbb2d_weapon_tick(PBB2D_WeaponSystem *ws)
{
    int i;
    PBB2D_Weapon *w;

    if (ws == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_WEAPONS; ++i) {
        w = &ws->items[i];
        if (!w->used) {
            continue;
        }
        if (w->cooldown_timer > 0) {
            w->cooldown_timer--;
        }
        if (w->reload_timer > 0) {
            w->reload_timer--;
            if (w->reload_timer <= 0) {
                pbb2d_weapon_finish_reload(w);
            }
        }
        if (w->heat > 0 && w->heat_cool_rate > 0) {
            w->heat -= w->heat_cool_rate;
            if (w->heat < 0) {
                w->heat = 0;
            }
        }
        if (w->overheat && w->heat <= 0) {
            w->overheat = 0;
        }
    }
}

void pbb2d_weapon_invalidate_cache(PBB2D_WeaponSystem *ws)
{
    int i;

    if (ws == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_WEAPONS; ++i) {
        ws->items[i].active_cache = 0;
        ws->items[i].active_cache_serial = -1;
    }
}

void pbb2d_weapon_start_charge(PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return;
    }
    if (!(weapon->flags & PBB2D_WEAPON_CHARGE) && weapon->fire_mode != PBB2D_WEAPON_FIRE_CHARGE) {
        return;
    }
    weapon->charging = 1;
}

void pbb2d_weapon_hold_charge(PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return;
    }
    if (!weapon->charging) {
        return;
    }
    if (weapon->charge < weapon->charge_max) {
        weapon->charge++;
    }
}

void pbb2d_weapon_cancel_charge(PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return;
    }
    weapon->charging = 0;
    weapon->charge = 0;
}

void pbb2d_weapon_reload(PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return;
    }
    if (weapon->clip_size <= 0) {
        return;
    }
    if (weapon->reload_time <= 0) {
        pbb2d_weapon_finish_reload(weapon);
        weapon->reload_timer = 0;
    } else {
        weapon->reload_timer = weapon->reload_time;
    }
}

int pbb2d_weapon_pick_projectile(const PBB2D_Weapon *weapon)
{
    int i;
    int best_type;
    int best_threshold;

    if (weapon == 0) {
        return 0;
    }
    best_type = 0;
    best_threshold = -1;
    for (i = 0; i < weapon->level_count && i < PBB2D_MAX_WEAPON_LEVELS; ++i) {
        if (weapon->levels[i].projectile_type > 0) {
            if (weapon->charge >= weapon->levels[i].threshold && weapon->levels[i].threshold >= best_threshold) {
                best_threshold = weapon->levels[i].threshold;
                best_type = weapon->levels[i].projectile_type;
            }
        }
    }
    return best_type;
}

static int pbb2d_weapon_uses_type(const PBB2D_Weapon *weapon, int type_id)
{
    int i;

    if (weapon == 0 || type_id <= 0) {
        return 0;
    }
    for (i = 0; i < weapon->level_count && i < PBB2D_MAX_WEAPON_LEVELS; ++i) {
        if (weapon->levels[i].projectile_type == type_id) {
            return 1;
        }
    }
    return 0;
}

static int pbb2d_weapon_count_active_types(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot)
{
    int i;
    int index;
    int total;
    int serial;
    const PBB2D_Projectile *p;
    PBB2D_Weapon *weapon;

    if (ws == 0 || ctx == 0) {
        return 0;
    }
    if (slot < 0 || slot >= PBB2D_MAX_WEAPONS) {
        return 0;
    }
    weapon = &ws->items[slot];
    serial = pbb2d_get_mutation_serial(ctx);
    if (weapon->active_cache_serial == serial) {
        return weapon->active_cache;
    }
    total = 0;
#if PBB2D_USE_ACTIVE_LIST
    for (i = 0; i < ctx->active_count; ++i) {
        index = ctx->active_indices[i];
        if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
            p = &ctx->items[index];
            if (p->active && p->weapon_slot == slot && p->owner_id == weapon->owner_id) {
                if (pbb2d_weapon_uses_type(weapon, p->type_id)) {
                    total++;
                }
            }
        }
    }
#else
    index = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        p = &ctx->items[i];
        if (p->active && p->weapon_slot == slot && p->owner_id == weapon->owner_id) {
            if (pbb2d_weapon_uses_type(weapon, p->type_id)) {
                total++;
            }
        }
    }
    (void)index;
#endif
    weapon->active_cache = total;
    weapon->active_cache_serial = serial;
    return total;
}

int pbb2d_weapon_active_count(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot)
{
    return pbb2d_weapon_count_active_types(ws, ctx, slot);
}

static int pbb2d_weapon_planned_count(const PBB2D_Weapon *w)
{
    int count;

    if (w == 0) {
        return 0;
    }
    count = 1;
    if (w->fire_mode == PBB2D_WEAPON_FIRE_SHOTGUN || w->fire_mode == PBB2D_WEAPON_FIRE_PATTERN || w->fire_mode == PBB2D_WEAPON_FIRE_RADIAL) {
        count = w->shot_count;
    } else if (w->fire_mode == PBB2D_WEAPON_FIRE_BURST) {
        count = w->burst_count;
    }
    if (count <= 0) {
        count = 1;
    }
    if (count > PBB2D_MAX_CHILD_SPAWN) {
        count = PBB2D_MAX_CHILD_SPAWN;
    }
    return count;
}

static int pbb2d_weapon_check_fire(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot, int planned_count)
{
    const PBB2D_Weapon *weapon;
    int type_id;
    int active_count;
    int heat_cost;

    if (ws == 0 || ctx == 0) {
        return PBB2D_WEAPON_FAIL_BAD_SLOT;
    }
    if (slot < 0 || slot >= PBB2D_MAX_WEAPONS) {
        return PBB2D_WEAPON_FAIL_BAD_SLOT;
    }
    weapon = &ws->items[slot];
    if (!weapon->used) {
        return PBB2D_WEAPON_FAIL_UNUSED;
    }
    if (weapon->cooldown_timer > 0) {
        return PBB2D_WEAPON_FAIL_COOLDOWN;
    }
    if (weapon->reload_timer > 0) {
        return PBB2D_WEAPON_FAIL_RELOADING;
    }
    if (weapon->clip_size > 0) {
        if (weapon->clip == 0) {
            return PBB2D_WEAPON_FAIL_CLIP_EMPTY;
        }
    } else if (weapon->ammo >= 0 && weapon->ammo_per_shot > 0 && weapon->ammo < weapon->ammo_per_shot) {
        return PBB2D_WEAPON_FAIL_AMMO;
    }
    if (weapon->heat_max > 0 || (weapon->flags & PBB2D_WEAPON_USE_HEAT)) {
        if (weapon->overheat) {
            return PBB2D_WEAPON_FAIL_OVERHEAT;
        }
        heat_cost = weapon->heat_per_shot;
        if (heat_cost < 0) {
            heat_cost = 0;
        }
        heat_cost *= planned_count;
        if (weapon->heat_max > 0 && weapon->heat + heat_cost > weapon->heat_max) {
            return PBB2D_WEAPON_FAIL_OVERHEAT;
        }
    }
    type_id = pbb2d_weapon_pick_projectile(weapon);
    if (type_id <= 0) {
        return PBB2D_WEAPON_FAIL_NO_PROJECTILE;
    }
    if (weapon->max_active >= 0) {
        active_count = pbb2d_weapon_count_active_types(ws, ctx, slot);
        if (active_count >= weapon->max_active) {
            return PBB2D_WEAPON_FAIL_MAX_ACTIVE;
        }
        if ((weapon->flags & PBB2D_WEAPON_REQUIRE_FULL_VOLLEY) && active_count + planned_count > weapon->max_active) {
            return PBB2D_WEAPON_FAIL_MAX_ACTIVE;
        }
    }
    if ((weapon->flags & PBB2D_WEAPON_REQUIRE_FULL_VOLLEY) && ctx->active_count + planned_count > PBB2D_MAX_PROJECTILES) {
        return PBB2D_WEAPON_FAIL_SPAWN;
    }
    return PBB2D_WEAPON_FAIL_NONE;
}

static void pbb2d_weapon_notify_fail(PBB2D_Weapon *w, int slot, int reason)
{
    if (w == 0) {
        return;
    }
    w->last_fail_reason = reason;
    if (reason == PBB2D_WEAPON_FAIL_CLIP_EMPTY && (w->flags & PBB2D_WEAPON_AUTO_RELOAD)) {
        pbb2d_weapon_reload(w);
    }
    if (w->on_failed_fire != 0) {
        w->on_failed_fire(w->callback_user, w, slot, reason);
    }
}

int pbb2d_weapon_can_fire(PBB2D_WeaponSystem *ws, const PBB2D_Context *ctx, int slot)
{
    const PBB2D_Weapon *weapon;
    int planned;

    if (ws == 0 || slot < 0 || slot >= PBB2D_MAX_WEAPONS) {
        return 0;
    }
    weapon = &ws->items[slot];
    planned = pbb2d_weapon_planned_count(weapon);
    return pbb2d_weapon_check_fire(ws, ctx, slot, planned) == PBB2D_WEAPON_FAIL_NONE;
}

int pbb2d_weapon_get_last_fail(const PBB2D_Weapon *weapon)
{
    if (weapon == 0) {
        return PBB2D_WEAPON_FAIL_BAD_SLOT;
    }
    return weapon->last_fail_reason;
}

const char *pbb2d_weapon_fail_name(int reason)
{
    switch (reason) {
    case PBB2D_WEAPON_FAIL_NONE:
        return "none";
    case PBB2D_WEAPON_FAIL_BAD_SLOT:
        return "bad_slot";
    case PBB2D_WEAPON_FAIL_UNUSED:
        return "unused";
    case PBB2D_WEAPON_FAIL_COOLDOWN:
        return "cooldown";
    case PBB2D_WEAPON_FAIL_AMMO:
        return "ammo";
    case PBB2D_WEAPON_FAIL_CLIP_EMPTY:
        return "clip_empty";
    case PBB2D_WEAPON_FAIL_RELOADING:
        return "reloading";
    case PBB2D_WEAPON_FAIL_OVERHEAT:
        return "overheat";
    case PBB2D_WEAPON_FAIL_NO_PROJECTILE:
        return "no_projectile";
    case PBB2D_WEAPON_FAIL_MAX_ACTIVE:
        return "max_active";
    case PBB2D_WEAPON_FAIL_BAD_DEF:
        return "bad_def";
    case PBB2D_WEAPON_FAIL_SPAWN:
        return "spawn";
    default:
        return "unknown";
    }
}

static pbb2d_fp pbb2d_weapon_random_offset(PBB2D_Weapon *w)
{
    int r;

    if (w == 0 || w->random_spread == 0) {
        return 0;
    }
    r = pbb2d_rng_range(&w->seed, -128, 128);
    return (pbb2d_fp)((w->random_spread * r) / 128);
}

static void pbb2d_weapon_spread_dir(PBB2D_Weapon *w, pbb2d_fp dir_x, pbb2d_fp dir_y, int index, int count, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp offset;
    pbb2d_fp perp_x;
    pbb2d_fp perp_y;
    int centered;

    offset = 0;
    if (count > 1 && w != 0) {
        centered = (index * 2) - (count - 1);
        offset = (pbb2d_fp)((w->spread_step * centered) / 2);
    }
    offset += pbb2d_weapon_random_offset(w);
    perp_x = -dir_y;
    perp_y = dir_x;
    *out_x = dir_x + pbb2d_fp_mul(perp_x, offset);
    *out_y = dir_y + pbb2d_fp_mul(perp_y, offset);
}

static PBB2D_Projectile *pbb2d_weapon_spawn_one(PBB2D_Weapon *weapon, PBB2D_Context *ctx, int slot, int type_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y)
{
    PBB2D_Projectile *p;
    PBB2D_SpawnDesc desc;
    const PBB2D_ProjectileDef *def;

    def = pbb2d_get_def(ctx, type_id);
    if (def == 0) {
        return 0;
    }
    pbb2d_spawn_clear(&desc);
    desc.def = *def;
    desc.type_id = type_id;
    desc.owner_id = weapon->owner_id;
    desc.socket_id = weapon->socket_id;
    desc.weapon_slot = slot;
    desc.weapon_id = weapon->id;
    desc.has_pos = 1;
    desc.x = x;
    desc.y = y;
    desc.has_dir = 1;
    desc.dir_x = dir_x;
    desc.dir_y = dir_y;
    p = pbb2d_spawn(ctx, &desc);
    return p;
}

static void pbb2d_weapon_consume(PBB2D_Weapon *w, int made)
{
    int heat_cost;

    if (w == 0 || made <= 0) {
        return;
    }
    w->cooldown_timer = w->cooldown;
    if (w->clip_size > 0) {
        if (w->clip < 0) {
            w->clip = w->clip_size;
        }
        if (w->ammo_per_shot > 0) {
            w->clip -= w->ammo_per_shot;
            if (w->clip < 0) {
                w->clip = 0;
            }
        }
    } else if (w->ammo >= 0 && w->ammo_per_shot > 0) {
        w->ammo -= w->ammo_per_shot;
        if (w->ammo < 0) {
            w->ammo = 0;
        }
    }
    if (w->heat_max > 0 || (w->flags & PBB2D_WEAPON_USE_HEAT)) {
        heat_cost = w->heat_per_shot;
        if (heat_cost < 0) {
            heat_cost = 0;
        }
        w->heat += heat_cost * made;
        if (w->heat_max > 0 && w->heat >= w->heat_max) {
            w->overheat = 1;
            if (w->heat > w->heat_max) {
                w->heat = w->heat_max;
            }
        }
    }
    w->charging = 0;
    w->charge = 0;
    w->last_fail_reason = PBB2D_WEAPON_FAIL_NONE;
}

static void pbb2d_weapon_rollback_spawn(PBB2D_Context *ctx, const int *spawned_ids, int count)
{
    int i;

    if (ctx == 0 || spawned_ids == 0) {
        return;
    }
    for (i = 0; i < count; ++i) {
        if (spawned_ids[i] != PBB2D_NO_ID) {
            pbb2d_release_by_id(ctx, spawned_ids[i], PBB2D_RELEASE_KILL);
        }
    }
}

int pbb2d_weapon_fire_many(PBB2D_WeaponSystem *ws, PBB2D_Context *ctx, int slot, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, PBB2D_Projectile **first_out)
{
    PBB2D_Weapon *weapon;
    PBB2D_Projectile *p;
    PBB2D_Projectile *first;
    pbb2d_fp sx;
    pbb2d_fp sy;
    int type_id;
    int planned;
    int reason;
    int made;
    int i;
    int phase;
    int phase_step;
    int require_full;
    int active_before;
    int spawned_ids[PBB2D_MAX_CHILD_SPAWN];

    if (first_out != 0) {
        *first_out = 0;
    }
    if (ws == 0 || ctx == 0 || slot < 0 || slot >= PBB2D_MAX_WEAPONS) {
        return 0;
    }
    weapon = &ws->items[slot];
    planned = pbb2d_weapon_planned_count(weapon);
    reason = pbb2d_weapon_check_fire(ws, ctx, slot, planned);
    if (reason != PBB2D_WEAPON_FAIL_NONE) {
        pbb2d_weapon_notify_fail(weapon, slot, reason);
        return 0;
    }
    type_id = pbb2d_weapon_pick_projectile(weapon);
    if (pbb2d_get_def(ctx, type_id) == 0) {
        pbb2d_weapon_notify_fail(weapon, slot, PBB2D_WEAPON_FAIL_BAD_DEF);
        return 0;
    }
    made = 0;
    first = 0;
    phase = weapon->radial_phase;
    phase_step = weapon->radial_phase_step;
    require_full = (weapon->flags & PBB2D_WEAPON_REQUIRE_FULL_VOLLEY) != 0;
    active_before = pbb2d_weapon_count_active_types(ws, ctx, slot);
    for (i = 0; i < PBB2D_MAX_CHILD_SPAWN; ++i) {
        spawned_ids[i] = PBB2D_NO_ID;
    }
    if (phase_step == 0 && planned > 0) {
        phase_step = 256 / planned;
    }
    for (i = 0; i < planned; ++i) {
        if (weapon->max_active >= 0) {
            if (active_before + made >= weapon->max_active) {
                if (require_full) {
                    pbb2d_weapon_rollback_spawn(ctx, spawned_ids, made);
                    pbb2d_weapon_notify_fail(weapon, slot, PBB2D_WEAPON_FAIL_MAX_ACTIVE);
                    return 0;
                }
                break;
            }
        }
        if (weapon->fire_mode == PBB2D_WEAPON_FIRE_RADIAL) {
            pbb2d_vec_from_angle_u8(phase, PBB2D_FP_ONE, &sx, &sy);
            phase = (phase + phase_step) & 255;
        } else {
            pbb2d_weapon_spread_dir(weapon, dir_x, dir_y, i, planned, &sx, &sy);
        }
        p = pbb2d_weapon_spawn_one(weapon, ctx, slot, type_id, x, y, sx, sy);
        if (p != 0) {
            if (first == 0) {
                first = p;
            }
            spawned_ids[made] = p->id;
            made++;
        } else if (require_full) {
            pbb2d_weapon_rollback_spawn(ctx, spawned_ids, made);
            pbb2d_weapon_notify_fail(weapon, slot, PBB2D_WEAPON_FAIL_SPAWN);
            return 0;
        }
    }
    if (made <= 0) {
        pbb2d_weapon_notify_fail(weapon, slot, PBB2D_WEAPON_FAIL_SPAWN);
        return 0;
    }
    weapon->radial_phase = (weapon->radial_phase + weapon->radial_phase_advance) & 255;
    pbb2d_weapon_consume(weapon, made);
    weapon->active_cache = active_before + made;
    weapon->active_cache_serial = pbb2d_get_mutation_serial(ctx);
    if (first_out != 0) {
        *first_out = first;
    }
    return made;
}

PBB2D_Projectile *pbb2d_weapon_fire(PBB2D_WeaponSystem *ws, PBB2D_Context *ctx, int slot, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y)
{
    PBB2D_Projectile *first;

    first = 0;
    pbb2d_weapon_fire_many(ws, ctx, slot, x, y, dir_x, dir_y, &first);
    return first;
}
