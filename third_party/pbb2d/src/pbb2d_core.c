#include "pbb2d_core.h"
#include "pbb2d_collision.h"
#include "pbb2d_mem.h"

static void pbb2d_touch(PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return;
    }
    ctx->mutation_serial++;
    if (ctx->mutation_serial <= 0) {
        ctx->mutation_serial = 1;
    }
}

static int pbb2d_type_id_valid(int type_id)
{
    return type_id > 0 && type_id < PBB2D_MAX_DEFS;
}

static PBB2D_TypeStats *pbb2d_type_stats_mut(PBB2D_Context *ctx, int type_id)
{
    if (ctx == 0 || !pbb2d_type_id_valid(type_id)) {
        return 0;
    }
    ctx->type_stats[type_id].type_id = type_id;
    return &ctx->type_stats[type_id];
}

static void pbb2d_init_context_defaults(PBB2D_Context *ctx)
{
    int i;

    if (ctx == 0) {
        return;
    }
    ctx->event_min_severity = PBB2D_EVENT_QUEUE_MIN_SEVERITY;
    for (i = 0; i < PBB2D_MAX_DEFS; ++i) {
        ctx->type_stats[i].type_id = i;
    }
}

static void pbb2d_type_note_spawn(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts == 0) {
        return;
    }
    ts->active_count++;
    ts->total_spawn_count++;
    ts->frame_spawn_count++;
}

static void pbb2d_type_note_release(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts == 0) {
        return;
    }
    if (ts->active_count > 0) {
        ts->active_count--;
    }
    ts->total_release_count++;
    ts->frame_release_count++;
}

static void pbb2d_type_note_rebuild_active(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->active_count++;
    }
}

static void pbb2d_type_note_updated(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_updated_count++;
    }
}

static void pbb2d_type_note_world_hit(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_world_hit_count++;
    }
}

static void pbb2d_type_note_object_hit(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_object_hit_count++;
    }
}

static void pbb2d_type_note_expired(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_expired_count++;
    }
}

static void pbb2d_type_note_split(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_split_count++;
    }
}

static void pbb2d_type_note_bounce(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_bounce_count++;
    }
}

static void pbb2d_type_note_pierce(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_pierce_count++;
    }
}

static void pbb2d_type_note_explode(PBB2D_Context *ctx, int type_id)
{
    PBB2D_TypeStats *ts;

    ts = pbb2d_type_stats_mut(ctx, type_id);
    if (ts != 0) {
        ts->frame_explode_count++;
    }
}

static void pbb2d_type_note_transform(PBB2D_Context *ctx, int old_type, int new_type)
{
    PBB2D_TypeStats *old_ts;
    PBB2D_TypeStats *new_ts;

    old_ts = pbb2d_type_stats_mut(ctx, old_type);
    if (old_ts != 0 && old_ts->active_count > 0) {
        old_ts->active_count--;
    }
    new_ts = pbb2d_type_stats_mut(ctx, new_type);
    if (new_ts != 0) {
        new_ts->active_count++;
        new_ts->total_transform_count++;
        new_ts->frame_transform_count++;
    }
}

static void pbb2d_type_reset_frame(PBB2D_Context *ctx)
{
    int i;

    if (ctx == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_DEFS; ++i) {
        ctx->type_stats[i].frame_spawn_count = 0;
        ctx->type_stats[i].frame_release_count = 0;
        ctx->type_stats[i].frame_updated_count = 0;
        ctx->type_stats[i].frame_world_hit_count = 0;
        ctx->type_stats[i].frame_object_hit_count = 0;
        ctx->type_stats[i].frame_expired_count = 0;
        ctx->type_stats[i].frame_split_count = 0;
        ctx->type_stats[i].frame_bounce_count = 0;
        ctx->type_stats[i].frame_pierce_count = 0;
        ctx->type_stats[i].frame_explode_count = 0;
        ctx->type_stats[i].frame_transform_count = 0;
    }
}

static void pbb2d_type_clear_active_counts(PBB2D_Context *ctx)
{
    int i;

    if (ctx == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_DEFS; ++i) {
        ctx->type_stats[i].active_count = 0;
    }
}

static void pbb2d_init_slot_metadata(PBB2D_Context *ctx)
{
    int i;

    if (ctx == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        ctx->items[i].slot_index = i;
        ctx->items[i].active_list_pos = -1;
        ctx->active_pos[i] = -1;
#if PBB2D_USE_ACTIVE_LIST
        ctx->active_indices[i] = -1;
        ctx->update_indices[i] = -1;
#endif
    }
}

static void pbb2d_emit_event(PBB2D_Context *ctx, int event_type, const PBB2D_Projectile *p, int reason, int hit_kind, int response, pbb2d_fp nx, pbb2d_fp ny)
{
    PBB2D_Event ev;
    int severity;

    if (ctx == 0) {
        return;
    }
    severity = pbb2d_event_default_severity(event_type);
    pbb2d_memzero(&ev, sizeof(PBB2D_Event));
    ev.type = event_type;
    ev.severity = severity;
    ev.reason = reason;
    ev.hit_kind = hit_kind;
    ev.response = response;
    ev.normal_x = nx;
    ev.normal_y = ny;
    if (p != 0) {
        ev.projectile_id = p->id;
        ev.projectile_type = p->type_id;
        ev.owner_id = p->owner_id;
        ev.target_id = p->target_id;
        ev.tag_mask = p->tag_mask;
        ev.x = p->x;
        ev.y = p->y;
    }
    if (ctx->hooks.on_event != 0) {
        ctx->hooks.on_event(ctx->hooks.user, &ev);
    }
#if PBB2D_ENABLE_EVENT_QUEUE
    if (severity < ctx->event_min_severity) {
        ctx->event_dropped_by_severity_count++;
        return;
    }
    if (ctx->event_count < PBB2D_MAX_EVENT_QUEUE) {
        ctx->events[ctx->event_write] = ev;
        ctx->event_write++;
        if (ctx->event_write >= PBB2D_MAX_EVENT_QUEUE) {
            ctx->event_write = 0;
        }
        ctx->event_count++;
    } else {
        ctx->event_dropped_count++;
    }
#endif
}



static int pbb2d_projectile_index(const PBB2D_Context *ctx, const PBB2D_Projectile *p)
{
    int i;
    int index;

    if (ctx == 0 || p == 0) {
        return -1;
    }
    index = p->slot_index;
    if (index >= 0 && index < PBB2D_MAX_PROJECTILES && &ctx->items[index] == p) {
        return index;
    }
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        if (&ctx->items[i] == p) {
            return i;
        }
    }
    return -1;
}

static void pbb2d_active_added(PBB2D_Context *ctx, int index)
{
    if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
        ctx->items[index].active_list_pos = ctx->active_count;
        ctx->active_pos[index] = ctx->active_count;
    }
#if PBB2D_USE_ACTIVE_LIST
    if (ctx->active_count >= 0 && ctx->active_count < PBB2D_MAX_PROJECTILES) {
        ctx->active_indices[ctx->active_count] = index;
    }
#endif
    ctx->active_count++;
    if (ctx->active_count > ctx->peak_active_count) {
        ctx->peak_active_count = ctx->active_count;
    }
}

static void pbb2d_active_removed(PBB2D_Context *ctx, int index)
{
#if PBB2D_USE_ACTIVE_LIST
    int pos;
    int last_pos;
    int moved;
    int j;

    if (ctx == 0 || ctx->active_count <= 0) {
        return;
    }
    pos = -1;
    if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
        pos = ctx->active_pos[index];
        if (pos < 0 || pos >= ctx->active_count || ctx->active_indices[pos] != index) {
            pos = -1;
        }
    }
    if (pos < 0) {
        for (j = 0; j < ctx->active_count; ++j) {
            if (ctx->active_indices[j] == index) {
                pos = j;
                break;
            }
        }
    }
    if (pos < 0) {
        if (ctx->active_count > 0) {
            ctx->active_count--;
        }
        return;
    }
    last_pos = ctx->active_count - 1;
#if PBB2D_ACTIVE_REMOVE_STABLE
    for (j = pos + 1; j <= last_pos; ++j) {
        moved = ctx->active_indices[j];
        ctx->active_indices[j - 1] = moved;
        if (moved >= 0 && moved < PBB2D_MAX_PROJECTILES) {
            ctx->active_pos[moved] = j - 1;
            ctx->items[moved].active_list_pos = j - 1;
        }
    }
#else
    moved = ctx->active_indices[last_pos];
    ctx->active_indices[pos] = moved;
    if (moved >= 0 && moved < PBB2D_MAX_PROJECTILES) {
        ctx->active_pos[moved] = pos;
        ctx->items[moved].active_list_pos = pos;
    }
#endif
    ctx->active_indices[last_pos] = -1;
    if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
        ctx->active_pos[index] = -1;
        ctx->items[index].active_list_pos = -1;
    }
    ctx->active_count--;
#else
    if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
        ctx->active_pos[index] = -1;
        ctx->items[index].active_list_pos = -1;
    }
    if (ctx->active_count > 0) {
        ctx->active_count--;
    }
#endif
}

static int pbb2d_is_response_valid(int response)
{
    return response >= PBB2D_RESPONSE_IGNORE && response <= PBB2D_RESPONSE_CUSTOM;
}

static void pbb2d_default_def(PBB2D_ProjectileDef *def)
{
    int i;

    pbb2d_memzero(def, sizeof(PBB2D_ProjectileDef));
    def->move_type = PBB2D_MOVE_LINEAR;
    def->on_world = PBB2D_RESPONSE_DESTROY;
    def->on_object = PBB2D_RESPONSE_DESTROY;
    def->on_life = PBB2D_RESPONSE_DESTROY;
    def->shape = PBB2D_SHAPE_AABB;
    def->collision_flags = 0;
    def->layer_mask = -1;
    def->team_mask = -1;
    def->collision_category = PBB2D_COLLISION_CATEGORY_PROJECTILE;
    def->collision_mask = PBB2D_COLLISION_MASK_ALL;
    def->tag_mask = PBB2D_TAG_NONE;
    def->w = PBB2D_FP_FROM_INT(8);
    def->h = PBB2D_FP_FROM_INT(8);
    def->life = -1;
    def->bounce_damping = PBB2D_FP_ONE;
    def->pierce_count = 1;
    def->wave_ny = PBB2D_FP_ONE;
    def->catch_radius = PBB2D_FP_FROM_INT(8);
    def->flags = PBB2D_FLAG_HIT_WORLD | PBB2D_FLAG_HIT_OBJECTS;
    for (i = 0; i < PBB2D_USER_INT_COUNT; ++i) {
        def->user_i[i] = 0;
    }
    for (i = 0; i < PBB2D_USER_FP_COUNT; ++i) {
        def->user_fp[i] = 0;
    }
}

