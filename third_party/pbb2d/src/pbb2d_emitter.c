#include "pbb2d_emitter.h"
#include "pbb2d_mem.h"

static void pbb2d_emitter_apply_speed(PBB2D_Projectile *p, pbb2d_fp dir_x, pbb2d_fp dir_y, pbb2d_fp speed_override)
{
    if (p == 0) {
        return;
    }
    if (speed_override != 0) {
        p->speed = speed_override;
        pbb2d_vec_set_len_approx(dir_x, dir_y, speed_override, &p->vx, &p->vy);
    }
}

static int pbb2d_emitter_clamp_count(int count)
{
    if (count <= 0) {
        return 0;
    }
    if (count > PBB2D_MAX_CHILD_SPAWN) {
        count = PBB2D_MAX_CHILD_SPAWN;
    }
    return count;
}

void pbb2d_emitter_clear(PBB2D_Emitter *emitter)
{
    if (emitter == 0) {
        return;
    }
    pbb2d_memzero(emitter, sizeof(PBB2D_Emitter));
    emitter->used = 1;
    emitter->pattern = PBB2D_EMITTER_RADIAL;
    emitter->count = 1;
    emitter->phase_step = 0;
    emitter->spiral_step = 0;
    emitter->interval = 1;
    emitter->lifetime = -1;
    emitter->max_salvos = -1;
    emitter->dir_x = PBB2D_FP_ONE;
}

int pbb2d_emitter_fire_radial(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int start_phase, int phase_step, pbb2d_fp speed_override)
{
    int i;
    int made;
    int phase;
    pbb2d_fp dx;
    pbb2d_fp dy;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = pbb2d_emitter_clamp_count(count);
    if (count <= 0) {
        return 0;
    }
    if (phase_step == 0) {
        phase_step = 256 / count;
    }
    made = 0;
    phase = start_phase;
    for (i = 0; i < count; ++i) {
        pbb2d_vec_from_angle_u8(phase, PBB2D_FP_ONE, &dx, &dy);
        p = pbb2d_spawn_type(ctx, type_id, owner_id, socket_id, x, y, dx, dy);
        if (p != 0) {
            pbb2d_emitter_apply_speed(p, dx, dy, speed_override);
            made++;
        }
        phase = (phase + phase_step) & 255;
    }
    return made;
}

int pbb2d_emitter_fire_spread(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int center_phase, int phase_step, pbb2d_fp speed_override)
{
    int start;
    int half;

    count = pbb2d_emitter_clamp_count(count);
    if (count <= 0) {
        return 0;
    }
    half = count - 1;
    start = center_phase - ((half * phase_step) / 2);
    return pbb2d_emitter_fire_radial(ctx, type_id, owner_id, socket_id, x, y, count, start, phase_step, speed_override);
}

int pbb2d_emitter_fire_aimed_spread(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp target_x, pbb2d_fp target_y, int count, int phase_step, pbb2d_fp speed_override)
{
    int phase;

    phase = pbb2d_vec_phase_approx(target_x - x, target_y - y);
    return pbb2d_emitter_fire_spread(ctx, type_id, owner_id, socket_id, x, y, count, phase, phase_step, speed_override);
}

int pbb2d_emitter_fire_spiral(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int phase, int phase_step, int spiral_step, pbb2d_fp speed_override)
{
    int i;
    int made;
    int angle;
    int turn;
    pbb2d_fp dx;
    pbb2d_fp dy;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = pbb2d_emitter_clamp_count(count);
    if (count <= 0) {
        return 0;
    }
    if (phase_step == 0 && spiral_step == 0) {
        phase_step = 256 / count;
    }
    made = 0;
    angle = phase;
    turn = 0;
    for (i = 0; i < count; ++i) {
        pbb2d_vec_from_angle_u8(angle, PBB2D_FP_ONE, &dx, &dy);
        p = pbb2d_spawn_type(ctx, type_id, owner_id, socket_id, x, y, dx, dy);
        if (p != 0) {
            p->phase = angle & 255;
            pbb2d_emitter_apply_speed(p, dx, dy, speed_override);
            made++;
        }
        turn = (turn + spiral_step) & 255;
        angle = (angle + phase_step + turn) & 255;
    }
    return made;
}


int pbb2d_emitter_fire_ring_burst(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int phase, pbb2d_fp speed_override)
{
    return pbb2d_emitter_fire_radial(ctx, type_id, owner_id, socket_id, x, y, count, phase, 0, speed_override);
}

