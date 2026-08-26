#ifndef CPCWALLSLIDEANDJUMP89_H
#define CPCWALLSLIDEANDJUMP89_H

/*
   CpCwallslideandjump89
   C89, Q16.16, no-heap wallslide + walljump macro-mechanic.

   v0.2 provider architecture:
   - collision provider: ground contact
   - wall provider: left/right wall contact
   - input provider: hold/press alias queries
   - movement provider: velocity/facing/wallslide-state writes and reads

   Every provider is optional and independently declinable. If a provider
   declines an operation, the module falls back to the legacy callback or
   the cpcwsj89_actor snapshot. This preserves the v0.1 API and allows hosts
   to migrate one subsystem at a time.

   PinkRoseLittlePixel2DEngine vendors and builds this module, but the stock DDSL2 MMX teaching
   script deliberately does not call it.
*/

#ifdef __cplusplus
extern "C" {
#endif

typedef long cpcwsj89_fixed;

#define CPCWSJ89_FX_ONE 65536L
#define CPCWSJ89_FX_FROM_INT(v) ((cpcwsj89_fixed)((v) * CPCWSJ89_FX_ONE))

#define CPCWSJ89_DEFAULT_WALL_SLIDE_SPEED 104858L
#define CPCWSJ89_DEFAULT_WALL_JUMP_X      268698L
#define CPCWSJ89_DEFAULT_WALL_JUMP_Y     (-491520L)

#define CPCWSJ89_RESULT_NONE     0
#define CPCWSJ89_RESULT_SLIDING  1
#define CPCWSJ89_RESULT_JUMPED   2

/* Query providers use tri-state return values. */
#define CPCWSJ89_PROVIDER_DECLINE (-1)
#define CPCWSJ89_PROVIDER_FALSE    0
#define CPCWSJ89_PROVIDER_TRUE     1

/* Mutation/read providers return HANDLED or DECLINE. */
#define CPCWSJ89_PROVIDER_NOT_HANDLED 0
#define CPCWSJ89_PROVIDER_HANDLED     1

typedef struct cpcwsj89_profile {
    int enable_wallslide;
    int enable_walljump;
    cpcwsj89_fixed wall_slide_speed;
    cpcwsj89_fixed wall_jump_x;
    cpcwsj89_fixed wall_jump_y;
} cpcwsj89_profile;

typedef struct cpcwsj89_actor {
    cpcwsj89_fixed x;
    cpcwsj89_fixed y;
    cpcwsj89_fixed w;
    cpcwsj89_fixed h;
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;
    int facing;
    int on_ground;
    int wall_left;
    int wall_right;
    int is_wallsliding;
} cpcwsj89_actor;

/* v0.1 legacy callback types, kept source-compatible. */
typedef int (*cpcwsj89_probe_fn)(void *user, const cpcwsj89_actor *actor);
typedef int (*cpcwsj89_key_fn)(void *user, const char *key_or_alias);

/* Provider query function types. Return TRUE/FALSE/DECLINE. */
typedef int (*cpcwsj89_collision_ground_fn)(void *user,
                                             const cpcwsj89_actor *actor);
typedef int (*cpcwsj89_wall_query_fn)(void *user,
                                       const cpcwsj89_actor *actor);
typedef int (*cpcwsj89_input_query_fn)(void *user,
                                        const char *key_or_alias);

/* Movement provider functions return HANDLED or NOT_HANDLED. */
typedef int (*cpcwsj89_movement_read_velocity_fn)(
    void *user,
    const cpcwsj89_actor *actor,
    cpcwsj89_fixed *out_vx,
    cpcwsj89_fixed *out_vy);

typedef int (*cpcwsj89_movement_write_velocity_fn)(
    void *user,
    cpcwsj89_actor *actor,
    cpcwsj89_fixed vx,
    cpcwsj89_fixed vy);

typedef int (*cpcwsj89_movement_write_facing_fn)(
    void *user,
    cpcwsj89_actor *actor,
    int facing);

typedef int (*cpcwsj89_movement_write_wallslide_fn)(
    void *user,
    cpcwsj89_actor *actor,
    int is_wallsliding);

typedef struct cpcwsj89_collision_provider {
    void *user;
    cpcwsj89_collision_ground_fn query_ground;
} cpcwsj89_collision_provider;

typedef struct cpcwsj89_wall_provider {
    void *user;
    cpcwsj89_wall_query_fn query_left_wall;
    cpcwsj89_wall_query_fn query_right_wall;
} cpcwsj89_wall_provider;

typedef struct cpcwsj89_input_provider {
    void *user;
    cpcwsj89_input_query_fn query_hold_alias;
    cpcwsj89_input_query_fn query_press_alias;
} cpcwsj89_input_provider;

typedef struct cpcwsj89_movement_provider {
    void *user;
    cpcwsj89_movement_read_velocity_fn read_velocity;
    cpcwsj89_movement_write_velocity_fn write_velocity;
    cpcwsj89_movement_write_facing_fn write_facing;
    cpcwsj89_movement_write_wallslide_fn write_wallslide_state;
} cpcwsj89_movement_provider;

typedef struct cpcwsj89_context {
    /* v0.1 shared fallback user and callbacks. */
    void *user;
    cpcwsj89_profile profile;
    cpcwsj89_probe_fn probe_floor;
    cpcwsj89_probe_fn probe_left_wall;
    cpcwsj89_probe_fn probe_right_wall;
    cpcwsj89_key_fn key_hold_alias;
    cpcwsj89_key_fn key_press_alias;
    const char *walkleft_alias;
    const char *walkright_alias;
    const char *jump_alias;

    /* v0.2 optional providers. */
    cpcwsj89_collision_provider collision;
    cpcwsj89_wall_provider walls;
    cpcwsj89_input_provider input;
    cpcwsj89_movement_provider movement;
} cpcwsj89_context;

void cpcwsj89_profile_defaults(cpcwsj89_profile *profile);
void cpcwsj89_context_defaults(cpcwsj89_context *context);
void cpcwsj89_actor_defaults(cpcwsj89_actor *actor);

void cpcwsj89_collision_provider_defaults(cpcwsj89_collision_provider *provider);
void cpcwsj89_wall_provider_defaults(cpcwsj89_wall_provider *provider);
void cpcwsj89_input_provider_defaults(cpcwsj89_input_provider *provider);
void cpcwsj89_movement_provider_defaults(cpcwsj89_movement_provider *provider);

void cpcwsj89_set_collision_provider(cpcwsj89_context *context,
                                     const cpcwsj89_collision_provider *provider);
void cpcwsj89_set_wall_provider(cpcwsj89_context *context,
                                const cpcwsj89_wall_provider *provider);
void cpcwsj89_set_input_provider(cpcwsj89_context *context,
                                 const cpcwsj89_input_provider *provider);
void cpcwsj89_set_movement_provider(cpcwsj89_context *context,
                                    const cpcwsj89_movement_provider *provider);

void cpcwsj89_refresh_sensors(const cpcwsj89_context *context,
                              cpcwsj89_actor *actor);
void cpcwsj89_reset_wallslide(cpcwsj89_actor *actor);
int cpcwsj89_is_wallslide_candidate(const cpcwsj89_context *context,
                                    const cpcwsj89_actor *actor);

int cpcwsj89_apply_wallslide(const cpcwsj89_context *context,
                             cpcwsj89_actor *actor);
int cpcwsj89_apply_walljump(const cpcwsj89_context *context,
                            cpcwsj89_actor *actor);
int cpcwsj89_step(const cpcwsj89_context *context,
                  cpcwsj89_actor *actor);

#ifdef __cplusplus
}
#endif

#endif