void pbb2d_def_clear(PBB2D_ProjectileDef *def)
{
    if (def == 0) {
        return;
    }
    pbb2d_default_def(def);
}

void pbb2d_spawn_clear(PBB2D_SpawnDesc *desc)
{
    if (desc == 0) {
        return;
    }
    pbb2d_memzero(desc, sizeof(PBB2D_SpawnDesc));
    pbb2d_default_def(&desc->def);
    desc->weapon_slot = -1;
}

void pbb2d_context_init(PBB2D_Context *ctx, const PBB2D_Hooks *hooks)
{
    if (ctx == 0) {
        return;
    }
    pbb2d_memzero(ctx, sizeof(PBB2D_Context));
    if (hooks != 0) {
        ctx->hooks = *hooks;
    } else {
        pbb2d_memzero(&ctx->hooks, sizeof(PBB2D_Hooks));
    }
    ctx->next_id = 1;
    ctx->mutation_serial = 1;
    pbb2d_init_context_defaults(ctx);
    pbb2d_init_slot_metadata(ctx);
}

void pbb2d_context_reset(PBB2D_Context *ctx)
{
    PBB2D_Hooks hooks;

    if (ctx == 0) {
        return;
    }
    hooks = ctx->hooks;
    pbb2d_memzero(ctx, sizeof(PBB2D_Context));
    ctx->hooks = hooks;
    ctx->next_id = 1;
    ctx->mutation_serial = 1;
    pbb2d_init_context_defaults(ctx);
    pbb2d_init_slot_metadata(ctx);
}

int pbb2d_validate_def(const PBB2D_ProjectileDef *def, int *error_code)
{
    int code;
    int count;

    code = PBB2D_VALIDATE_OK;
    if (def == 0) {
        code = PBB2D_VALIDATE_NULL_DEF;
    } else if (def->move_type < PBB2D_MOVE_NONE || def->move_type > PBB2D_MOVE_CUSTOM) {
        code = PBB2D_VALIDATE_BAD_MOVE_TYPE;
    } else if (!pbb2d_is_response_valid(def->on_world)) {
        code = PBB2D_VALIDATE_BAD_WORLD_RESPONSE;
    } else if (!pbb2d_is_response_valid(def->on_object)) {
        code = PBB2D_VALIDATE_BAD_OBJECT_RESPONSE;
    } else if (!pbb2d_is_response_valid(def->on_life)) {
        code = PBB2D_VALIDATE_BAD_LIFE_RESPONSE;
    } else if (def->attach_mode < PBB2D_ATTACH_NONE || def->attach_mode > PBB2D_ATTACH_HIT_OBJECT) {
        code = PBB2D_VALIDATE_BAD_ATTACH_MODE;
    } else if (!pbb2d_shape_valid(def->shape)) {
        code = PBB2D_VALIDATE_BAD_SHAPE;
    } else if (def->w < 0 || def->h < 0 || def->radius < 0) {
        code = PBB2D_VALIDATE_BAD_SIZE;
    } else if (def->life < -1) {
        code = PBB2D_VALIDATE_BAD_LIFE;
    } else if (def->warmup < 0) {
        code = PBB2D_VALIDATE_BAD_WARMUP;
    } else {
        count = def->child_count;
        if (count < 0) {
            count = -count;
        }
        if (count > PBB2D_MAX_CHILD_SPAWN) {
            code = PBB2D_VALIDATE_BAD_CHILD_COUNT;
        }
    }
    if (error_code != 0) {
        *error_code = code;
    }
    return code == PBB2D_VALIDATE_OK;
}

int pbb2d_set_def(PBB2D_Context *ctx, int type_id, const PBB2D_ProjectileDef *def)
{
    if (ctx == 0 || def == 0) {
        return 0;
    }
    if (type_id <= 0 || type_id >= PBB2D_MAX_DEFS) {
        return 0;
    }
    if (!pbb2d_validate_def(def, 0)) {
        return 0;
    }
    ctx->defs[type_id] = *def;
    ctx->defs[type_id].used = 1;
    ctx->defs[type_id].type_id = type_id;
    ctx->type_stats[type_id].type_id = type_id;
    pbb2d_touch(ctx);
    return 1;
}

const PBB2D_ProjectileDef *pbb2d_get_def(const PBB2D_Context *ctx, int type_id)
{
    if (ctx == 0) {
        return 0;
    }
    if (type_id <= 0 || type_id >= PBB2D_MAX_DEFS) {
        return 0;
    }
    if (!ctx->defs[type_id].used) {
        return 0;
    }
    return &ctx->defs[type_id];
}

static PBB2D_Projectile *pbb2d_take_slot(PBB2D_Context *ctx)
{
    int i;
    int index;
    int start;
    PBB2D_Projectile *p;

    if (ctx->active_count >= PBB2D_MAX_PROJECTILES) {
        ctx->failed_spawn_count++;
        ctx->frame_failed_spawn_count++;
        return 0;
    }
    start = ctx->spawn_cursor;
    if (start < 0 || start >= PBB2D_MAX_PROJECTILES) {
        start = 0;
    }
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        index = start + i;
        if (index >= PBB2D_MAX_PROJECTILES) {
            index -= PBB2D_MAX_PROJECTILES;
        }
        p = &ctx->items[index];
        if (!p->active) {
            pbb2d_memzero(p, sizeof(PBB2D_Projectile));
            p->slot_index = index;
            p->active_list_pos = -1;
            p->active = 1;
            p->flags = PBB2D_FLAG_ACTIVE;
            p->id = ctx->next_id;
            p->weapon_slot = -1;
            p->spawn_frame = ctx->frame;
            ctx->next_id++;
            if (ctx->next_id <= 0) {
                ctx->next_id = 1;
            }
            ctx->spawn_cursor = index + 1;
            if (ctx->spawn_cursor >= PBB2D_MAX_PROJECTILES) {
                ctx->spawn_cursor = 0;
            }
            pbb2d_active_added(ctx, index);
            pbb2d_touch(ctx);
            return p;
        }
    }
    ctx->failed_spawn_count++;
    ctx->frame_failed_spawn_count++;
    return 0;
}

static void pbb2d_copy_user_fields(PBB2D_Projectile *p, const PBB2D_ProjectileDef *def)
{
    int i;

    for (i = 0; i < PBB2D_USER_INT_COUNT; ++i) {
        p->user_i[i] = def->user_i[i];
    }
    for (i = 0; i < PBB2D_USER_FP_COUNT; ++i) {
        p->user_fp[i] = def->user_fp[i];
    }
}

static void pbb2d_apply_def(PBB2D_Projectile *p, const PBB2D_ProjectileDef *def)
{
    p->type_id = def->type_id;
    p->move_type = def->move_type;
    p->on_world = def->on_world;
    p->on_object = def->on_object;
    p->on_life = def->on_life;
    p->shape = def->shape;
    p->collision_flags = def->collision_flags;
    p->layer_mask = def->layer_mask;
    p->team_mask = def->team_mask;
    p->collision_category = def->collision_category;
    p->collision_mask = def->collision_mask;
    p->tag_mask = def->tag_mask;
    p->w = def->w;
    p->h = def->h;
    p->speed = def->speed;
    p->max_speed = def->max_speed;
    p->ax = def->ax;
    p->ay = def->ay;
    p->gravity = def->gravity;
    p->friction = def->friction;
    p->damage = def->damage;
    p->element = def->element;
    p->team = def->team;
    p->hit_mask = def->hit_mask;
    p->world_mask = def->world_mask;
    p->life = def->life;
    p->warmup = def->warmup;
    p->bounce_left = def->bounce_count;
    p->bounce_damping = def->bounce_damping;
    p->pierce_left = def->pierce_count;
    p->turn_rate = def->turn_rate;
    p->homing_range = def->homing_range;
    p->wave_amp = def->wave_amp;
    p->wave_speed = def->wave_speed;
    p->wave_nx = def->wave_nx;
    p->wave_ny = def->wave_ny;
    p->orbit_radius = def->orbit_radius;
    p->angular_speed = def->angular_speed;
    p->radius = def->radius;
    p->max_distance = def->max_distance;
    p->return_speed = def->return_speed;
    p->catch_radius = def->catch_radius;
    p->attach_mode = def->attach_mode;
    p->socket_id = def->socket_id;
    p->offset_x = def->offset_x;
    p->offset_y = def->offset_y;
    p->child_type = def->child_type;
    p->child_count = def->child_count;
    p->child_angle_step = def->child_angle_step;
    p->child_speed = def->child_speed;
    p->flags = def->flags | PBB2D_FLAG_ACTIVE;
    pbb2d_copy_user_fields(p, def);
}

static int pbb2d_get_anchor(PBB2D_Context *ctx, int object_id, int socket_id, pbb2d_fp *x, pbb2d_fp *y, int *face_x, int *face_y)
{
    int ok;

    if (ctx->hooks.get_anchor == 0) {
        return 0;
    }
    ok = ctx->hooks.get_anchor(ctx->hooks.user, object_id, socket_id, x, y, face_x, face_y);
    return ok;
}

