#include "gv2d/gv2d_debug.h"

void gv2d_debug_stream_init(gv2d_debug_stream *stream, gv2d_debug_prim *items, int capacity)
{
    if (stream == 0) {
        return;
    }

    stream->items = items;
    stream->capacity = capacity;
    stream->count = 0;
    stream->overflow = 0;
}

int gv2d_debug_push(gv2d_debug_stream *stream, const gv2d_debug_prim *prim)
{
    if (stream == 0 || prim == 0) {
        return GV2D_FALSE;
    }

    if (stream->items == 0 || stream->capacity <= 0 || stream->count >= stream->capacity) {
        stream->overflow = 1;
        return GV2D_FALSE;
    }

    stream->items[stream->count] = *prim;
    stream->count += 1;
    return GV2D_TRUE;
}

void gv2d_debug_sensor(gv2d_debug_stream *stream, const gv2d_sensor *sensor, unsigned long tag)
{
    gv2d_debug_prim prim;

    if (stream == 0 || sensor == 0) {
        return;
    }

    prim.type = GV2D_DEBUG_PRIM_CIRCLE;
    prim.tag = tag;
    prim.id = sensor->owner_id;
    prim.a = sensor->origin;
    prim.b = gv2d_vec2_make(0, 0);
    prim.radius = sensor->range;
    prim.param = 0;
    gv2d_debug_push(stream, &prim);

    prim.type = GV2D_DEBUG_PRIM_CONE;
    prim.tag = tag;
    prim.id = sensor->owner_id;
    prim.a = sensor->origin;
    prim.b = sensor->forward;
    prim.radius = sensor->range;
    prim.param = sensor->fov_tan;
    gv2d_debug_push(stream, &prim);

    if ((sensor->flags & GV2D_SENSOR_USE_NEAR_360) != 0u && sensor->near_range > 0) {
        prim.type = GV2D_DEBUG_PRIM_CIRCLE;
        prim.tag = tag;
        prim.id = sensor->owner_id;
        prim.a = sensor->origin;
        prim.b = gv2d_vec2_make(0, 0);
        prim.radius = sensor->near_range;
        prim.param = 1;
        gv2d_debug_push(stream, &prim);
    }

    if ((sensor->flags & GV2D_SENSOR_USE_PERIPHERAL_CONE) != 0u && sensor->peripheral_range > 0) {
        prim.type = GV2D_DEBUG_PRIM_CONE;
        prim.tag = tag;
        prim.id = sensor->owner_id;
        prim.a = sensor->origin;
        prim.b = sensor->forward;
        prim.radius = sensor->peripheral_range;
        prim.param = sensor->peripheral_tan;
        gv2d_debug_push(stream, &prim);
    }
}

void gv2d_debug_hit_ray(gv2d_debug_stream *stream, const gv2d_sensor *sensor, const gv2d_hit *hit, unsigned long tag)
{
    gv2d_debug_prim prim;

    if (stream == 0 || sensor == 0 || hit == 0) {
        return;
    }

    prim.type = GV2D_DEBUG_PRIM_LINE;
    prim.tag = tag;
    prim.id = hit->target_id;
    prim.a = sensor->origin;
    prim.b = hit->target_center;
    prim.radius = 0;
    prim.param = (gv2d_fx)hit->kind;
    gv2d_debug_push(stream, &prim);
}
