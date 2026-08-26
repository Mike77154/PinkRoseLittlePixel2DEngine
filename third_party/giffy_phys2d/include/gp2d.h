#ifndef GP2D_H
#define GP2D_H

/*
   Giffy Phys2D - tiny deterministic 2D motion resolver.
   C89, fixed point Q16.16, user-owned storage, no heap calls.
*/

#include <limits.h>

#ifdef __cplusplus
extern "C" {
#endif

#if INT_MAX == 2147483647
    typedef int gp2_i32;
    typedef unsigned int gp2_u32;
#elif LONG_MAX == 2147483647L
    typedef long gp2_i32;
    typedef unsigned long gp2_u32;
#else
#   error "Giffy Phys2D needs a 32-bit int or long type."
#endif

#if SHRT_MAX < 32767
#   error "Giffy Phys2D needs at least 16-bit short."
#endif

typedef gp2_i32 gp2_q;

#define GP2_Q_SHIFT 16
#define GP2_Q_ONE   ((gp2_q)65536)
#define GP2_Q_HALF  ((gp2_q)32768)
#define GP2_Q_ZERO  ((gp2_q)0)
#define GP2_Q_MAX   ((gp2_q)2147483647L)
#define GP2_Q_MIN   ((gp2_q)(-2147483647L - 1L))
#define GP2_Q_FROM_INT(N) ((gp2_q)((N) << GP2_Q_SHIFT))
#define GP2_Q_TO_INT(Q) ((gp2_i32)((Q) >> GP2_Q_SHIFT))

#define GP2_TRUE  1
#define GP2_FALSE 0

#define GP2_BODY_UNUSED    0
#define GP2_BODY_STATIC    1
#define GP2_BODY_KINEMATIC 2
#define GP2_BODY_DYNAMIC   3

#define GP2_OK          0
#define GP2_ERR_FULL   -1
#define GP2_ERR_BAD    -2
#define GP2_ERR_INACTIVE -3

#define GP2_AUTO_CLEAR  1u

#define GP2_NO_LIMIT    ((gp2_q)2147483647L)

#define GP2_ANCHOR_WORLD (-1)

typedef struct gp2_vec2 {
    gp2_q x;
    gp2_q y;
} gp2_vec2;

typedef struct gp2_body_def {
    int type;
    gp2_vec2 position;
    gp2_vec2 velocity;
    gp2_q angle;
    gp2_q angular_velocity;
    gp2_q mass;
    gp2_q inertia;
    gp2_q gravity_scale;
    gp2_q linear_damping;
    gp2_q angular_damping;
    gp2_q dry_friction;
    gp2_q max_speed;
    gp2_q max_fall_speed;
    void *user;
} gp2_body_def;

typedef struct gp2_body {
    int active;
    int type;
    gp2_vec2 position;
    gp2_vec2 previous_position;
    gp2_vec2 step_position;
    gp2_vec2 velocity;
    gp2_vec2 force;
    gp2_vec2 acceleration;
    gp2_q angle;
    gp2_q previous_angle;
    gp2_q step_angle;
    gp2_q angular_velocity;
    gp2_q torque;
    gp2_q angular_acceleration;
    gp2_q mass;
    gp2_q inverse_mass;
    gp2_q inertia;
    gp2_q inverse_inertia;
    gp2_q gravity_scale;
    gp2_q linear_damping;
    gp2_q angular_damping;
    gp2_q dry_friction;
    gp2_q max_speed;
    gp2_q max_fall_speed;
    void *user;
} gp2_body;

typedef struct gp2_spring_def {
    int a;
    int b;
    gp2_vec2 offset_a;
    gp2_vec2 offset_b;
    gp2_q rest_length;
    gp2_q stiffness;
    gp2_q damping;
    gp2_q max_force;
} gp2_spring_def;

typedef struct gp2_spring {
    int active;
    int a;
    int b;
    gp2_vec2 offset_a;
    gp2_vec2 offset_b;
    gp2_q rest_length;
    gp2_q stiffness;
    gp2_q damping;
    gp2_q max_force;
} gp2_spring;

typedef struct gp2_distance_def {
    int a;
    int b;
    gp2_vec2 offset_a;
    gp2_vec2 offset_b;
    gp2_q rest_length;
    gp2_q stiffness;
} gp2_distance_def;

typedef struct gp2_distance {
    int active;
    int a;
    int b;
    gp2_vec2 offset_a;
    gp2_vec2 offset_b;
    gp2_q rest_length;
    gp2_q stiffness;
} gp2_distance;

typedef struct gp2_world {
    gp2_body *bodies;
    int body_capacity;
    gp2_spring *springs;
    int spring_capacity;
    gp2_distance *distances;
    int distance_capacity;
    gp2_vec2 gravity;
    gp2_vec2 wind_acceleration;
    gp2_q fixed_dt;
    int substeps;
    int constraint_iterations;
    unsigned int flags;
} gp2_world;

typedef struct gp2_jump_desc {
    gp2_q jump_speed;
    gp2_q coyote_time;
    gp2_q buffer_time;
    gp2_q release_cut;
    gp2_q up_gravity_scale;
    gp2_q down_gravity_scale;
    gp2_q max_fall_speed;
} gp2_jump_desc;

typedef struct gp2_jump_state {
    gp2_q coyote_left;
    gp2_q buffer_left;
    int was_down;
    int jumping;
} gp2_jump_state;

/* fixed-point helpers */
gp2_q gp2_qi(gp2_i32 whole);
gp2_q gp2_qr(gp2_i32 numerator, gp2_i32 denominator);
gp2_q gp2_q_abs(gp2_q a);
gp2_q gp2_q_clamp(gp2_q v, gp2_q lo, gp2_q hi);
gp2_q gp2_q_add(gp2_q a, gp2_q b);
gp2_q gp2_q_sub(gp2_q a, gp2_q b);
gp2_q gp2_q_mul(gp2_q a, gp2_q b);
gp2_q gp2_q_div(gp2_q a, gp2_q b);
gp2_q gp2_q_sqrt(gp2_q x);
gp2_q gp2_q_lerp(gp2_q a, gp2_q b, gp2_q t);

/* vector helpers */
gp2_vec2 gp2_v2(gp2_q x, gp2_q y);
gp2_vec2 gp2_v2_zero(void);
gp2_vec2 gp2_v2_add(gp2_vec2 a, gp2_vec2 b);
gp2_vec2 gp2_v2_sub(gp2_vec2 a, gp2_vec2 b);
gp2_vec2 gp2_v2_scale(gp2_vec2 v, gp2_q s);
gp2_q    gp2_v2_dot(gp2_vec2 a, gp2_vec2 b);
gp2_q    gp2_v2_len2(gp2_vec2 v);
gp2_q    gp2_v2_len(gp2_vec2 v);
gp2_vec2 gp2_v2_norm(gp2_vec2 v);
gp2_vec2 gp2_v2_clamp_len(gp2_vec2 v, gp2_q max_len);
gp2_vec2 gp2_v2_lerp(gp2_vec2 a, gp2_vec2 b, gp2_q t);

/* definitions */
gp2_body_def gp2_body_def_make(void);
gp2_spring_def gp2_spring_def_make(void);
gp2_distance_def gp2_distance_def_make(void);
gp2_jump_desc gp2_jump_desc_make(void);

/* world and storage */
void gp2_world_init(gp2_world *w,
                    gp2_body *bodies, int body_capacity,
                    gp2_spring *springs, int spring_capacity,
                    gp2_distance *distances, int distance_capacity);
void gp2_world_clear(gp2_world *w);
int  gp2_world_add_body(gp2_world *w, const gp2_body_def *def);
int  gp2_world_add_spring(gp2_world *w, const gp2_spring_def *def);
int  gp2_world_add_distance(gp2_world *w, const gp2_distance_def *def);
void gp2_world_remove_body(gp2_world *w, int id);
void gp2_world_remove_spring(gp2_world *w, int id);
void gp2_world_remove_distance(gp2_world *w, int id);
gp2_body *gp2_world_body(gp2_world *w, int id);
gp2_spring *gp2_world_spring(gp2_world *w, int id);
gp2_distance *gp2_world_distance(gp2_world *w, int id);

/* body controls */
void gp2_body_set_mass(gp2_body *b, gp2_q mass);
void gp2_body_set_inertia(gp2_body *b, gp2_q inertia);
void gp2_body_add_force(gp2_body *b, gp2_vec2 f);
void gp2_body_add_acceleration(gp2_body *b, gp2_vec2 a);
void gp2_body_add_impulse(gp2_body *b, gp2_vec2 impulse);
void gp2_body_add_torque(gp2_body *b, gp2_q torque);
void gp2_body_add_angular_impulse(gp2_body *b, gp2_q impulse);
void gp2_body_clear_forces(gp2_body *b);
void gp2_body_stop(gp2_body *b);

/* motion controllers */
void gp2_drive_velocity(gp2_body *b, gp2_vec2 target_velocity, gp2_q acceleration, gp2_q dt);
void gp2_move_input(gp2_body *b, gp2_vec2 input, gp2_q max_speed, gp2_q acceleration, gp2_q dt);
void gp2_flight_input(gp2_body *b, gp2_vec2 input, gp2_q thrust, gp2_q max_speed, gp2_q dt);
void gp2_seek_position(gp2_body *b, gp2_vec2 target, gp2_q max_speed, gp2_q acceleration, gp2_q slow_radius, gp2_q dt);
void gp2_jump_init(gp2_jump_state *s);
void gp2_jump_update(gp2_jump_state *s, gp2_body *b, const gp2_jump_desc *d,
                     gp2_q dt, int grounded, int jump_down, int jump_held);

/* simulation */
void gp2_world_step(gp2_world *w, gp2_q dt);
void gp2_world_step_fixed(gp2_world *w);
gp2_vec2 gp2_body_render_position(const gp2_body *b, gp2_q alpha);
gp2_q gp2_body_render_angle(const gp2_body *b, gp2_q alpha);

#ifdef __cplusplus
}
#endif

#endif