static void pbb2d_apply_spawn_position(PBB2D_Context *ctx, PBB2D_Projectile *p, const PBB2D_SpawnDesc *desc)
{
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp ox;
    pbb2d_fp oy;
    pbb2d_fp dx;
    pbb2d_fp dy;
    int face_x;
    int face_y;
    int has_anchor;
    int socket_id;

    ax = 0;
    ay = 0;
    face_x = 1;
    face_y = 0;
    socket_id = desc->socket_id;
    if (socket_id == 0) {
        socket_id = p->socket_id;
    }

    has_anchor = 0;
    if (p->owner_id != PBB2D_NO_ID) {
        has_anchor = pbb2d_get_anchor(ctx, p->owner_id, socket_id, &ax, &ay, &face_x, &face_y);
    }

    if (desc->has_pos) {
        p->x = desc->x;
        p->y = desc->y;
    } else if (has_anchor) {
        ox = p->offset_x;
        oy = p->offset_y;
        if ((p->flags & PBB2D_FLAG_FACING_OFFSET) && face_x < 0) {
            ox = -ox;
        }
        p->x = ax + ox;
        p->y = ay + oy;
    } else {
        p->x = 0;
        p->y = 0;
    }

    p->prev_x = p->x;
    p->prev_y = p->y;
    p->base_x = p->x;
    p->base_y = p->y;
    p->spawn_x = p->x;
    p->spawn_y = p->y;

    if (desc->has_dir) {
        dx = desc->dir_x;
        dy = desc->dir_y;
    } else {
        dx = PBB2D_FP_FROM_INT(face_x);
        dy = PBB2D_FP_FROM_INT(face_y);
        if (dx == 0 && dy == 0) {
            dx = PBB2D_FP_ONE;
        }
    }

    if (p->speed != 0) {
        pbb2d_vec_set_len_approx(dx, dy, p->speed, &p->vx, &p->vy);
    } else {
        p->vx = dx;
        p->vy = dy;
    }
}

PBB2D_Projectile *pbb2d_spawn(PBB2D_Context *ctx, const PBB2D_SpawnDesc *desc)
{
    PBB2D_Projectile *p;

    if (ctx == 0 || desc == 0) {
        return 0;
    }
    if (!pbb2d_validate_def(&desc->def, 0)) {
        ctx->rejected_spawn_count++;
        ctx->frame_rejected_spawn_count++;
        return 0;
    }
    p = pbb2d_take_slot(ctx);
    if (p == 0) {
        return 0;
    }
    p->owner_id = desc->owner_id;
    p->target_id = desc->target_id;
    p->parent_id = desc->parent_id;
    p->weapon_slot = desc->weapon_slot;
    p->weapon_id = desc->weapon_id;
    pbb2d_apply_def(p, &desc->def);
    if (desc->type_id > 0) {
        p->type_id = desc->type_id;
    }
    if (p->attach_mode == PBB2D_ATTACH_OWNER) {
        p->attach_id = p->owner_id;
    }
    pbb2d_apply_spawn_position(ctx, p, desc);
    ctx->total_spawn_count++;
    ctx->frame_spawn_count++;
    pbb2d_type_note_spawn(ctx, p->type_id);
    if (ctx->hooks.on_spawn != 0) {
        ctx->hooks.on_spawn(ctx->hooks.user, p);
    }
    pbb2d_emit_event(ctx, PBB2D_EVENT_SPAWN, p, PBB2D_RELEASE_NONE, 0, 0, 0, 0);
    return p;
}

int pbb2d_spawn_batch(PBB2D_Context *ctx, const PBB2D_SpawnDesc *descs, int count, PBB2D_Projectile **out_projectiles)
{
    int i;
    int made;
    PBB2D_Projectile *p;

    if (ctx == 0 || descs == 0 || count <= 0) {
        return 0;
    }
    made = 0;
    for (i = 0; i < count; ++i) {
        if (out_projectiles != 0) {
            out_projectiles[i] = 0;
        }
        p = pbb2d_spawn(ctx, &descs[i]);
        if (out_projectiles != 0) {
            out_projectiles[i] = p;
        }
        if (p != 0) {
            made++;
        }
    }
    return made;
}

PBB2D_Projectile *pbb2d_spawn_type(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y)
{
    const PBB2D_ProjectileDef *def;
    PBB2D_SpawnDesc desc;

    def = pbb2d_get_def(ctx, type_id);
    if (def == 0) {
        if (ctx != 0) {
            ctx->rejected_spawn_count++;
            ctx->frame_rejected_spawn_count++;
        }
        return 0;
    }
    pbb2d_spawn_clear(&desc);
    desc.def = *def;
    desc.type_id = type_id;
    desc.owner_id = owner_id;
    desc.socket_id = socket_id;
    desc.has_pos = 1;
    desc.x = x;
    desc.y = y;
    desc.has_dir = 1;
    desc.dir_x = dir_x;
    desc.dir_y = dir_y;
    return pbb2d_spawn(ctx, &desc);
}

void pbb2d_release(PBB2D_Context *ctx, PBB2D_Projectile *p, int reason)
{
    int index;

    if (ctx == 0 || p == 0) {
        return;
    }
    if (!p->active) {
        return;
    }
    index = pbb2d_projectile_index(ctx, p);
    ctx->total_release_count++;
    ctx->frame_release_count++;
    pbb2d_type_note_release(ctx, p->type_id);
    if (ctx->hooks.on_release != 0) {
        ctx->hooks.on_release(ctx->hooks.user, p, reason);
    }
    pbb2d_emit_event(ctx, PBB2D_EVENT_RELEASE, p, reason, 0, 0, 0, 0);
    p->active = 0;
    p->flags = 0;
    if (index >= 0) {
        pbb2d_active_removed(ctx, index);
    } else if (ctx->active_count > 0) {
        ctx->active_count--;
    }
    pbb2d_touch(ctx);
}

void pbb2d_release_by_id(PBB2D_Context *ctx, int projectile_id, int reason)
{
    PBB2D_Projectile *p;

    p = pbb2d_find_by_id(ctx, projectile_id);
    if (p != 0) {
        pbb2d_release(ctx, p, reason);
    }
}

PBB2D_Projectile *pbb2d_find_by_id(PBB2D_Context *ctx, int projectile_id)
{
    int i;
    int index;

    if (ctx == 0 || projectile_id == PBB2D_NO_ID) {
        return 0;
    }
#if PBB2D_USE_ACTIVE_LIST
    for (i = 0; i < ctx->active_count; ++i) {
        index = ctx->active_indices[i];
        if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
            if (ctx->items[index].active && ctx->items[index].id == projectile_id) {
                return &ctx->items[index];
            }
        }
    }
#else
    (void)index;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        if (ctx->items[i].active && ctx->items[i].id == projectile_id) {
            return &ctx->items[i];
        }
    }
#endif
    return 0;
}

PBB2D_Projectile *pbb2d_get_active(PBB2D_Context *ctx, int active_index)
{
    int i;
    int seen;
    int slot;

    if (ctx == 0 || active_index < 0 || active_index >= ctx->active_count) {
        return 0;
    }
#if PBB2D_USE_ACTIVE_LIST
    (void)i;
    (void)seen;
    slot = ctx->active_indices[active_index];
    if (slot < 0 || slot >= PBB2D_MAX_PROJECTILES) {
        return 0;
    }
    if (!ctx->items[slot].active) {
        return 0;
    }
    return &ctx->items[slot];
#else
    seen = 0;
    slot = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        if (ctx->items[i].active) {
            if (seen == active_index) {
                return &ctx->items[i];
            }
            seen++;
        }
    }
    (void)slot;
#endif
    return 0;
}

const PBB2D_Projectile *pbb2d_get_active_const(const PBB2D_Context *ctx, int active_index)
{
    int i;
    int seen;
    int slot;

    if (ctx == 0 || active_index < 0 || active_index >= ctx->active_count) {
        return 0;
    }
#if PBB2D_USE_ACTIVE_LIST
    (void)i;
    (void)seen;
    slot = ctx->active_indices[active_index];
    if (slot < 0 || slot >= PBB2D_MAX_PROJECTILES) {
        return 0;
    }
    if (!ctx->items[slot].active) {
        return 0;
    }
    return &ctx->items[slot];
#else
    seen = 0;
    slot = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        if (ctx->items[i].active) {
            if (seen == active_index) {
                return &ctx->items[i];
            }
            seen++;
        }
    }
    (void)slot;
#endif
    return 0;
}

void pbb2d_rebuild_active_list(PBB2D_Context *ctx)
{
    int i;

    if (ctx == 0) {
        return;
    }
    ctx->active_count = 0;
    pbb2d_type_clear_active_counts(ctx);
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        ctx->items[i].slot_index = i;
        ctx->items[i].active_list_pos = -1;
        ctx->active_pos[i] = -1;
#if PBB2D_USE_ACTIVE_LIST
        ctx->active_indices[i] = -1;
#endif
        if (ctx->items[i].active) {
            ctx->items[i].active_list_pos = ctx->active_count;
            ctx->active_pos[i] = ctx->active_count;
#if PBB2D_USE_ACTIVE_LIST
            if (ctx->active_count < PBB2D_MAX_PROJECTILES) {
                ctx->active_indices[ctx->active_count] = i;
            }
#endif
            pbb2d_type_note_rebuild_active(ctx, ctx->items[i].type_id);
            ctx->active_count++;
        }
    }
    if (ctx->active_count > ctx->peak_active_count) {
        ctx->peak_active_count = ctx->active_count;
    }
    if (ctx->spawn_cursor < 0 || ctx->spawn_cursor >= PBB2D_MAX_PROJECTILES) {
        ctx->spawn_cursor = 0;
    }
    pbb2d_touch(ctx);
}

