#ifndef PBB2D_CORE_H
#define PBB2D_CORE_H

#include "pbb2d_events.h"
#include "pbb2d_broadphase_adapter.h"

#define PBB2D_NO_ID 0

#define PBB2D_FLAG_ACTIVE          1
#define PBB2D_FLAG_HIT_WORLD       2
#define PBB2D_FLAG_HIT_OBJECTS     4
#define PBB2D_FLAG_ALLOW_OWNER_HIT 8
#define PBB2D_FLAG_DAMAGE_ON_WARM  16
#define PBB2D_FLAG_KEEP_ON_LIFE    32
#define PBB2D_FLAG_FACING_OFFSET   64
#define PBB2D_FLAG_SENSOR          128

#define PBB2D_RELEASE_NONE       0
#define PBB2D_RELEASE_LIFE       1
#define PBB2D_RELEASE_WORLD      2
#define PBB2D_RELEASE_OBJECT     3
#define PBB2D_RELEASE_OWNER      4
#define PBB2D_RELEASE_REQUEST    5
#define PBB2D_RELEASE_TRANSFORM  6
#define PBB2D_RELEASE_KILL       7

/* Collision shape is metadata for hooks and helper functions. The core still
 * delegates broadphase/narrowphase to your engine.
 */
enum PBB2D_Shape {
    PBB2D_SHAPE_POINT = 0,
    PBB2D_SHAPE_CIRCLE,
    PBB2D_SHAPE_AABB,
    PBB2D_SHAPE_CUSTOM
};

enum PBB2D_MoveType {
    PBB2D_MOVE_NONE = 0,
    PBB2D_MOVE_LINEAR,
    PBB2D_MOVE_ACCEL,
    PBB2D_MOVE_GRAVITY,
    PBB2D_MOVE_SINE,
    PBB2D_MOVE_HOMING,
    PBB2D_MOVE_ORBIT,
    PBB2D_MOVE_BOOMERANG,
    PBB2D_MOVE_BEAM,
    PBB2D_MOVE_ATTACHED,
    PBB2D_MOVE_CUSTOM
};

enum PBB2D_Response {
    PBB2D_RESPONSE_IGNORE = 0,
    PBB2D_RESPONSE_KEEP,
    PBB2D_RESPONSE_DESTROY,
    PBB2D_RESPONSE_BOUNCE,
    PBB2D_RESPONSE_PIERCE,
    PBB2D_RESPONSE_STICK,
    PBB2D_RESPONSE_EXPLODE,
    PBB2D_RESPONSE_SPLIT,
    PBB2D_RESPONSE_RETURN,
    PBB2D_RESPONSE_TRANSFORM,
    PBB2D_RESPONSE_CUSTOM
};

enum PBB2D_AttachMode {
    PBB2D_ATTACH_NONE = 0,
    PBB2D_ATTACH_OWNER,
    PBB2D_ATTACH_HIT_OBJECT
};

enum PBB2D_HitKind {
    PBB2D_HITKIND_WORLD = 1,
    PBB2D_HITKIND_OBJECT = 2,
    PBB2D_HITKIND_LIFE = 3
};

enum PBB2D_ValidateCode {
    PBB2D_VALIDATE_OK = 0,
    PBB2D_VALIDATE_NULL_DEF,
    PBB2D_VALIDATE_BAD_MOVE_TYPE,
    PBB2D_VALIDATE_BAD_WORLD_RESPONSE,
    PBB2D_VALIDATE_BAD_OBJECT_RESPONSE,
    PBB2D_VALIDATE_BAD_LIFE_RESPONSE,
    PBB2D_VALIDATE_BAD_ATTACH_MODE,
    PBB2D_VALIDATE_BAD_SIZE,
    PBB2D_VALIDATE_BAD_LIFE,
    PBB2D_VALIDATE_BAD_WARMUP,
    PBB2D_VALIDATE_BAD_CHILD_COUNT,
    PBB2D_VALIDATE_BAD_SHAPE
};

