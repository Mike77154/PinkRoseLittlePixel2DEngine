#ifndef PBB2D_EMITTER_H
#define PBB2D_EMITTER_H

#include "pbb2d_core.h"

enum PBB2D_EmitterPattern {
    PBB2D_EMITTER_RADIAL = 0,
    PBB2D_EMITTER_SPREAD,
    PBB2D_EMITTER_AIMED_SPREAD,
    PBB2D_EMITTER_SPIRAL,
    PBB2D_EMITTER_RING_BURST,
    PBB2D_EMITTER_WAVE,
    PBB2D_EMITTER_LINE,
    PBB2D_EMITTER_ALTERNATE
};

typedef struct PBB2D_Emitter {
    int used;
    int pattern;
    int type_id;
    int owner_id;
    int socket_id;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp target_x;
    pbb2d_fp target_y;
    pbb2d_fp dir_x;
    pbb2d_fp dir_y;
    pbb2d_fp spacing;
    pbb2d_fp wave_amp;
    int count;
    int phase;
    int phase_step;
    int phase_advance;
    int spiral_step;
    int wave_step;
    int interval;
    int timer;
    int lifetime;
    int age;
    int max_salvos;
    int salvos_done;
    pbb2d_fp speed_override;
    int flags;
} PBB2D_Emitter;

void pbb2d_emitter_clear(PBB2D_Emitter *emitter);
int pbb2d_emitter_update(PBB2D_Emitter *emitter, PBB2D_Context *ctx);
int pbb2d_emitter_fire_radial(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int start_phase, int phase_step, pbb2d_fp speed_override);
int pbb2d_emitter_fire_spread(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int center_phase, int phase_step, pbb2d_fp speed_override);
int pbb2d_emitter_fire_aimed_spread(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp target_x, pbb2d_fp target_y, int count, int phase_step, pbb2d_fp speed_override);
int pbb2d_emitter_fire_spiral(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int phase, int phase_step, int spiral_step, pbb2d_fp speed_override);
int pbb2d_emitter_fire_ring_burst(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, int count, int phase, pbb2d_fp speed_override);
int pbb2d_emitter_fire_wave(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, int count, pbb2d_fp spacing, pbb2d_fp wave_amp, int phase, int wave_step, pbb2d_fp speed_override);
int pbb2d_emitter_fire_line(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y, int count, pbb2d_fp spacing, pbb2d_fp speed_override);

#endif