void pbb2d_get_stats(const PBB2D_Context *ctx, PBB2D_Stats *out)
{
    int i;

    if (out == 0) {
        return;
    }
    pbb2d_memzero(out, sizeof(PBB2D_Stats));
    if (ctx == 0) {
        return;
    }
    out->capacity = PBB2D_MAX_PROJECTILES;
    out->active_count = ctx->active_count;
    out->peak_active_count = ctx->peak_active_count;
    out->frame = ctx->frame;
    out->spawn_cursor = ctx->spawn_cursor;
    out->next_id = ctx->next_id;
    out->mutation_serial = ctx->mutation_serial;
    out->failed_spawn_count = ctx->failed_spawn_count;
    out->rejected_spawn_count = ctx->rejected_spawn_count;
    out->active_list_enabled = PBB2D_USE_ACTIVE_LIST;
    out->active_remove_stable = PBB2D_ACTIVE_REMOVE_STABLE;
    out->skip_newborns_enabled = PBB2D_SKIP_NEWBORNS_THIS_FRAME;
    out->event_count = ctx->event_count;
    out->event_dropped_count = ctx->event_dropped_count;
    out->event_min_severity = ctx->event_min_severity;
    out->event_dropped_by_severity_count = ctx->event_dropped_by_severity_count;
    out->total_spawn_count = ctx->total_spawn_count;
    out->total_release_count = ctx->total_release_count;
    out->frame_spawn_count = ctx->frame_spawn_count;
    out->frame_release_count = ctx->frame_release_count;
    out->frame_failed_spawn_count = ctx->frame_failed_spawn_count;
    out->frame_rejected_spawn_count = ctx->frame_rejected_spawn_count;
    out->frame_updated_count = ctx->frame_updated_count;
    out->frame_world_trace_count = ctx->frame_world_trace_count;
    out->frame_object_query_count = ctx->frame_object_query_count;
    out->frame_world_hit_count = ctx->frame_world_hit_count;
    out->frame_object_hit_count = ctx->frame_object_hit_count;
    out->frame_expired_count = ctx->frame_expired_count;
    out->frame_split_count = ctx->frame_split_count;
    out->frame_bounce_count = ctx->frame_bounce_count;
    out->frame_pierce_count = ctx->frame_pierce_count;
    out->frame_explode_count = ctx->frame_explode_count;
    out->frame_transform_count = ctx->frame_transform_count;
    for (i = 0; i < PBB2D_MAX_DEFS; ++i) {
        if (ctx->defs[i].used) {
            out->def_count++;
        }
    }
}

int pbb2d_get_type_stats(const PBB2D_Context *ctx, int type_id, PBB2D_TypeStats *out)
{
    if (out == 0) {
        return 0;
    }
    pbb2d_memzero(out, sizeof(PBB2D_TypeStats));
    if (ctx == 0 || !pbb2d_type_id_valid(type_id)) {
        return 0;
    }
    *out = ctx->type_stats[type_id];
    out->type_id = type_id;
    return 1;
}

static int pbb2d_type_stats_nonzero(const PBB2D_TypeStats *ts)
{
    if (ts == 0) {
        return 0;
    }
    return ts->active_count != 0 || ts->total_spawn_count != 0 || ts->total_release_count != 0 || ts->total_transform_count != 0;
}

int pbb2d_collect_type_stats(const PBB2D_Context *ctx, PBB2D_TypeStats *out, int max_count, int only_used)
{
    int i;
    int count;

    if (ctx == 0) {
        return 0;
    }
    count = 0;
    for (i = 1; i < PBB2D_MAX_DEFS; ++i) {
        if (only_used && !ctx->defs[i].used && !pbb2d_type_stats_nonzero(&ctx->type_stats[i])) {
            continue;
        }
        if (out != 0 && count < max_count) {
            out[count] = ctx->type_stats[i];
            out[count].type_id = i;
        }
        count++;
    }
    return count;
}

void pbb2d_reset_type_profile(PBB2D_Context *ctx)
{
    int i;
    int active_count;

    if (ctx == 0) {
        return;
    }
    for (i = 0; i < PBB2D_MAX_DEFS; ++i) {
        active_count = ctx->type_stats[i].active_count;
        pbb2d_memzero(&ctx->type_stats[i], sizeof(PBB2D_TypeStats));
        ctx->type_stats[i].type_id = i;
        ctx->type_stats[i].active_count = active_count;
    }
}

void pbb2d_reset_frame_stats(PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return;
    }
    ctx->frame_spawn_count = 0;
    ctx->frame_release_count = 0;
    ctx->frame_failed_spawn_count = 0;
    ctx->frame_rejected_spawn_count = 0;
    ctx->frame_updated_count = 0;
    ctx->frame_world_trace_count = 0;
    ctx->frame_object_query_count = 0;
    ctx->frame_world_hit_count = 0;
    ctx->frame_object_hit_count = 0;
    ctx->frame_expired_count = 0;
    ctx->frame_split_count = 0;
    ctx->frame_bounce_count = 0;
    ctx->frame_pierce_count = 0;
    ctx->frame_explode_count = 0;
    ctx->frame_transform_count = 0;
    pbb2d_type_reset_frame(ctx);
}

int pbb2d_get_frame(const PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return 0;
    }
    return ctx->frame;
}

int pbb2d_get_mutation_serial(const PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return 0;
    }
    return ctx->mutation_serial;
}

int pbb2d_count_active(const PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return 0;
    }
    return ctx->active_count;
}

static int pbb2d_count_filtered(const PBB2D_Context *ctx, int use_owner, int owner_id, int use_team, int team, int type_id)
{
    int i;
    int count;
    const PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active_const(ctx, i);
        if (p != 0) {
            if ((!use_owner || p->owner_id == owner_id) && (!use_team || p->team == team)) {
                if (type_id <= 0 || p->type_id == type_id) {
                    count++;
                }
            }
        }
    }
    return count;
}

int pbb2d_count_by_type(const PBB2D_Context *ctx, int type_id)
{
    return pbb2d_count_filtered(ctx, 0, 0, 0, 0, type_id);
}

int pbb2d_count_by_owner_type(const PBB2D_Context *ctx, int owner_id, int type_id)
{
    return pbb2d_count_filtered(ctx, 1, owner_id, 0, 0, type_id);
}

int pbb2d_count_by_team_type(const PBB2D_Context *ctx, int team, int type_id)
{
    return pbb2d_count_filtered(ctx, 0, 0, 1, team, type_id);
}

int pbb2d_count_by_owner(const PBB2D_Context *ctx, int owner_id)
{
    return pbb2d_count_by_owner_type(ctx, owner_id, 0);
}

int pbb2d_count_by_team(const PBB2D_Context *ctx, int team)
{
    return pbb2d_count_by_team_type(ctx, team, 0);
}

int pbb2d_projectile_has_tag(const PBB2D_Projectile *p, int tag_mask)
{
    if (p == 0) {
        return 0;
    }
    if (tag_mask == 0) {
        return 1;
    }
    return (p->tag_mask & tag_mask) != 0;
}

int pbb2d_projectile_matches_category(const PBB2D_Projectile *p, int category_bits)
{
    if (p == 0) {
        return 0;
    }
    if (category_bits == 0) {
        return 1;
    }
    return (p->collision_category & category_bits) != 0;
}

int pbb2d_projectile_can_hit_category(const PBB2D_Projectile *p, int category_bits)
{
    if (p == 0) {
        return 0;
    }
    if (category_bits == 0) {
        return 1;
    }
    return (p->collision_mask & category_bits) != 0;
}

void pbb2d_projectile_set_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask)
{
    if (p == 0) {
        return;
    }
    p->tag_mask |= tag_mask;
    pbb2d_touch(ctx);
}

void pbb2d_projectile_clear_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask)
{
    if (p == 0) {
        return;
    }
    p->tag_mask &= ~tag_mask;
    pbb2d_touch(ctx);
}

int pbb2d_count_by_tag(const PBB2D_Context *ctx, int tag_mask)
{
    int i;
    int count;
    const PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active_const(ctx, i);
        if (pbb2d_projectile_has_tag(p, tag_mask)) {
            count++;
        }
    }
    return count;
}

int pbb2d_count_by_category(const PBB2D_Context *ctx, int category_bits)
{
    int i;
    int count;
    const PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active_const(ctx, i);
        if (pbb2d_projectile_matches_category(p, category_bits)) {
            count++;
        }
    }
    return count;
}

int pbb2d_for_each_active(PBB2D_Context *ctx, PBB2D_ForEachFn fn, void *user)
{
    int i;
    int count;
    PBB2D_Projectile *p;

    if (ctx == 0 || fn == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active(ctx, i);
        if (p != 0) {
            count++;
            if (!fn(user, p)) {
                break;
            }
        }
    }
    return count;
}

static int pbb2d_draw_filter(const PBB2D_Projectile *p, int layer_mask, int tag_mask)
{
    if (p == 0) {
        return 0;
    }
    if (layer_mask != 0 && p->layer_mask != 0 && (p->layer_mask & layer_mask) == 0) {
        return 0;
    }
    if (tag_mask != 0 && (p->tag_mask & tag_mask) == 0) {
        return 0;
    }
    return 1;
}

static void pbb2d_fill_draw_item(PBB2D_DrawItem *item, const PBB2D_Projectile *p)
{
    if (item == 0 || p == 0) {
        return;
    }
    item->projectile_id = p->id;
    item->projectile_type = p->type_id;
    item->owner_id = p->owner_id;
    item->target_id = p->target_id;
    item->team = p->team;
    item->layer_mask = p->layer_mask;
    item->tag_mask = p->tag_mask;
    item->shape = p->shape;
    item->flags = p->flags;
    item->x = p->x;
    item->y = p->y;
    item->prev_x = p->prev_x;
    item->prev_y = p->prev_y;
    item->vx = p->vx;
    item->vy = p->vy;
    item->w = p->w;
    item->h = p->h;
    item->radius = p->radius;
    item->phase = p->phase;
}

int pbb2d_collect_draw_items(const PBB2D_Context *ctx, PBB2D_DrawItem *out, int max_count, int layer_mask, int tag_mask)
{
    int i;
    int count;
    const PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active_const(ctx, i);
        if (pbb2d_draw_filter(p, layer_mask, tag_mask)) {
            if (out != 0 && count < max_count) {
                pbb2d_fill_draw_item(&out[count], p);
            }
            count++;
        }
    }
    return count;
}