typedef struct PBB2D_Stats {
    int capacity;
    int active_count;
    int peak_active_count;
    int def_count;
    int frame;
    int spawn_cursor;
    int next_id;
    int mutation_serial;
    int failed_spawn_count;
    int rejected_spawn_count;
    int active_list_enabled;
    int active_remove_stable;
    int skip_newborns_enabled;
    int event_count;
    int event_dropped_count;
    int event_min_severity;
    int event_dropped_by_severity_count;

    int total_spawn_count;
    int total_release_count;
    int frame_spawn_count;
    int frame_release_count;
    int frame_failed_spawn_count;
    int frame_rejected_spawn_count;
    int frame_updated_count;
    int frame_world_trace_count;
    int frame_object_query_count;
    int frame_world_hit_count;
    int frame_object_hit_count;
    int frame_expired_count;
    int frame_split_count;
    int frame_bounce_count;
    int frame_pierce_count;
    int frame_explode_count;
    int frame_transform_count;
} PBB2D_Stats;

typedef struct PBB2D_TypeStats {
    int type_id;
    int active_count;
    int total_spawn_count;
    int total_release_count;
    int total_transform_count;
    int frame_spawn_count;
    int frame_release_count;
    int frame_updated_count;
    int frame_world_hit_count;
    int frame_object_hit_count;
    int frame_expired_count;
    int frame_split_count;
    int frame_bounce_count;
    int frame_pierce_count;
    int frame_explode_count;
    int frame_transform_count;
} PBB2D_TypeStats;

typedef struct PBB2D_WorldHit {
    int material;
    int category_bits;
    int layer_bits;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp normal_x;
    pbb2d_fp normal_y;
} PBB2D_WorldHit;

typedef struct PBB2D_ObjectHit {
    int object_id;
    int object_type;
    int team;
    int category_bits;
    int layer_bits;
    int tag_mask;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp normal_x;
    pbb2d_fp normal_y;
} PBB2D_ObjectHit;

typedef struct PBB2D_Effect {
    int projectile_id;
    int projectile_type;
    int owner_id;
    int target_id;
    int damage;
    int element;
    int flags;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp knock_x;
    pbb2d_fp knock_y;
} PBB2D_Effect;

struct PBB2D_Projectile;
typedef struct PBB2D_Projectile PBB2D_Projectile;

typedef struct PBB2D_DrawItem {
    int projectile_id;
    int projectile_type;
    int owner_id;
    int target_id;
    int team;
    int layer_mask;
    int tag_mask;
    int shape;
    int flags;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp prev_x;
    pbb2d_fp prev_y;
    pbb2d_fp vx;
    pbb2d_fp vy;
    pbb2d_fp w;
    pbb2d_fp h;
    pbb2d_fp radius;
    int phase;
} PBB2D_DrawItem;

typedef int (*PBB2D_ForEachFn)(void *user, PBB2D_Projectile *p);
typedef int (*PBB2D_DrawEachFn)(void *user, const PBB2D_DrawItem *item);

typedef struct PBB2D_Hooks {
    void *user;
    PBB2D_BroadphaseAdapter broadphase;

    int (*get_anchor)(void *user, int object_id, int socket_id, pbb2d_fp *x, pbb2d_fp *y, int *face_x, int *face_y);
    int (*get_target_pos)(void *user, int target_id, pbb2d_fp *x, pbb2d_fp *y);
    int (*find_target)(void *user, int owner_id, int team, pbb2d_fp x, pbb2d_fp y, pbb2d_fp range, int *target_id);

    int (*trace_world)(void *user, const PBB2D_Projectile *p, pbb2d_fp from_x, pbb2d_fp from_y, pbb2d_fp to_x, pbb2d_fp to_y, PBB2D_WorldHit *hit);
    int (*query_object)(void *user, const PBB2D_Projectile *p, const int *ignore_ids, int ignore_count, PBB2D_ObjectHit *hit);

    void (*apply_effect)(void *user, const PBB2D_Projectile *p, const PBB2D_ObjectHit *hit, const PBB2D_Effect *effect);
    void (*on_spawn)(void *user, const PBB2D_Projectile *p);
    void (*on_release)(void *user, const PBB2D_Projectile *p, int reason);
    void (*on_world_hit)(void *user, const PBB2D_Projectile *p, const PBB2D_WorldHit *hit);
    void (*on_object_hit)(void *user, const PBB2D_Projectile *p, const PBB2D_ObjectHit *hit);
    void (*on_explode)(void *user, const PBB2D_Projectile *p, pbb2d_fp x, pbb2d_fp y, pbb2d_fp radius);
    void (*on_event)(void *user, const PBB2D_Event *event);

    int (*custom_motion)(void *user, PBB2D_Projectile *p);
    int (*custom_response)(void *user, PBB2D_Projectile *p, int hit_kind, const void *hit_data);
} PBB2D_Hooks;