int pbb2d_emitter_fire_line(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, int count, pbb2d_fp spacing, pbb2d_fp speed_override)
{
    int i;
    int made;
    pbb2d_fp nx;
    pbb2d_fp ny;
    pbb2d_fp px;
    pbb2d_fp py;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = pbb2d_emitter_clamp_count(count);
    if (count <= 0) {
        return 0;
    }
    pbb2d_vec_set_len_approx(dir_x, dir_y, spacing, &nx, &ny);
    made = 0;
    px = x;
    py = y;
    for (i = 0; i < count; ++i) {
        p = pbb2d_spawn_type(ctx, type_id, owner_id, socket_id, px, py, dir_x, dir_y);
        if (p != 0) {
            pbb2d_emitter_apply_speed(p, dir_x, dir_y, speed_override);
            made++;
        }
        px += nx;
        py += ny;
    }
    return made;
}

int pbb2d_emitter_fire_wave(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, int count, pbb2d_fp spacing, pbb2d_fp wave_amp, int phase, int wave_step, pbb2d_fp speed_override)
{
    int i;
    int made;
    pbb2d_fp step_x;
    pbb2d_fp step_y;
    pbb2d_fp perp_x;
    pbb2d_fp perp_y;
    pbb2d_fp wave;
    pbb2d_fp off;
    pbb2d_fp px;
    pbb2d_fp py;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = pbb2d_emitter_clamp_count(count);
    if (count <= 0) {
        return 0;
    }
    pbb2d_vec_set_len_approx(dir_x, dir_y, spacing, &step_x, &step_y);
    pbb2d_vec_set_len_approx(-dir_y, dir_x, PBB2D_FP_ONE, &perp_x, &perp_y);
    made = 0;
    px = x;
    py = y;
    for (i = 0; i < count; ++i) {
        wave = pbb2d_sin_u8(phase + (i * wave_step));
        off = pbb2d_fp_mul(wave, wave_amp);
        p = pbb2d_spawn_type(ctx, type_id, owner_id, socket_id, px + pbb2d_fp_mul(perp_x, off), py + pbb2d_fp_mul(perp_y, off), dir_x, dir_y);
        if (p != 0) {
            pbb2d_emitter_apply_speed(p, dir_x, dir_y, speed_override);
            made++;
        }
        px += step_x;
        py += step_y;
    }
    return made;
}

int pbb2d_emitter_update(PBB2D_Emitter *emitter, PBB2D_Context *ctx)
{
    int made;
    int pattern;
    int phase;

    if (emitter == 0 || ctx == 0) {
        return 0;
    }
    if (!emitter->used) {
        return 0;
    }
    if (emitter->lifetime >= 0 && emitter->age >= emitter->lifetime) {
        emitter->used = 0;
        return 0;
    }
    if (emitter->max_salvos >= 0 && emitter->salvos_done >= emitter->max_salvos) {
        emitter->used = 0;
        return 0;
    }
    if (emitter->timer > 0) {
        emitter->timer--;
        return 0;
    }
    made = 0;
    pattern = emitter->pattern;
    phase = emitter->phase;
    if (pattern == PBB2D_EMITTER_RADIAL || pattern == PBB2D_EMITTER_RING_BURST) {
        made = pbb2d_emitter_fire_radial(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->count, phase, emitter->phase_step, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_SPREAD) {
        made = pbb2d_emitter_fire_spread(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->count, phase, emitter->phase_step, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_AIMED_SPREAD) {
        made = pbb2d_emitter_fire_aimed_spread(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->target_x, emitter->target_y, emitter->count, emitter->phase_step, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_SPIRAL) {
        made = pbb2d_emitter_fire_spiral(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->count, phase, emitter->phase_step, emitter->spiral_step != 0 ? emitter->spiral_step : emitter->phase_advance, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_WAVE) {
        made = pbb2d_emitter_fire_wave(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->dir_x, emitter->dir_y, emitter->count, emitter->spacing, emitter->wave_amp, phase, emitter->wave_step, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_LINE) {
        made = pbb2d_emitter_fire_line(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->dir_x, emitter->dir_y, emitter->count, emitter->spacing, emitter->speed_override);
    } else if (pattern == PBB2D_EMITTER_ALTERNATE) {
        if ((emitter->salvos_done & 1) == 0) {
            made = pbb2d_emitter_fire_spread(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->count, phase, emitter->phase_step, emitter->speed_override);
        } else {
            made = pbb2d_emitter_fire_spread(ctx, emitter->type_id, emitter->owner_id, emitter->socket_id, emitter->x, emitter->y, emitter->count, phase + (emitter->phase_step >> 1), emitter->phase_step, emitter->speed_override);
        }
    }
    emitter->phase = (emitter->phase + emitter->phase_advance) & 255;
    emitter->age++;
    emitter->salvos_done++;
    if (emitter->interval > 0) {
        emitter->timer = emitter->interval;
    }
    return made;
}
