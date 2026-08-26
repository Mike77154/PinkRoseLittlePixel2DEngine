#include "cpcwallslideandjump89.h"

static int cpcwsj89_bool(int value)
{
    return value ? 1 : 0;
}

static int cpcwsj89_provider_query_result(int value)
{
    if (value < 0) return CPCWSJ89_PROVIDER_DECLINE;
    return value ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
}

static int cpcwsj89_query_ground(const cpcwsj89_context *context,
                                 const cpcwsj89_actor *actor)
{
    int r;
    if (context == 0 || actor == 0) return 0;

    if (context->collision.query_ground != 0) {
        r = cpcwsj89_provider_query_result(
            context->collision.query_ground(context->collision.user, actor));
        if (r != CPCWSJ89_PROVIDER_DECLINE) return r;
    }
    if (context->probe_floor != 0)
        return cpcwsj89_bool(context->probe_floor(context->user, actor));
    return cpcwsj89_bool(actor->on_ground);
}

static int cpcwsj89_query_left_wall(const cpcwsj89_context *context,
                                    const cpcwsj89_actor *actor)
{
    int r;
    if (context == 0 || actor == 0) return 0;

    if (context->walls.query_left_wall != 0) {
        r = cpcwsj89_provider_query_result(
            context->walls.query_left_wall(context->walls.user, actor));
        if (r != CPCWSJ89_PROVIDER_DECLINE) return r;
    }
    if (context->probe_left_wall != 0)
        return cpcwsj89_bool(context->probe_left_wall(context->user, actor));
    return cpcwsj89_bool(actor->wall_left);
}

static int cpcwsj89_query_right_wall(const cpcwsj89_context *context,
                                     const cpcwsj89_actor *actor)
{
    int r;
    if (context == 0 || actor == 0) return 0;

    if (context->walls.query_right_wall != 0) {
        r = cpcwsj89_provider_query_result(
            context->walls.query_right_wall(context->walls.user, actor));
        if (r != CPCWSJ89_PROVIDER_DECLINE) return r;
    }
    if (context->probe_right_wall != 0)
        return cpcwsj89_bool(context->probe_right_wall(context->user, actor));
    return cpcwsj89_bool(actor->wall_right);
}

static int cpcwsj89_query_input(const cpcwsj89_context *context,
                                int pressed,
                                const char *alias)
{
    int r;
    cpcwsj89_input_query_fn fn;
    cpcwsj89_key_fn legacy;

    if (context == 0 || alias == 0) return 0;
    fn = pressed ? context->input.query_press_alias
                 : context->input.query_hold_alias;
    legacy = pressed ? context->key_press_alias
                     : context->key_hold_alias;

    if (fn != 0) {
        r = cpcwsj89_provider_query_result(fn(context->input.user, alias));
        if (r != CPCWSJ89_PROVIDER_DECLINE) return r;
    }
    if (legacy != 0) return cpcwsj89_bool(legacy(context->user, alias));
    return 0;
}

static void cpcwsj89_read_velocity(const cpcwsj89_context *context,
                                   const cpcwsj89_actor *actor,
                                   cpcwsj89_fixed *out_vx,
                                   cpcwsj89_fixed *out_vy)
{
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;
    int handled;

    if (out_vx == 0 || out_vy == 0) return;
    vx = actor != 0 ? actor->vx : 0L;
    vy = actor != 0 ? actor->vy : 0L;

    if (context != 0 && actor != 0 && context->movement.read_velocity != 0) {
        handled = context->movement.read_velocity(context->movement.user,
                                                  actor,
                                                  &vx,
                                                  &vy);
        if (!handled) {
            vx = actor->vx;
            vy = actor->vy;
        }
    }
    *out_vx = vx;
    *out_vy = vy;
}

static void cpcwsj89_write_velocity(const cpcwsj89_context *context,
                                    cpcwsj89_actor *actor,
                                    cpcwsj89_fixed vx,
                                    cpcwsj89_fixed vy)
{
    int handled;
    if (actor == 0) return;
    handled = 0;
    if (context != 0 && context->movement.write_velocity != 0)
        handled = context->movement.write_velocity(context->movement.user,
                                                   actor,
                                                   vx,
                                                   vy);
    if (!handled) {
        actor->vx = vx;
        actor->vy = vy;
    } else {
        /* Keep the actor snapshot coherent even when the provider owns motion. */
        actor->vx = vx;
        actor->vy = vy;
    }
}