typedef struct PBB2D_ProjectileDef {
    int used;
    int type_id;
    int move_type;
    int on_world;
    int on_object;
    int on_life;

    int shape;
    int collision_flags;
    int layer_mask;
    int team_mask;
    int collision_category;
    int collision_mask;
    int tag_mask;

    pbb2d_fp w;
    pbb2d_fp h;
    pbb2d_fp speed;
    pbb2d_fp max_speed;
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp gravity;
    pbb2d_fp friction;

    int damage;
    int element;
    int team;
    int hit_mask;
    int world_mask;
    int life;
    int warmup;

    int bounce_count;
    pbb2d_fp bounce_damping;
    int pierce_count;
    int turn_rate;
    pbb2d_fp homing_range;

    pbb2d_fp wave_amp;
    int wave_speed;
    pbb2d_fp wave_nx;
    pbb2d_fp wave_ny;

    pbb2d_fp orbit_radius;
    int angular_speed;

    pbb2d_fp radius;
    pbb2d_fp max_distance;
    pbb2d_fp return_speed;
    pbb2d_fp catch_radius;

    int attach_mode;
    int socket_id;
    pbb2d_fp offset_x;
    pbb2d_fp offset_y;

    int child_type;
    int child_count;
    int child_angle_step;
    pbb2d_fp child_speed;

    int flags;
    int user_i[PBB2D_USER_INT_COUNT];
    pbb2d_fp user_fp[PBB2D_USER_FP_COUNT];
} PBB2D_ProjectileDef;

typedef struct PBB2D_SpawnDesc {
    int type_id;
    int owner_id;
    int target_id;
    int parent_id;
    int socket_id;
    int weapon_slot;
    int weapon_id;
    int has_pos;
    int has_dir;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp dir_x;
    pbb2d_fp dir_y;
    PBB2D_ProjectileDef def;
} PBB2D_SpawnDesc;

struct PBB2D_Projectile {
    int active;
    int id;
    int slot_index;
    int active_list_pos;
    int type_id;
    int state;
    int mode;

    int owner_id;
    int target_id;
    int parent_id;
    int weapon_slot;
    int weapon_id;
    int spawn_frame;

    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp prev_x;
    pbb2d_fp prev_y;
    pbb2d_fp base_x;
    pbb2d_fp base_y;
    pbb2d_fp spawn_x;
    pbb2d_fp spawn_y;

    pbb2d_fp vx;
    pbb2d_fp vy;
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp speed;
    pbb2d_fp max_speed;

    int shape;
    int collision_flags;
    int layer_mask;
    int team_mask;
    int collision_category;
    int collision_mask;
    int tag_mask;
    pbb2d_fp w;
    pbb2d_fp h;
    pbb2d_fp offset_x;
    pbb2d_fp offset_y;

    int damage;
    int element;
    int team;
    int hit_mask;
    int world_mask;

    int life;
    int age;
    int warmup;

    int move_type;
    int on_world;
    int on_object;
    int on_life;

    int bounce_left;
    pbb2d_fp bounce_damping;
    int pierce_left;

