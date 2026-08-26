#include "gv2d/gv2d_sensor.h"

static int gv2d_target_passes_basic_filters(const gv2d_sensor *sensor, const gv2d_target *target)
{
    if (target == 0) {
        return GV2D_FALSE;
    }

    if ((sensor->flags & GV2D_SENSOR_SKIP_DISABLED) != 0u) {
        if ((target->flags & GV2D_TARGET_DISABLED) != 0u) {
            return GV2D_FALSE;
        }
    }

    if (sensor->owner_id != GV2D_ID_NONE && target->id == sensor->owner_id) {
        return GV2D_FALSE;
    }

    if (sensor->detect_mask != 0UL) {
        if ((target->mask & sensor->detect_mask) == 0UL) {
            return GV2D_FALSE;
        }
    }

    return GV2D_TRUE;
}

static int gv2d_needs_los(const gv2d_sensor *sensor, unsigned int kind)
{
    if (kind == GV2D_HIT_KIND_NEAR_360) {
        if ((sensor->flags & GV2D_SENSOR_LOS_FOR_NEAR_360) == 0u) {
            return GV2D_FALSE;
        }
    }

    if (kind == GV2D_HIT_KIND_PERIPHERAL) {
        if ((sensor->flags & GV2D_SENSOR_LOS_FOR_PERIPHERAL) == 0u) {
            return GV2D_FALSE;
        }
    }

    return (sensor->flags & GV2D_SENSOR_REQUIRE_LOS) != 0u ? GV2D_TRUE : GV2D_FALSE;
}

static gv2d_fx gv2d_score_for_kind(unsigned int kind)
{
    if (kind == GV2D_HIT_KIND_NEAR_360) {
        return GV2D_FX_ONE;
    }
    if (kind == GV2D_HIT_KIND_CORE_CONE) {
        return (gv2d_fx)((GV2D_FX_ONE * 7L) / 8L);
    }
    if (kind == GV2D_HIT_KIND_PERIPHERAL) {
        return (gv2d_fx)(GV2D_FX_ONE / 2L);
    }
    return 0;
}

static int gv2d_is_better_hit(gv2d_fx score, gv2d_wide dist2, const gv2d_query *query)
{
    if (query->best_hit_index < 0) {
        return GV2D_TRUE;
    }
    if (score > query->best_score) {
        return GV2D_TRUE;
    }
    if (score == query->best_score && dist2 < query->best_dist2) {
        return GV2D_TRUE;
    }
    return GV2D_FALSE;
}

void gv2d_sensor_defaults(gv2d_sensor *sensor)
{
    if (sensor == 0) {
        return;
    }

    sensor->owner_id = GV2D_ID_NONE;
    sensor->detect_mask = 0UL;
    sensor->flags = GV2D_SENSOR_REQUIRE_LOS | GV2D_SENSOR_SKIP_DISABLED;
    sensor->origin = gv2d_vec2_make(0, 0);
    sensor->forward = gv2d_vec2_make(GV2D_FX_ONE, 0);
    sensor->range = gv2d_fx_from_int(8);
    sensor->near_range = 0;
    sensor->peripheral_range = 0;
    sensor->fov_tan = GV2D_TAN_FOV_90;
    sensor->peripheral_tan = GV2D_TAN_FOV_150;
}

void gv2d_query_clear(gv2d_query *query)
{
    if (query == 0) {
        return;
    }

    query->candidates = 0;
    query->tested = 0;
    query->detected = 0;
    query->written = 0;
    query->overflow = 0;
    query->best_hit_index = -1;
    query->best_target_index = -1;
    query->best_target_id = GV2D_ID_NONE;
    query->best_score = 0;
    query->best_dist2 = 0;
}

int gv2d_sensor_query(
    const gv2d_sensor *sensor,
    const gv2d_target *targets,
    int target_count,
    const gv2d_world *world,
    gv2d_hit *out_hits,
    int max_hits,
    gv2d_query *out_query
)
{
    gv2d_query local_query;
    gv2d_query *query;
    int i;

    if (out_query != 0) {
        query = out_query;
    } else {
        query = &local_query;
    }
    gv2d_query_clear(query);

    if (sensor == 0 || targets == 0 || target_count <= 0) {
        return 0;
    }
    if (max_hits < 0) {
        max_hits = 0;
    }

    for (i = 0; i < target_count; ++i) {
        const gv2d_target *target;
        unsigned int kind;
        gv2d_wide dot;
        gv2d_wide cross_abs;
        gv2d_wide dist2;
        gv2d_fx score;
        int in_core_range;
        int in_near_range;
        int in_peripheral_range;
        int blocked;
        int can_see;

        target = &targets[i];

        if (!gv2d_target_passes_basic_filters(sensor, target)) {
            continue;
        }

        if (world != 0 && world->target_filter != 0) {
            if (!world->target_filter(world->user, sensor, target)) {
                continue;
            }
        }

        query->candidates += 1;
        kind = GV2D_HIT_KIND_NONE;
        dot = 0;
        cross_abs = 0;
        dist2 = gv2d_distance_sq(sensor->origin, target->center);

        in_near_range = GV2D_FALSE;
        if ((sensor->flags & GV2D_SENSOR_USE_NEAR_360) != 0u) {
            in_near_range = gv2d_in_range(sensor->origin, target->center, sensor->near_range, target->radius);
        }

        if (in_near_range) {
            kind = GV2D_HIT_KIND_NEAR_360;
        } else {
            in_core_range = gv2d_in_range(sensor->origin, target->center, sensor->range, target->radius);
            if (in_core_range) {
                can_see = gv2d_in_cone(sensor->origin, sensor->forward, target->center, sensor->fov_tan, &dot, &cross_abs);
                if (can_see) {
                    kind = GV2D_HIT_KIND_CORE_CONE;
                }
            }

            if (kind == GV2D_HIT_KIND_NONE && (sensor->flags & GV2D_SENSOR_USE_PERIPHERAL_CONE) != 0u) {
                in_peripheral_range = gv2d_in_range(sensor->origin, target->center, sensor->peripheral_range, target->radius);
                if (in_peripheral_range) {
                    can_see = gv2d_in_cone(sensor->origin, sensor->forward, target->center, sensor->peripheral_tan, &dot, &cross_abs);
                    if (can_see) {
                        kind = GV2D_HIT_KIND_PERIPHERAL;
                    }
                }
            }
        }

        query->tested += 1;

        if (kind == GV2D_HIT_KIND_NONE) {
            continue;
        }

        blocked = GV2D_FALSE;
        if (gv2d_needs_los(sensor, kind)) {
            if (world != 0 && world->raycast_blocked != 0) {
                blocked = world->raycast_blocked(world->user, sensor->origin, target->center, sensor->owner_id, target->id);
            }
        }

        if (blocked) {
            continue;
        }

        score = gv2d_score_for_kind(kind);
        query->detected += 1;

        if (out_hits != 0 && query->written < max_hits) {
            gv2d_hit *hit;

            hit = &out_hits[query->written];
            hit->target_index = i;
            hit->target_id = target->id;
            hit->kind = kind;
            hit->blocked = blocked;
            hit->target_center = target->center;
            hit->dist2 = dist2;
            hit->dot = dot;
            hit->cross_abs = cross_abs;
            hit->score = score;

            if (gv2d_is_better_hit(score, dist2, query)) {
                query->best_hit_index = query->written;
                query->best_target_index = i;
                query->best_target_id = target->id;
                query->best_score = score;
                query->best_dist2 = dist2;
            }

            query->written += 1;
        } else {
            query->overflow = 1;
        }
    }

    return query->written;
}