static void cpcwsj89_write_facing(const cpcwsj89_context *context,
                                  cpcwsj89_actor *actor,
                                  int facing)
{
    int handled;
    if (actor == 0) return;
    handled = 0;
    if (context != 0 && context->movement.write_facing != 0)
        handled = context->movement.write_facing(context->movement.user,
                                                 actor,
                                                 facing);
    if (!handled) actor->facing = facing;
    else actor->facing = facing;
}

static void cpcwsj89_write_wallslide_state(const cpcwsj89_context *context,
                                           cpcwsj89_actor *actor,
                                           int is_wallsliding)
{
    int handled;
    int value;
    if (actor == 0) return;
    value = is_wallsliding ? 1 : 0;
    handled = 0;
    if (context != 0 && context->movement.write_wallslide_state != 0)
        handled = context->movement.write_wallslide_state(
            context->movement.user,
            actor,
            value);
    if (!handled) actor->is_wallsliding = value;
    else actor->is_wallsliding = value;
}

void cpcwsj89_profile_defaults(cpcwsj89_profile *profile)
{
    if (profile == 0) return;
    profile->enable_wallslide = 1;
    profile->enable_walljump = 1;
    profile->wall_slide_speed = CPCWSJ89_DEFAULT_WALL_SLIDE_SPEED;
    profile->wall_jump_x = CPCWSJ89_DEFAULT_WALL_JUMP_X;
    profile->wall_jump_y = CPCWSJ89_DEFAULT_WALL_JUMP_Y;
}

void cpcwsj89_collision_provider_defaults(cpcwsj89_collision_provider *provider)
{
    if (provider == 0) return;
    provider->user = 0;
    provider->query_ground = 0;
}

void cpcwsj89_wall_provider_defaults(cpcwsj89_wall_provider *provider)
{
    if (provider == 0) return;
    provider->user = 0;
    provider->query_left_wall = 0;
    provider->query_right_wall = 0;
}

void cpcwsj89_input_provider_defaults(cpcwsj89_input_provider *provider)
{
    if (provider == 0) return;
    provider->user = 0;
    provider->query_hold_alias = 0;
    provider->query_press_alias = 0;
}

void cpcwsj89_movement_provider_defaults(cpcwsj89_movement_provider *provider)
{
    if (provider == 0) return;
    provider->user = 0;
    provider->read_velocity = 0;
    provider->write_velocity = 0;
    provider->write_facing = 0;
    provider->write_wallslide_state = 0;
}

void cpcwsj89_context_defaults(cpcwsj89_context *context)
{
    if (context == 0) return;
    context->user = 0;
    cpcwsj89_profile_defaults(&context->profile);
    context->probe_floor = 0;
    context->probe_left_wall = 0;
    context->probe_right_wall = 0;
    context->key_hold_alias = 0;
    context->key_press_alias = 0;
    context->walkleft_alias = "walkleft";
    context->walkright_alias = "walkright";
    context->jump_alias = "jump";
    cpcwsj89_collision_provider_defaults(&context->collision);
    cpcwsj89_wall_provider_defaults(&context->walls);
    cpcwsj89_input_provider_defaults(&context->input);
    cpcwsj89_movement_provider_defaults(&context->movement);
}

void cpcwsj89_actor_defaults(cpcwsj89_actor *actor)
{
    if (actor == 0) return;
    actor->x = 0L;
    actor->y = 0L;
    actor->w = 0L;
    actor->h = 0L;
    actor->vx = 0L;
    actor->vy = 0L;
    actor->facing = 1;
    actor->on_ground = 0;
    actor->wall_left = 0;
    actor->wall_right = 0;
    actor->is_wallsliding = 0;
}

void cpcwsj89_set_collision_provider(cpcwsj89_context *context,
                                     const cpcwsj89_collision_provider *provider)
{
    if (context == 0) return;
    if (provider == 0) cpcwsj89_collision_provider_defaults(&context->collision);
    else context->collision = *provider;
}

void cpcwsj89_set_wall_provider(cpcwsj89_context *context,
                                const cpcwsj89_wall_provider *provider)
{
    if (context == 0) return;
    if (provider == 0) cpcwsj89_wall_provider_defaults(&context->walls);
    else context->walls = *provider;
}