    int phase;
    int wave_speed;
    pbb2d_fp wave_amp;
    pbb2d_fp wave_nx;
    pbb2d_fp wave_ny;

    pbb2d_fp gravity;
    pbb2d_fp friction;
    int turn_rate;
    pbb2d_fp homing_range;

    pbb2d_fp orbit_radius;
    int angular_speed;

    pbb2d_fp radius;
    pbb2d_fp max_distance;
    pbb2d_fp distance_accum;
    pbb2d_fp return_speed;
    pbb2d_fp catch_radius;

    int attach_mode;
    int attach_id;
    int socket_id;
    int attach_timer;

    int child_type;
    int child_count;
    int child_angle_step;
    pbb2d_fp child_speed;

    int flags;
    int hit_memory_count;
    int hit_memory[PBB2D_MAX_HIT_MEMORY];

    int user_i[PBB2D_USER_INT_COUNT];
    pbb2d_fp user_fp[PBB2D_USER_FP_COUNT];
};

typedef struct PBB2D_Context {
    PBB2D_Hooks hooks;
    PBB2D_Projectile items[PBB2D_MAX_PROJECTILES];
    PBB2D_ProjectileDef defs[PBB2D_MAX_DEFS];
    PBB2D_TypeStats type_stats[PBB2D_MAX_DEFS];
    int next_id;
    int active_count;
    int spawn_cursor;
    int frame;
    int mutation_serial;
    int peak_active_count;
    int failed_spawn_count;
    int rejected_spawn_count;

    int total_spawn_count;
    int total_release_count;
    int frame_spawn_count;
    int frame_release_count;
    int frame_failed_spawn_count;
    int frame_rejected_spawn_count;
    int frame_updated_count;
    int frame_world_trace_count;
    int frame_object_query_count;
    int frame_world_hit_count;
    int frame_object_hit_count;
    int frame_expired_count;
    int frame_split_count;
    int frame_bounce_count;
    int frame_pierce_count;
    int frame_explode_count;
    int frame_transform_count;

    int event_read;
    int event_write;
    int event_count;
    int event_dropped_count;
    int event_min_severity;
    int event_dropped_by_severity_count;
    PBB2D_Event events[PBB2D_MAX_EVENT_QUEUE];

    int active_pos[PBB2D_MAX_PROJECTILES];
#if PBB2D_USE_ACTIVE_LIST
    int active_indices[PBB2D_MAX_PROJECTILES];
    int update_indices[PBB2D_MAX_PROJECTILES];
#endif
} PBB2D_Context;

void pbb2d_def_clear(PBB2D_ProjectileDef *def);
void pbb2d_spawn_clear(PBB2D_SpawnDesc *desc);
void pbb2d_context_init(PBB2D_Context *ctx, const PBB2D_Hooks *hooks);
void pbb2d_context_reset(PBB2D_Context *ctx);
int pbb2d_validate_def(const PBB2D_ProjectileDef *def, int *error_code);
int pbb2d_set_def(PBB2D_Context *ctx, int type_id, const PBB2D_ProjectileDef *def);
const PBB2D_ProjectileDef *pbb2d_get_def(const PBB2D_Context *ctx, int type_id);

PBB2D_Projectile *pbb2d_spawn(PBB2D_Context *ctx, const PBB2D_SpawnDesc *desc);
int pbb2d_spawn_batch(PBB2D_Context *ctx, const PBB2D_SpawnDesc *descs, int count, PBB2D_Projectile **out_projectiles);
PBB2D_Projectile *pbb2d_spawn_type(PBB2D_Context *ctx, int type_id, int owner_id, int socket_id, pbb2d_fp x, pbb2d_fp y, pbb2d_fp dir_x, pbb2d_fp dir_y);
void pbb2d_release(PBB2D_Context *ctx, PBB2D_Projectile *p, int reason);
void pbb2d_release_by_id(PBB2D_Context *ctx, int projectile_id, int reason);