int pbb2d_for_each_draw(const PBB2D_Context *ctx, PBB2D_DrawEachFn fn, void *user, int layer_mask, int tag_mask)
{
    int i;
    int count;
    PBB2D_DrawItem item;
    const PBB2D_Projectile *p;

    if (ctx == 0 || fn == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < ctx->active_count; ++i) {
        p = pbb2d_get_active_const(ctx, i);
        if (pbb2d_draw_filter(p, layer_mask, tag_mask)) {
            pbb2d_fill_draw_item(&item, p);
            count++;
            if (!fn(user, &item)) {
                break;
            }
        }
    }
    return count;
}

static int pbb2d_kill_filtered(PBB2D_Context *ctx, int use_owner, int owner_id, int use_team, int team, int type_id, int reason)
{
    int i;
    int killed;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    killed = 0;
    i = 0;
    while (i < ctx->active_count) {
        p = pbb2d_get_active(ctx, i);
        if (p != 0 && (!use_owner || p->owner_id == owner_id) && (!use_team || p->team == team) && (type_id <= 0 || p->type_id == type_id)) {
            pbb2d_release(ctx, p, reason);
            killed++;
        } else {
            i++;
        }
    }
    return killed;
}

int pbb2d_kill_by_type(PBB2D_Context *ctx, int type_id, int reason)
{
    return pbb2d_kill_filtered(ctx, 0, 0, 0, 0, type_id, reason);
}

int pbb2d_kill_by_owner_type(PBB2D_Context *ctx, int owner_id, int type_id, int reason)
{
    return pbb2d_kill_filtered(ctx, 1, owner_id, 0, 0, type_id, reason);
}

int pbb2d_kill_by_team_type(PBB2D_Context *ctx, int team, int type_id, int reason)
{
    return pbb2d_kill_filtered(ctx, 0, 0, 1, team, type_id, reason);
}

int pbb2d_kill_by_owner(PBB2D_Context *ctx, int owner_id, int reason)
{
    return pbb2d_kill_by_owner_type(ctx, owner_id, 0, reason);
}

int pbb2d_kill_by_team(PBB2D_Context *ctx, int team, int reason)
{
    return pbb2d_kill_by_team_type(ctx, team, 0, reason);
}

int pbb2d_kill_by_tag(PBB2D_Context *ctx, int tag_mask, int reason)
{
    int i;
    int killed;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    killed = 0;
    i = 0;
    while (i < ctx->active_count) {
        p = pbb2d_get_active(ctx, i);
        if (pbb2d_projectile_has_tag(p, tag_mask)) {
            pbb2d_release(ctx, p, reason);
            killed++;
        } else {
            i++;
        }
    }
    return killed;
}

int pbb2d_kill_by_category(PBB2D_Context *ctx, int category_bits, int reason)
{
    int i;
    int killed;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return 0;
    }
    killed = 0;
    i = 0;
    while (i < ctx->active_count) {
        p = pbb2d_get_active(ctx, i);
        if (pbb2d_projectile_matches_category(p, category_bits)) {
            pbb2d_release(ctx, p, reason);
            killed++;
        } else {
            i++;
        }
    }
    return killed;
}

int pbb2d_kill_in_radius(PBB2D_Context *ctx, pbb2d_fp x, pbb2d_fp y, pbb2d_fp radius, int reason)
{
    int i;
    int killed;
    PBB2D_Projectile *p;
    pbb2d_fp dx;
    pbb2d_fp dy;

    if (ctx == 0 || radius < 0) {
        return 0;
    }
    killed = 0;
    i = 0;
    while (i < ctx->active_count) {
        p = pbb2d_get_active(ctx, i);
        if (p != 0) {
            dx = p->x - x;
            dy = p->y - y;
            if (pbb2d_vec_len_approx(dx, dy) <= radius) {
                pbb2d_release(ctx, p, reason);
                killed++;
            } else {
                i++;
            }
        } else {
            i++;
        }
    }
    return killed;
}

void pbb2d_clear_events(PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return;
    }
    ctx->event_read = 0;
    ctx->event_write = 0;
    ctx->event_count = 0;
}

void pbb2d_set_event_min_severity(PBB2D_Context *ctx, int min_severity)
{
    if (ctx == 0) {
        return;
    }
    if (min_severity < PBB2D_EVENT_SEVERITY_NONE) {
        min_severity = PBB2D_EVENT_SEVERITY_NONE;
    }
    if (min_severity > PBB2D_EVENT_SEVERITY_CRITICAL) {
        min_severity = PBB2D_EVENT_SEVERITY_CRITICAL;
    }
    ctx->event_min_severity = min_severity;
}

int pbb2d_get_event_min_severity(const PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return PBB2D_EVENT_QUEUE_MIN_SEVERITY;
    }
    return ctx->event_min_severity;
}

int pbb2d_event_count(const PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return 0;
    }
    return ctx->event_count;
}

int pbb2d_poll_event(PBB2D_Context *ctx, PBB2D_Event *out)
{
    if (ctx == 0 || out == 0 || ctx->event_count <= 0) {
        return 0;
    }
    *out = ctx->events[ctx->event_read];
    ctx->event_read++;
    if (ctx->event_read >= PBB2D_MAX_EVENT_QUEUE) {
        ctx->event_read = 0;
    }
    ctx->event_count--;
    return 1;
}

int pbb2d_peek_event(const PBB2D_Context *ctx, int index, PBB2D_Event *out)
{
    int pos;

    if (ctx == 0 || out == 0 || index < 0 || index >= ctx->event_count) {
        return 0;
    }
    pos = ctx->event_read + index;
    while (pos >= PBB2D_MAX_EVENT_QUEUE) {
        pos -= PBB2D_MAX_EVENT_QUEUE;
    }
    *out = ctx->events[pos];
    return 1;
}

static int pbb2d_memory_has(const PBB2D_Projectile *p, int object_id)
{
    int i;

    if (object_id == PBB2D_NO_ID) {
        return 0;
    }
    for (i = 0; i < p->hit_memory_count; ++i) {
        if (p->hit_memory[i] == object_id) {
            return 1;
        }
    }
    return 0;
}

static void pbb2d_memory_add(PBB2D_Projectile *p, int object_id)
{
    int i;

    if (object_id == PBB2D_NO_ID) {
        return;
    }
    if (pbb2d_memory_has(p, object_id)) {
        return;
    }
    if (p->hit_memory_count < PBB2D_MAX_HIT_MEMORY) {
        p->hit_memory[p->hit_memory_count] = object_id;
        p->hit_memory_count++;
        return;
    }
    for (i = 1; i < PBB2D_MAX_HIT_MEMORY; ++i) {
        p->hit_memory[i - 1] = p->hit_memory[i];
    }
    p->hit_memory[PBB2D_MAX_HIT_MEMORY - 1] = object_id;
}

static int pbb2d_build_ignore(const PBB2D_Projectile *p, int *ignore_ids)
{
    int count;
    int i;

    count = 0;
    if (!(p->flags & PBB2D_FLAG_ALLOW_OWNER_HIT) && p->owner_id != PBB2D_NO_ID) {
        ignore_ids[count] = p->owner_id;
        count++;
    }
    for (i = 0; i < p->hit_memory_count && count < (PBB2D_MAX_HIT_MEMORY + 1); ++i) {
        ignore_ids[count] = p->hit_memory[i];
        count++;
    }
    return count;
}

static void pbb2d_get_attach_position(PBB2D_Context *ctx, PBB2D_Projectile *p, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp ox;
    pbb2d_fp oy;
    int face_x;
    int face_y;
    int ok;
    int anchor_id;

    *out_x = p->x;
    *out_y = p->y;
    anchor_id = PBB2D_NO_ID;
    if (p->attach_mode == PBB2D_ATTACH_OWNER) {
        anchor_id = p->owner_id;
    } else if (p->attach_mode == PBB2D_ATTACH_HIT_OBJECT) {
        anchor_id = p->attach_id;
    }
    if (anchor_id == PBB2D_NO_ID) {
        return;
    }
    ax = 0;
    ay = 0;
    face_x = 1;
    face_y = 0;
    ok = pbb2d_get_anchor(ctx, anchor_id, p->socket_id, &ax, &ay, &face_x, &face_y);
    if (!ok) {
        return;
    }
    ox = p->offset_x;
    oy = p->offset_y;
    if ((p->flags & PBB2D_FLAG_FACING_OFFSET) && face_x < 0) {
        ox = -ox;
    }
    *out_x = ax + ox;
    *out_y = ay + oy;
}

static void pbb2d_follow_attach(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    pbb2d_fp nx;
    pbb2d_fp ny;

    nx = p->x;
    ny = p->y;
    pbb2d_get_attach_position(ctx, p, &nx, &ny);
    p->x = nx;
    p->y = ny;
    p->base_x = nx;
    p->base_y = ny;
}

static void pbb2d_update_linear(PBB2D_Projectile *p)
{
    p->x += p->vx;
    p->y += p->vy;
    p->base_x = p->x;
    p->base_y = p->y;
}

static void pbb2d_update_accel(PBB2D_Projectile *p)
{
    p->vx += p->ax;
    p->vy += p->ay;
    pbb2d_vec_limit_approx(&p->vx, &p->vy, p->max_speed);
    p->x += p->vx;
    p->y += p->vy;
    p->base_x = p->x;
    p->base_y = p->y;
}

static void pbb2d_update_gravity(PBB2D_Projectile *p)
{
    p->vx += p->ax;
    p->vy += p->ay;
    p->vy += p->gravity;
    if (p->friction > 0) {
        p->vx = pbb2d_fp_mul(p->vx, p->friction);
        p->vy = pbb2d_fp_mul(p->vy, p->friction);
    }
    pbb2d_vec_limit_approx(&p->vx, &p->vy, p->max_speed);
    p->x += p->vx;
    p->y += p->vy;
    p->base_x = p->x;
    p->base_y = p->y;
}

