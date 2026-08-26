#ifndef WORLD2D_H
#define WORLD2D_H

#include <limits.h>

#ifdef __cplusplus
extern "C" {
#endif

/* C89-friendly integer aliases.
   Prefer a true 32-bit storage class when the host compiler exposes one. */
typedef unsigned char  w2_u8;
typedef signed char    w2_i8;
typedef unsigned short w2_u16;
typedef signed short   w2_i16;

#if UINT_MAX == 0xFFFFFFFFUL
typedef unsigned int   w2_u32;
typedef signed int     w2_i32;
#define W2_I32_MAX ((w2_i32)INT_MAX)
#define W2_I32_MIN ((w2_i32)INT_MIN)
#elif ULONG_MAX == 0xFFFFFFFFUL
typedef unsigned long  w2_u32;
typedef signed long    w2_i32;
#define W2_I32_MAX ((w2_i32)LONG_MAX)
#define W2_I32_MIN ((w2_i32)LONG_MIN)
#else
typedef unsigned long  w2_u32;
typedef signed long    w2_i32;
#define W2_I32_MAX ((w2_i32)LONG_MAX)
#define W2_I32_MIN ((w2_i32)LONG_MIN)
#endif

#ifndef W2_ONEWAY_SLOP
#define W2_ONEWAY_SLOP 1
#endif

#ifndef W2_PLATFORM_RIDE_SLOP
#define W2_PLATFORM_RIDE_SLOP 1
#endif

#ifndef W2_DEFAULT_DEPENETRATE_ITERS
#define W2_DEFAULT_DEPENETRATE_ITERS 8
#endif

typedef struct w2_vec2 {
    w2_i32 x;
    w2_i32 y;
} w2_vec2;

typedef struct w2_aabb {
    w2_i32 minx;
    w2_i32 miny;
    w2_i32 maxx;
    w2_i32 maxy;
} w2_aabb;

typedef struct w2_world w2_world;

typedef void (*w2_log_fn)(void* user, const char* msg);
typedef void (*w2_overlap_fn)(struct w2_world* w, w2_u32 a, w2_u32 b, void* user);
typedef void (*w2_contact_fn)(struct w2_world* w, w2_u32 a, w2_u32 b, w2_i32 sep_x, w2_i32 sep_y, void* user);

#define W2_E_ALIVE      0x01u
#define W2_E_STATIC     0x02u
#define W2_E_SOLID      0x04u
#define W2_E_TRIGGER    0x08u
#define W2_E_NOCLIP     0x10u
#define W2_E_ONEWAY     0x20u
#define W2_E_PLATFORM   0x40u

#define W2_T_LEFT       0x01u
#define W2_T_RIGHT      0x02u
#define W2_T_UP         0x04u
#define W2_T_DOWN       0x08u
#define W2_T_ANY        0x0Fu

typedef struct w2_entity {
    w2_u32 id;
    w2_u16 flags;
    w2_u16 layer;
    w2_u16 mask;
    w2_vec2 pos;
    w2_vec2 vel;
    w2_vec2 half;
    w2_u8   overlap_this_frame;
    w2_u8   touch_mask;
    w2_u16  scratch_stamp;
    void*   user_data;
} w2_entity;

typedef struct w2_grid {
    /* Broadphase grid without malloc.
       Each entity is stored in the cell that contains its center. The engine
       compensates for this by expanding cell searches using the largest alive
       half-extents currently present in the world, so queries/controllers stay
       correct even when entities are larger than one cell. If an entity center
       leaves the configured grid bounds, the implementation safely falls back
       to the naive path for correctness. */
    w2_i32 cell_size;
    w2_i32 origin_x;
    w2_i32 origin_y;
    w2_i32 cols;
    w2_i32 rows;

    w2_i16* cell_head;  /* size = cols * rows, initialized to -1 */
    w2_i16* ent_next;   /* size = max_entities, initialized to -1 */
} w2_grid;

typedef struct w2_move_result {
    w2_i32 requested_x;
    w2_i32 requested_y;
    w2_i32 moved_x;
    w2_i32 moved_y;
    w2_u8  hit_mask;
} w2_move_result;

typedef struct w2_raycast_hit {
    w2_u32 id;
    w2_i32 t_num;
    w2_i32 t_den;
    w2_i32 x;
    w2_i32 y;
    w2_i32 nx;
    w2_i32 ny;
} w2_raycast_hit;

typedef struct w2_character_cfg {
    w2_i32 gravity;
    w2_i32 max_fall;
    w2_i32 snap_down;
} w2_character_cfg;

typedef struct w2_character_state {
    w2_u8 grounded;
    w2_u8 hit_wall;
    w2_u8 hit_ceiling;
    w2_move_result move;
} w2_character_state;

struct w2_world {
    w2_entity* ents;
    w2_i16     max_ents;
    w2_i16     alive_count;

    w2_u32     next_id;

    w2_grid    grid;
    w2_u8      use_grid;
    w2_u8      solver_iterations;
    w2_u8      grid_dirty;
    w2_u8      grid_has_outside;
    w2_u16     scratch_counter;
    w2_i32     grid_max_half_x;
    w2_i32     grid_max_half_y;

    w2_overlap_fn on_overlap;
    void* on_overlap_user;

    w2_contact_fn on_contact;
    void* on_contact_user;

    w2_log_fn  log_fn;
    void*      log_user;
};

void  w2_world_init(w2_world* w,
                    w2_entity* entity_buffer,
                    w2_i16 max_entities,
                    w2_log_fn log_fn,
                    void* log_user);

void  w2_world_enable_grid(w2_world* w,
                           w2_i32 cell_size,
                           w2_i32 origin_x,
                           w2_i32 origin_y,
                           w2_i32 cols,
                           w2_i32 rows,
                           w2_i16* cell_head_buffer,
                           w2_i16* ent_next_buffer);

void  w2_world_disable_grid(w2_world* w);

void  w2_world_set_overlap_callback(w2_world* w,
                                    w2_overlap_fn fn,
                                    void* user);

void  w2_world_set_contact_callback(w2_world* w,
                                    w2_contact_fn fn,
                                    void* user);

void  w2_world_set_solver_iterations(w2_world* w, w2_u8 iterations);

w2_u32 w2_entity_create(w2_world* w,
                        w2_u16 flags,
                        w2_u16 layer,
                        w2_i32 x,
                        w2_i32 y,
                        w2_i32 halfx,
                        w2_i32 halfy,
                        void* user_data);

int   w2_entity_destroy(w2_world* w, w2_u32 id);

w2_entity* w2_entity_get(w2_world* w, w2_u32 id);

void  w2_entity_set_pos(w2_world* w, w2_u32 id, w2_i32 x, w2_i32 y);
void  w2_entity_set_vel(w2_world* w, w2_u32 id, w2_i32 vx, w2_i32 vy);
void  w2_entity_set_half(w2_world* w, w2_u32 id, w2_i32 halfx, w2_i32 halfy);
void  w2_entity_set_filter(w2_world* w, w2_u32 id, w2_u16 layer, w2_u16 mask);

void  w2_world_step(w2_world* w, w2_i32 dt);
void  w2_world_step_substeps(w2_world* w, w2_i32 dt, w2_i32 steps);

/* Deterministic axis-separated controller helpers.
   These move one body against SOLID non-trigger obstacles, clamp movement,
   set touch_mask, and optionally report how much actually moved.
   They do not allocate memory and are meant as gameplay/controller building
   blocks rather than as a replacement for the world solver. */
w2_i32 w2_entity_move_x(w2_world* w, w2_u32 id, w2_i32 dx);
w2_i32 w2_entity_move_y(w2_world* w, w2_u32 id, w2_i32 dy);
void   w2_entity_move_and_slide(w2_world* w, w2_u32 id, w2_i32 dx, w2_i32 dy, w2_move_result* out_result);

/* Utility queries and controller helpers. */
int    w2_world_query_aabb(w2_world* w, const w2_aabb* box, w2_u16 layer_mask, w2_u32 ignore_id, w2_u32* out_ids, w2_i16 max_out);
int    w2_world_raycast(w2_world* w, w2_i32 x, w2_i32 y, w2_i32 dx, w2_i32 dy, w2_u16 layer_mask, w2_u32 ignore_id, w2_raycast_hit* out_hit);
void   w2_entity_move_platform(w2_world* w, w2_u32 id, w2_i32 dx, w2_i32 dy, int carry_riders);
int    w2_entity_depenetrate(w2_world* w, w2_u32 id, w2_i16 max_iterations);
void   w2_character_step(w2_world* w, w2_u32 id, w2_i32 wish_dx, w2_i32* inout_vy, const w2_character_cfg* cfg, w2_character_state* out_state);

w2_aabb w2_entity_aabb(const w2_entity* e);
int     w2_aabb_overlap(const w2_aabb* a, const w2_aabb* b);

#ifdef __cplusplus
}
#endif

#endif