void pbb2d_update(PBB2D_Context *ctx);
void pbb2d_update_one(PBB2D_Context *ctx, PBB2D_Projectile *p);
PBB2D_Projectile *pbb2d_find_by_id(PBB2D_Context *ctx, int projectile_id);
PBB2D_Projectile *pbb2d_get_active(PBB2D_Context *ctx, int active_index);
const PBB2D_Projectile *pbb2d_get_active_const(const PBB2D_Context *ctx, int active_index);
void pbb2d_rebuild_active_list(PBB2D_Context *ctx);
void pbb2d_get_stats(const PBB2D_Context *ctx, PBB2D_Stats *out);
int pbb2d_get_type_stats(const PBB2D_Context *ctx, int type_id, PBB2D_TypeStats *out);
int pbb2d_collect_type_stats(const PBB2D_Context *ctx, PBB2D_TypeStats *out, int max_count, int only_used);
void pbb2d_reset_type_profile(PBB2D_Context *ctx);
void pbb2d_reset_frame_stats(PBB2D_Context *ctx);
int pbb2d_get_frame(const PBB2D_Context *ctx);
int pbb2d_get_mutation_serial(const PBB2D_Context *ctx);
int pbb2d_count_active(const PBB2D_Context *ctx);
int pbb2d_count_by_type(const PBB2D_Context *ctx, int type_id);
int pbb2d_count_by_owner_type(const PBB2D_Context *ctx, int owner_id, int type_id);
int pbb2d_count_by_team_type(const PBB2D_Context *ctx, int team, int type_id);
int pbb2d_count_by_owner(const PBB2D_Context *ctx, int owner_id);
int pbb2d_count_by_team(const PBB2D_Context *ctx, int team);
int pbb2d_count_by_tag(const PBB2D_Context *ctx, int tag_mask);
int pbb2d_count_by_category(const PBB2D_Context *ctx, int category_bits);
int pbb2d_for_each_active(PBB2D_Context *ctx, PBB2D_ForEachFn fn, void *user);
int pbb2d_collect_draw_items(const PBB2D_Context *ctx, PBB2D_DrawItem *out, int max_count, int layer_mask, int tag_mask);
int pbb2d_for_each_draw(const PBB2D_Context *ctx, PBB2D_DrawEachFn fn, void *user, int layer_mask, int tag_mask);
int pbb2d_kill_by_type(PBB2D_Context *ctx, int type_id, int reason);
int pbb2d_kill_by_owner_type(PBB2D_Context *ctx, int owner_id, int type_id, int reason);
int pbb2d_kill_by_team_type(PBB2D_Context *ctx, int team, int type_id, int reason);
int pbb2d_kill_by_owner(PBB2D_Context *ctx, int owner_id, int reason);
int pbb2d_kill_by_team(PBB2D_Context *ctx, int team, int reason);
int pbb2d_kill_by_tag(PBB2D_Context *ctx, int tag_mask, int reason);
int pbb2d_kill_by_category(PBB2D_Context *ctx, int category_bits, int reason);
int pbb2d_kill_in_radius(PBB2D_Context *ctx, pbb2d_fp x, pbb2d_fp y, pbb2d_fp radius, int reason);
int pbb2d_projectile_has_tag(const PBB2D_Projectile *p, int tag_mask);
int pbb2d_projectile_matches_category(const PBB2D_Projectile *p, int category_bits);
int pbb2d_projectile_can_hit_category(const PBB2D_Projectile *p, int category_bits);
void pbb2d_projectile_set_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask);
void pbb2d_projectile_clear_tags(PBB2D_Context *ctx, PBB2D_Projectile *p, int tag_mask);

void pbb2d_clear_events(PBB2D_Context *ctx);
void pbb2d_set_event_min_severity(PBB2D_Context *ctx, int min_severity);
int pbb2d_get_event_min_severity(const PBB2D_Context *ctx);
int pbb2d_event_count(const PBB2D_Context *ctx);
int pbb2d_poll_event(PBB2D_Context *ctx, PBB2D_Event *out);
int pbb2d_peek_event(const PBB2D_Context *ctx, int index, PBB2D_Event *out);

#endif