static void pbb2d_update_sine(PBB2D_Projectile *p)
{
    pbb2d_fp wave;
    pbb2d_fp offset;

    p->base_x += p->vx;
    p->base_y += p->vy;
    p->phase = (p->phase + p->wave_speed) & 255;
    wave = pbb2d_sin_u8(p->phase);
    offset = pbb2d_fp_mul(wave, p->wave_amp);
    p->x = p->base_x + pbb2d_fp_mul(offset, p->wave_nx);
    p->y = p->base_y + pbb2d_fp_mul(offset, p->wave_ny);
}

static void pbb2d_update_homing(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    pbb2d_fp tx;
    pbb2d_fp ty;
    pbb2d_fp desired_x;
    pbb2d_fp desired_y;
    int found;
    int target_id;

    found = 0;
    tx = 0;
    ty = 0;
    if (p->target_id != PBB2D_NO_ID && ctx->hooks.get_target_pos != 0) {
        found = ctx->hooks.get_target_pos(ctx->hooks.user, p->target_id, &tx, &ty);
    }
    if (!found && ctx->hooks.find_target != 0) {
        target_id = PBB2D_NO_ID;
        found = ctx->hooks.find_target(ctx->hooks.user, p->owner_id, p->team, p->x, p->y, p->homing_range, &target_id);
        if (found) {
            p->target_id = target_id;
            found = ctx->hooks.get_target_pos != 0;
            if (found) {
                found = ctx->hooks.get_target_pos(ctx->hooks.user, p->target_id, &tx, &ty);
            }
        }
    }
    if (found) {
        pbb2d_vec_set_len_approx(tx - p->x, ty - p->y, p->speed, &desired_x, &desired_y);
        if (p->turn_rate <= 1) {
            p->vx = desired_x;
            p->vy = desired_y;
        } else {
            p->vx += (desired_x - p->vx) / p->turn_rate;
            p->vy += (desired_y - p->vy) / p->turn_rate;
            pbb2d_vec_limit_approx(&p->vx, &p->vy, p->max_speed);
        }
    }
    p->x += p->vx;
    p->y += p->vy;
    p->base_x = p->x;
    p->base_y = p->y;
}

static void pbb2d_update_orbit(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp nx;
    pbb2d_fp ny;

    ax = p->base_x;
    ay = p->base_y;
    if (p->attach_mode != PBB2D_ATTACH_NONE) {
        pbb2d_get_attach_position(ctx, p, &ax, &ay);
    }
    p->phase = (p->phase + p->angular_speed) & 255;
    nx = pbb2d_fp_mul(pbb2d_cos_u8(p->phase), p->orbit_radius);
    ny = pbb2d_fp_mul(pbb2d_sin_u8(p->phase), p->orbit_radius);
    p->base_x = ax;
    p->base_y = ay;
    p->x = ax + nx;
    p->y = ay + ny;
}

static void pbb2d_update_boomerang(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp dx;
    pbb2d_fp dy;
    pbb2d_fp len;
    int face_x;
    int face_y;
    int ok;

    if (p->mode == 0) {
        p->x += p->vx;
        p->y += p->vy;
        p->distance_accum += pbb2d_vec_len_approx(p->vx, p->vy);
        if (p->max_distance > 0 && p->distance_accum >= p->max_distance) {
            p->mode = 1;
        }
    } else {
        ax = p->spawn_x;
        ay = p->spawn_y;
        face_x = 1;
        face_y = 0;
        ok = 0;
        if (p->owner_id != PBB2D_NO_ID) {
            ok = pbb2d_get_anchor(ctx, p->owner_id, p->socket_id, &ax, &ay, &face_x, &face_y);
        }
        if (!ok) {
            ax = p->spawn_x;
            ay = p->spawn_y;
        }
        dx = ax - p->x;
        dy = ay - p->y;
        len = pbb2d_vec_len_approx(dx, dy);
        if (len <= p->catch_radius) {
            pbb2d_release(ctx, p, PBB2D_RELEASE_OWNER);
            return;
        }
        if (p->return_speed > 0) {
            pbb2d_vec_set_len_approx(dx, dy, p->return_speed, &p->vx, &p->vy);
        } else {
            pbb2d_vec_set_len_approx(dx, dy, p->speed, &p->vx, &p->vy);
        }
        p->x += p->vx;
        p->y += p->vy;
    }
    p->base_x = p->x;
    p->base_y = p->y;
}

static void pbb2d_apply_motion(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    if (p->move_type == PBB2D_MOVE_ATTACHED) {
        pbb2d_follow_attach(ctx, p);
        return;
    }
    if (p->move_type != PBB2D_MOVE_ORBIT && p->attach_mode != PBB2D_ATTACH_NONE && p->attach_timer > 0) {
        pbb2d_follow_attach(ctx, p);
        p->attach_timer--;
        if (p->attach_timer == 0) {
            p->attach_mode = PBB2D_ATTACH_NONE;
        }
        return;
    }

    if (p->move_type == PBB2D_MOVE_NONE) {
        return;
    } else if (p->move_type == PBB2D_MOVE_LINEAR) {
        pbb2d_update_linear(p);
    } else if (p->move_type == PBB2D_MOVE_ACCEL) {
        pbb2d_update_accel(p);
    } else if (p->move_type == PBB2D_MOVE_GRAVITY) {
        pbb2d_update_gravity(p);
    } else if (p->move_type == PBB2D_MOVE_SINE) {
        pbb2d_update_sine(p);
    } else if (p->move_type == PBB2D_MOVE_HOMING) {
        pbb2d_update_homing(ctx, p);
    } else if (p->move_type == PBB2D_MOVE_ORBIT) {
        pbb2d_update_orbit(ctx, p);
    } else if (p->move_type == PBB2D_MOVE_BOOMERANG) {
        pbb2d_update_boomerang(ctx, p);
    } else if (p->move_type == PBB2D_MOVE_BEAM) {
        if (p->attach_mode != PBB2D_ATTACH_NONE) {
            pbb2d_follow_attach(ctx, p);
        }
    } else if (p->move_type == PBB2D_MOVE_CUSTOM) {
        if (ctx->hooks.custom_motion != 0) {
            ctx->hooks.custom_motion(ctx->hooks.user, p);
        }
    }
}

static void pbb2d_spawn_children(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    int i;
    int count;
    int step;
    int phase;
    pbb2d_fp dx;
    pbb2d_fp dy;
    pbb2d_fp speed;
    PBB2D_Projectile *child;
    PBB2D_SpawnDesc desc;
    const PBB2D_ProjectileDef *def;

    if (p->child_type <= 0 || p->child_count == 0) {
        return;
    }
    def = pbb2d_get_def(ctx, p->child_type);
    if (def == 0) {
        return;
    }
    count = p->child_count;
    if (count < 0) {
        count = -count;
    }
    if (count > PBB2D_MAX_CHILD_SPAWN) {
        count = PBB2D_MAX_CHILD_SPAWN;
    }
    if (count <= 0) {
        return;
    }
    if (p->child_angle_step != 0) {
        step = p->child_angle_step;
    } else {
        step = 256 / count;
    }
    phase = p->phase;
    speed = p->child_speed;
    if (speed == 0) {
        speed = p->speed;
    }
    for (i = 0; i < count; ++i) {
        pbb2d_vec_from_angle_u8(phase, PBB2D_FP_ONE, &dx, &dy);
        pbb2d_spawn_clear(&desc);
        desc.def = *def;
        desc.type_id = p->child_type;
        desc.owner_id = p->owner_id;
        desc.target_id = p->target_id;
        desc.parent_id = p->id;
        desc.socket_id = p->socket_id;
        desc.weapon_slot = p->weapon_slot;
        desc.weapon_id = p->weapon_id;
        desc.has_pos = 1;
        desc.x = p->x;
        desc.y = p->y;
        desc.has_dir = 1;
        desc.dir_x = dx;
        desc.dir_y = dy;
        child = pbb2d_spawn(ctx, &desc);
        if (child != 0 && speed != 0) {
            child->speed = speed;
            pbb2d_vec_set_len_approx(dx, dy, speed, &child->vx, &child->vy);
        }
        phase = (phase + step) & 255;
    }
}

static void pbb2d_transform(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    const PBB2D_ProjectileDef *def;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp vx;
    pbb2d_fp vy;
    int id;
    int owner_id;
    int target_id;
    int parent_id;
    int weapon_slot;
    int weapon_id;
    int spawn_frame;
    int slot_index;
    int active_list_pos;
    int old_type;

    if (p->child_type <= 0) {
        return;
    }
    def = pbb2d_get_def(ctx, p->child_type);
    if (def == 0) {
        return;
    }
    x = p->x;
    y = p->y;
    vx = p->vx;
    vy = p->vy;
    id = p->id;
    owner_id = p->owner_id;
    target_id = p->target_id;
    parent_id = p->parent_id;
    weapon_slot = p->weapon_slot;
    weapon_id = p->weapon_id;
    spawn_frame = p->spawn_frame;
    slot_index = p->slot_index;
    active_list_pos = p->active_list_pos;
    old_type = p->type_id;
    pbb2d_memzero(p, sizeof(PBB2D_Projectile));
    p->slot_index = slot_index;
    p->active_list_pos = active_list_pos;
    p->active = 1;
    p->id = id;
    p->owner_id = owner_id;
    p->target_id = target_id;
    p->parent_id = parent_id;
    p->weapon_slot = weapon_slot;
    p->weapon_id = weapon_id;
    p->spawn_frame = spawn_frame;
    pbb2d_apply_def(p, def);
    p->x = x;
    p->y = y;
    p->prev_x = x;
    p->prev_y = y;
    p->base_x = x;
    p->base_y = y;
    p->spawn_x = x;
    p->spawn_y = y;
    if (p->speed != 0) {
        pbb2d_vec_set_len_approx(vx, vy, p->speed, &p->vx, &p->vy);
    } else {
        p->vx = vx;
        p->vy = vy;
    }
    ctx->frame_transform_count++;
    pbb2d_type_note_transform(ctx, old_type, p->type_id);
    pbb2d_emit_event(ctx, PBB2D_EVENT_TRANSFORM, p, PBB2D_RELEASE_TRANSFORM, 0, PBB2D_RESPONSE_TRANSFORM, 0, 0);
    pbb2d_touch(ctx);
}