void cpcwsj89_set_input_provider(cpcwsj89_context *context,
                                 const cpcwsj89_input_provider *provider)
{
    if (context == 0) return;
    if (provider == 0) cpcwsj89_input_provider_defaults(&context->input);
    else context->input = *provider;
}

void cpcwsj89_set_movement_provider(cpcwsj89_context *context,
                                    const cpcwsj89_movement_provider *provider)
{
    if (context == 0) return;
    if (provider == 0) cpcwsj89_movement_provider_defaults(&context->movement);
    else context->movement = *provider;
}

void cpcwsj89_refresh_sensors(const cpcwsj89_context *context,
                              cpcwsj89_actor *actor)
{
    if (context == 0 || actor == 0) return;
    actor->on_ground = cpcwsj89_query_ground(context, actor);
    actor->wall_left = cpcwsj89_query_left_wall(context, actor);
    actor->wall_right = cpcwsj89_query_right_wall(context, actor);
}

void cpcwsj89_reset_wallslide(cpcwsj89_actor *actor)
{
    if (actor == 0) return;
    actor->is_wallsliding = 0;
}

int cpcwsj89_is_wallslide_candidate(const cpcwsj89_context *context,
                                    const cpcwsj89_actor *actor)
{
    int hold_left;
    int hold_right;
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;

    if (context == 0 || actor == 0) return 0;
    if (!context->profile.enable_wallslide) return 0;
    if (actor->on_ground) return 0;
    if (!actor->wall_left && !actor->wall_right) return 0;

    cpcwsj89_read_velocity(context, actor, &vx, &vy);
    (void)vx;
    if (vy <= context->profile.wall_slide_speed) return 0;

    hold_left = cpcwsj89_query_input(context, 0, context->walkleft_alias);
    hold_right = cpcwsj89_query_input(context, 0, context->walkright_alias);

    if (actor->wall_left && hold_left) return 1;
    if (actor->wall_right && hold_right) return 1;
    return 0;
}

int cpcwsj89_apply_wallslide(const cpcwsj89_context *context,
                             cpcwsj89_actor *actor)
{
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;

    if (context == 0 || actor == 0) return 0;
    if (!context->profile.enable_wallslide) {
        cpcwsj89_write_wallslide_state(context, actor, 0);
        return 0;
    }

    cpcwsj89_refresh_sensors(context, actor);
    cpcwsj89_write_wallslide_state(
        context,
        actor,
        cpcwsj89_is_wallslide_candidate(context, actor));
    if (!actor->is_wallsliding) return 0;

    cpcwsj89_read_velocity(context, actor, &vx, &vy);
    if (vy > context->profile.wall_slide_speed)
        cpcwsj89_write_velocity(context,
                                actor,
                                vx,
                                context->profile.wall_slide_speed);

    return 1;
}

int cpcwsj89_apply_walljump(const cpcwsj89_context *context,
                            cpcwsj89_actor *actor)
{
    int jump_pressed;
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;

    if (context == 0 || actor == 0) return 0;
    if (!context->profile.enable_walljump) return 0;

    cpcwsj89_refresh_sensors(context, actor);
    jump_pressed = cpcwsj89_query_input(context, 1, context->jump_alias);
    if (!jump_pressed) return 0;
    if (actor->on_ground) return 0;
    if (!actor->is_wallsliding) return 0;

    cpcwsj89_read_velocity(context, actor, &vx, &vy);
    (void)vx;
    (void)vy;

    if (actor->wall_left) {
        cpcwsj89_write_velocity(context,
                                actor,
                                context->profile.wall_jump_x,
                                context->profile.wall_jump_y);
        cpcwsj89_write_facing(context, actor, 1);
    } else if (actor->wall_right) {
        cpcwsj89_write_velocity(context,
                                actor,
                                -context->profile.wall_jump_x,
                                context->profile.wall_jump_y);
        cpcwsj89_write_facing(context, actor, -1);
    } else {
        return 0;
    }

    cpcwsj89_write_wallslide_state(context, actor, 0);
    return 1;
}

int cpcwsj89_step(const cpcwsj89_context *context,
                  cpcwsj89_actor *actor)
{
    int result;

    result = CPCWSJ89_RESULT_NONE;
    if (cpcwsj89_apply_wallslide(context, actor))
        result |= CPCWSJ89_RESULT_SLIDING;
    if (cpcwsj89_apply_walljump(context, actor))
        result |= CPCWSJ89_RESULT_JUMPED;
    return result;
}
