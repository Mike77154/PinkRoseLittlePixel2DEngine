#include "gv2d/gv2d_memory.h"

void gv2d_memory_config_defaults(gv2d_memory_config *config)
{
    if (config == 0) {
        return;
    }

    config->max_suspicion = gv2d_fx_from_int(100);
    config->seen_gain = gv2d_fx_from_int(35);
    config->suspected_gain = gv2d_fx_from_int(12);
    config->decay = gv2d_fx_from_int(4);
    config->forget_ticks = 90u;
}

void gv2d_memory_clear(gv2d_memory *memory)
{
    if (memory == 0) {
        return;
    }

    memory->has_contact = GV2D_FALSE;
    memory->target_id = GV2D_ID_NONE;
    memory->last_seen = gv2d_vec2_make(0, 0);
    memory->ticks_since_seen = 0u;
    memory->suspicion = 0;
}

void gv2d_memory_update_from_query(
    gv2d_memory *memory,
    const gv2d_memory_config *config,
    const gv2d_hit *hits,
    const gv2d_query *query
)
{
    gv2d_fx gain;

    if (memory == 0 || config == 0 || query == 0) {
        return;
    }

    if (hits != 0 && query->best_hit_index >= 0) {
        const gv2d_hit *hit;

        hit = &hits[query->best_hit_index];
        if (hit->kind == GV2D_HIT_KIND_PERIPHERAL) {
            gain = config->suspected_gain;
        } else {
            gain = config->seen_gain;
        }

        memory->has_contact = GV2D_TRUE;
        memory->target_id = hit->target_id;
        memory->last_seen = hit->target_center;
        memory->ticks_since_seen = 0u;
        memory->suspicion = gv2d_fx_clamp((gv2d_fx)(memory->suspicion + gain), 0, config->max_suspicion);
        return;
    }

    if (memory->suspicion > config->decay) {
        memory->suspicion = (gv2d_fx)(memory->suspicion - config->decay);
    } else {
        memory->suspicion = 0;
    }

    if (memory->ticks_since_seen < 4294967295u) {
        memory->ticks_since_seen += 1u;
    }

    if (config->forget_ticks > 0u && memory->ticks_since_seen > config->forget_ticks) {
        memory->has_contact = GV2D_FALSE;
        memory->target_id = GV2D_ID_NONE;
    }
}