static void pbb2d_explode(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    ctx->frame_explode_count++;
    pbb2d_type_note_explode(ctx, p->type_id);
    if (ctx->hooks.on_explode != 0) {
        ctx->hooks.on_explode(ctx->hooks.user, p, p->x, p->y, p->radius);
    }
    pbb2d_emit_event(ctx, PBB2D_EVENT_EXPLODE, p, PBB2D_RELEASE_NONE, 0, PBB2D_RESPONSE_EXPLODE, 0, 0);
}

static void pbb2d_bounce(PBB2D_Context *ctx, PBB2D_Projectile *p, pbb2d_fp normal_x, pbb2d_fp normal_y)
{
    pbb2d_reflect_velocity(p->vx, p->vy, normal_x, normal_y, p->bounce_damping, &p->vx, &p->vy);
    ctx->frame_bounce_count++;
    pbb2d_type_note_bounce(ctx, p->type_id);
    pbb2d_emit_event(ctx, PBB2D_EVENT_BOUNCE, p, PBB2D_RELEASE_NONE, 0, PBB2D_RESPONSE_BOUNCE, normal_x, normal_y);
}

static void pbb2d_handle_world(PBB2D_Context *ctx, PBB2D_Projectile *p, const PBB2D_WorldHit *hit)
{
    int response;

    if (!p->active) {
        return;
    }
    ctx->frame_world_hit_count++;
    pbb2d_type_note_world_hit(ctx, p->type_id);
    if (ctx->hooks.on_world_hit != 0) {
        ctx->hooks.on_world_hit(ctx->hooks.user, p, hit);
    }
    response = p->on_world;
    pbb2d_emit_event(ctx, PBB2D_EVENT_WORLD_HIT, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_WORLD, response, hit->normal_x, hit->normal_y);
    if (response == PBB2D_RESPONSE_IGNORE || response == PBB2D_RESPONSE_KEEP || response == PBB2D_RESPONSE_PIERCE) {
        return;
    }
    if (response == PBB2D_RESPONSE_DESTROY) {
        pbb2d_release(ctx, p, PBB2D_RELEASE_WORLD);
    } else if (response == PBB2D_RESPONSE_BOUNCE) {
        if (p->bounce_left == 0) {
            pbb2d_release(ctx, p, PBB2D_RELEASE_WORLD);
        } else {
            if (p->bounce_left > 0) {
                p->bounce_left--;
            }
            p->x = p->prev_x;
            p->y = p->prev_y;
            pbb2d_bounce(ctx, p, hit->normal_x, hit->normal_y);
        }
    } else if (response == PBB2D_RESPONSE_STICK) {
        p->vx = 0;
        p->vy = 0;
        p->move_type = PBB2D_MOVE_NONE;
        p->x = p->prev_x;
        p->y = p->prev_y;
    } else if (response == PBB2D_RESPONSE_EXPLODE) {
        pbb2d_explode(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_WORLD);
    } else if (response == PBB2D_RESPONSE_SPLIT) {
        ctx->frame_split_count++;
        pbb2d_type_note_split(ctx, p->type_id);
        pbb2d_emit_event(ctx, PBB2D_EVENT_SPLIT, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_WORLD, response, 0, 0);
        pbb2d_spawn_children(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_WORLD);
    } else if (response == PBB2D_RESPONSE_RETURN) {
        p->mode = 1;
        p->x = p->prev_x;
        p->y = p->prev_y;
    } else if (response == PBB2D_RESPONSE_TRANSFORM) {
        pbb2d_transform(ctx, p);
    } else if (response == PBB2D_RESPONSE_CUSTOM) {
        if (ctx->hooks.custom_response != 0) {
            ctx->hooks.custom_response(ctx->hooks.user, p, PBB2D_HITKIND_WORLD, hit);
        }
    }
}

static void pbb2d_apply_effect(PBB2D_Context *ctx, PBB2D_Projectile *p, const PBB2D_ObjectHit *hit)
{
    PBB2D_Effect effect;

    if (ctx->hooks.apply_effect == 0) {
        return;
    }
    pbb2d_memzero(&effect, sizeof(PBB2D_Effect));
    effect.projectile_id = p->id;
    effect.projectile_type = p->type_id;
    effect.owner_id = p->owner_id;
    effect.target_id = hit->object_id;
    effect.damage = p->damage;
    effect.element = p->element;
    effect.x = hit->x;
    effect.y = hit->y;
    effect.knock_x = p->vx;
    effect.knock_y = p->vy;
    ctx->hooks.apply_effect(ctx->hooks.user, p, hit, &effect);
}

static void pbb2d_handle_object(PBB2D_Context *ctx, PBB2D_Projectile *p, const PBB2D_ObjectHit *hit)
{
    int response;

    if (!p->active) {
        return;
    }
    pbb2d_memory_add(p, hit->object_id);
    pbb2d_apply_effect(ctx, p, hit);
    ctx->frame_object_hit_count++;
    pbb2d_type_note_object_hit(ctx, p->type_id);
    if (ctx->hooks.on_object_hit != 0) {
        ctx->hooks.on_object_hit(ctx->hooks.user, p, hit);
    }
    response = p->on_object;
    pbb2d_emit_event(ctx, PBB2D_EVENT_OBJECT_HIT, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_OBJECT, response, hit->normal_x, hit->normal_y);
    if (response == PBB2D_RESPONSE_IGNORE || response == PBB2D_RESPONSE_KEEP) {
        return;
    }
    if (response == PBB2D_RESPONSE_DESTROY) {
        pbb2d_release(ctx, p, PBB2D_RELEASE_OBJECT);
    } else if (response == PBB2D_RESPONSE_BOUNCE) {
        if (p->bounce_left == 0) {
            pbb2d_release(ctx, p, PBB2D_RELEASE_OBJECT);
        } else {
            if (p->bounce_left > 0) {
                p->bounce_left--;
            }
            pbb2d_bounce(ctx, p, hit->normal_x, hit->normal_y);
        }
    } else if (response == PBB2D_RESPONSE_PIERCE) {
        ctx->frame_pierce_count++;
        pbb2d_type_note_pierce(ctx, p->type_id);
        pbb2d_emit_event(ctx, PBB2D_EVENT_PIERCE, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_OBJECT, response, hit->normal_x, hit->normal_y);
        if (p->pierce_left > 0) {
            p->pierce_left--;
            if (p->pierce_left <= 0) {
                pbb2d_release(ctx, p, PBB2D_RELEASE_OBJECT);
            }
        }
    } else if (response == PBB2D_RESPONSE_STICK) {
        p->vx = 0;
        p->vy = 0;
        p->attach_mode = PBB2D_ATTACH_HIT_OBJECT;
        p->attach_id = hit->object_id;
        p->offset_x = p->x - hit->x;
        p->offset_y = p->y - hit->y;
        p->move_type = PBB2D_MOVE_ATTACHED;
    } else if (response == PBB2D_RESPONSE_EXPLODE) {
        pbb2d_explode(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_OBJECT);
    } else if (response == PBB2D_RESPONSE_SPLIT) {
        ctx->frame_split_count++;
        pbb2d_type_note_split(ctx, p->type_id);
        pbb2d_emit_event(ctx, PBB2D_EVENT_SPLIT, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_OBJECT, response, 0, 0);
        pbb2d_spawn_children(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_OBJECT);
    } else if (response == PBB2D_RESPONSE_RETURN) {
        p->mode = 1;
    } else if (response == PBB2D_RESPONSE_TRANSFORM) {
        pbb2d_transform(ctx, p);
    } else if (response == PBB2D_RESPONSE_CUSTOM) {
        if (ctx->hooks.custom_response != 0) {
            ctx->hooks.custom_response(ctx->hooks.user, p, PBB2D_HITKIND_OBJECT, hit);
        }
    }
}

static void pbb2d_aabb_at(const PBB2D_Projectile *p, pbb2d_fp x, pbb2d_fp y, PBB2D_BroadphaseAABB *out)
{
    pbb2d_fp hx;
    pbb2d_fp hy;
    pbb2d_fp r;

    if (out == 0) {
        return;
    }
    out->min_x = x;
    out->min_y = y;
    out->max_x = x;
    out->max_y = y;
    if (p == 0) {
        return;
    }
    if (p->shape == PBB2D_SHAPE_CIRCLE) {
        r = p->radius;
        if (r <= 0) {
            r = pbb2d_fp_max(p->w, p->h) >> 1;
        }
        out->min_x = x - r;
        out->min_y = y - r;
        out->max_x = x + r;
        out->max_y = y + r;
    } else if (p->shape != PBB2D_SHAPE_POINT) {
        hx = p->w >> 1;
        hy = p->h >> 1;
        out->min_x = x - hx;
        out->min_y = y - hy;
        out->max_x = x + hx;
        out->max_y = y + hy;
    }
}

static void pbb2d_build_broadphase_query(const PBB2D_Projectile *p, pbb2d_fp from_x, pbb2d_fp from_y, pbb2d_fp to_x, pbb2d_fp to_y, const int *ignore_ids, int ignore_count, PBB2D_BroadphaseQuery *query)
{
    PBB2D_BroadphaseAABB a;
    PBB2D_BroadphaseAABB b;

    if (query == 0) {
        return;
    }
    pbb2d_memzero(query, sizeof(PBB2D_BroadphaseQuery));
    if (p != 0) {
        query->projectile_id = p->id;
        query->projectile_type = p->type_id;
        query->owner_id = p->owner_id;
        query->team = p->team;
        query->team_mask = p->team_mask;
        query->layer_mask = p->layer_mask;
        query->category_bits = p->collision_category;
        query->mask_bits = p->collision_mask;
        query->tag_mask = p->tag_mask;
        query->world_mask = p->world_mask;
        query->hit_mask = p->hit_mask;
        query->user_i0 = p->user_i[0];
        query->user_i1 = p->user_i[1];
    }
    query->from_x = from_x;
    query->from_y = from_y;
    query->to_x = to_x;
    query->to_y = to_y;
    query->ignore_ids = ignore_ids;
    query->ignore_count = ignore_count;
    pbb2d_aabb_at(p, from_x, from_y, &a);
    pbb2d_aabb_at(p, to_x, to_y, &b);
    query->swept_aabb.min_x = pbb2d_fp_min(a.min_x, b.min_x);
    query->swept_aabb.min_y = pbb2d_fp_min(a.min_y, b.min_y);
    query->swept_aabb.max_x = pbb2d_fp_max(a.max_x, b.max_x);
    query->swept_aabb.max_y = pbb2d_fp_max(a.max_y, b.max_y);
}

static void *pbb2d_broadphase_user(PBB2D_Context *ctx)
{
    if (ctx == 0) {
        return 0;
    }
    if (ctx->hooks.broadphase.user != 0) {
        return ctx->hooks.broadphase.user;
    }
    return ctx->hooks.user;
}

static void pbb2d_broadphase_to_world_hit(const PBB2D_BroadphaseHit *src, PBB2D_WorldHit *dst)
{
    if (dst == 0) {
        return;
    }
    pbb2d_memzero(dst, sizeof(PBB2D_WorldHit));
    if (src == 0) {
        return;
    }
    dst->material = src->material;
    dst->category_bits = src->category_bits;
    dst->layer_bits = src->layer_bits;
    dst->x = src->x;
    dst->y = src->y;
    dst->normal_x = src->normal_x;
    dst->normal_y = src->normal_y;
}

static void pbb2d_broadphase_to_object_hit(const PBB2D_BroadphaseHit *src, PBB2D_ObjectHit *dst)
{
    if (dst == 0) {
        return;
    }
    pbb2d_memzero(dst, sizeof(PBB2D_ObjectHit));
    if (src == 0) {
        return;
    }
    dst->object_id = src->object_id;
    dst->object_type = src->object_type;
    dst->team = src->team;
    dst->category_bits = src->category_bits;
    dst->layer_bits = src->layer_bits;
    dst->tag_mask = src->tag_mask;
    dst->x = src->x;
    dst->y = src->y;
    dst->normal_x = src->normal_x;
    dst->normal_y = src->normal_y;
}

static void pbb2d_check_world(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    PBB2D_WorldHit hit;
    int did_hit;

    if (!(p->flags & PBB2D_FLAG_HIT_WORLD)) {
        return;
    }
    if (ctx->hooks.broadphase.trace_world != 0) {
        PBB2D_BroadphaseQuery query;
        PBB2D_BroadphaseHit broad_hit;
        pbb2d_build_broadphase_query(p, p->prev_x, p->prev_y, p->x, p->y, 0, 0, &query);
        pbb2d_memzero(&broad_hit, sizeof(PBB2D_BroadphaseHit));
        ctx->frame_world_trace_count++;
        did_hit = ctx->hooks.broadphase.trace_world(pbb2d_broadphase_user(ctx), p, &query, &broad_hit);
        if (did_hit) {
            pbb2d_broadphase_to_world_hit(&broad_hit, &hit);
            pbb2d_handle_world(ctx, p, &hit);
        }
        return;
    }
    if (ctx->hooks.trace_world == 0) {
        return;
    }
    pbb2d_memzero(&hit, sizeof(PBB2D_WorldHit));
    ctx->frame_world_trace_count++;
    did_hit = ctx->hooks.trace_world(ctx->hooks.user, p, p->prev_x, p->prev_y, p->x, p->y, &hit);
    if (did_hit) {
        pbb2d_handle_world(ctx, p, &hit);
    }
}

static void pbb2d_check_objects(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    int steps;
    int ignore_ids[PBB2D_MAX_HIT_MEMORY + 1];
    int ignore_count;
    int did_hit;
    PBB2D_ObjectHit hit;

    if (!(p->flags & PBB2D_FLAG_HIT_OBJECTS)) {
        return;
    }
    if (ctx->hooks.broadphase.query_object == 0 && ctx->hooks.query_object == 0) {
        return;
    }
    steps = 0;
    while (p->active && steps < PBB2D_MAX_OBJECT_STEPS) {
        ignore_count = pbb2d_build_ignore(p, ignore_ids);
        pbb2d_memzero(&hit, sizeof(PBB2D_ObjectHit));
        ctx->frame_object_query_count++;
        if (ctx->hooks.broadphase.query_object != 0) {
            PBB2D_BroadphaseQuery query;
            PBB2D_BroadphaseHit broad_hit;
            pbb2d_build_broadphase_query(p, p->prev_x, p->prev_y, p->x, p->y, ignore_ids, ignore_count, &query);
            pbb2d_memzero(&broad_hit, sizeof(PBB2D_BroadphaseHit));
            did_hit = ctx->hooks.broadphase.query_object(pbb2d_broadphase_user(ctx), p, &query, &broad_hit);
            if (did_hit) {
                pbb2d_broadphase_to_object_hit(&broad_hit, &hit);
            }
        } else {
            did_hit = ctx->hooks.query_object(ctx->hooks.user, p, ignore_ids, ignore_count, &hit);
        }
        if (!did_hit) {
            break;
        }
        if (hit.object_id == PBB2D_NO_ID) {
            break;
        }
        if (pbb2d_memory_has(p, hit.object_id)) {
            break;
        }
        pbb2d_handle_object(ctx, p, &hit);
        steps++;
    }
}

static void pbb2d_handle_life_end(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    int response;

    if (!p->active) {
        return;
    }
    ctx->frame_expired_count++;
    pbb2d_type_note_expired(ctx, p->type_id);
    response = p->on_life;
    pbb2d_emit_event(ctx, PBB2D_EVENT_EXPIRE, p, PBB2D_RELEASE_LIFE, PBB2D_HITKIND_LIFE, response, 0, 0);
    if (response == PBB2D_RESPONSE_IGNORE || response == PBB2D_RESPONSE_KEEP) {
        return;
    }
    if (response == PBB2D_RESPONSE_DESTROY || response == PBB2D_RESPONSE_PIERCE || response == PBB2D_RESPONSE_BOUNCE || response == PBB2D_RESPONSE_STICK) {
        pbb2d_release(ctx, p, PBB2D_RELEASE_LIFE);
    } else if (response == PBB2D_RESPONSE_EXPLODE) {
        pbb2d_explode(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_LIFE);
    } else if (response == PBB2D_RESPONSE_SPLIT) {
        ctx->frame_split_count++;
        pbb2d_type_note_split(ctx, p->type_id);
        pbb2d_emit_event(ctx, PBB2D_EVENT_SPLIT, p, PBB2D_RELEASE_NONE, PBB2D_HITKIND_LIFE, response, 0, 0);
        pbb2d_spawn_children(ctx, p);
        pbb2d_release(ctx, p, PBB2D_RELEASE_LIFE);
    } else if (response == PBB2D_RESPONSE_RETURN) {
        p->mode = 1;
        p->age = 0;
    } else if (response == PBB2D_RESPONSE_TRANSFORM) {
        pbb2d_transform(ctx, p);
    } else if (response == PBB2D_RESPONSE_CUSTOM) {
        if (ctx->hooks.custom_response != 0) {
            ctx->hooks.custom_response(ctx->hooks.user, p, PBB2D_HITKIND_LIFE, 0);
        }
    }
}

void pbb2d_update_one(PBB2D_Context *ctx, PBB2D_Projectile *p)
{
    int can_damage;

    if (ctx == 0 || p == 0) {
        return;
    }
    if (!p->active) {
        return;
    }
    ctx->frame_updated_count++;
    pbb2d_type_note_updated(ctx, p->type_id);
#if PBB2D_EMIT_UPDATE_EVENTS
    pbb2d_emit_event(ctx, PBB2D_EVENT_UPDATE, p, PBB2D_RELEASE_NONE, 0, 0, 0, 0);
#endif
    p->prev_x = p->x;
    p->prev_y = p->y;

    if (p->warmup > 0) {
        p->warmup--;
        can_damage = (p->flags & PBB2D_FLAG_DAMAGE_ON_WARM) != 0;
    } else {
        can_damage = 1;
    }

    pbb2d_apply_motion(ctx, p);
    if (!p->active) {
        return;
    }

    if (can_damage) {
        pbb2d_check_world(ctx, p);
        if (p->active) {
            pbb2d_check_objects(ctx, p);
        }
    }

    if (!p->active) {
        return;
    }
    p->age++;
    if (p->life >= 0 && p->age >= p->life) {
        pbb2d_handle_life_end(ctx, p);
    }
}

void pbb2d_update(PBB2D_Context *ctx)
{
    int i;
    int index;
    int snapshot_count;
    PBB2D_Projectile *p;

    if (ctx == 0) {
        return;
    }
    pbb2d_reset_frame_stats(ctx);
    ctx->frame++;
    if (ctx->frame <= 0) {
        ctx->frame = 1;
    }
#if PBB2D_USE_ACTIVE_LIST
    snapshot_count = ctx->active_count;
    if (snapshot_count > PBB2D_MAX_PROJECTILES) {
        snapshot_count = PBB2D_MAX_PROJECTILES;
    }
    for (i = 0; i < snapshot_count; ++i) {
        ctx->update_indices[i] = ctx->active_indices[i];
    }
    for (i = 0; i < snapshot_count; ++i) {
        index = ctx->update_indices[i];
        if (index >= 0 && index < PBB2D_MAX_PROJECTILES) {
            p = &ctx->items[index];
            if (p->active) {
#if PBB2D_SKIP_NEWBORNS_THIS_FRAME
                if (p->spawn_frame == ctx->frame) {
                    continue;
                }
#endif
                pbb2d_update_one(ctx, p);
            }
        }
    }
#else
    index = 0;
    snapshot_count = 0;
    p = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        if (ctx->items[i].active) {
#if PBB2D_SKIP_NEWBORNS_THIS_FRAME
            if (ctx->items[i].spawn_frame == ctx->frame) {
                continue;
            }
#endif
            pbb2d_update_one(ctx, &ctx->items[i]);
        }
    }
    (void)index;
    (void)snapshot_count;
    (void)p;
#endif
}
