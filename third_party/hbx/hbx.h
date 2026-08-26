#ifndef HBX_H
#define HBX_H

#ifdef __cplusplus
extern "C" {
#endif

#include <limits.h>

/*
    HBX: fixed-capacity hitbox / hurtbox / pushbox core.

    Goals:
    - ANSI C / C89 style API.
    - No malloc/realloc/free.
    - Deterministic fixed-point math.
    - Can be used stand-alone, or fed by an external broad phase.
    - Can use the built-in simple transform subsystem or an external transform callback.

    Notes:
    - Requires 'int' to be at least 32 bits.
    - Fixed point is signed Q16.16.
    - Built-in narrow phase is AABB-vs-AABB.
*/

enum { hbx_requires_32bit_int = 1 / ((UINT_MAX >= 0xFFFFFFFFUL) ? 1 : 0) };

typedef signed int      hbx_i32;
typedef unsigned int    hbx_u32;
typedef signed short    hbx_i16;
typedef unsigned short  hbx_u16;
typedef signed char     hbx_i8;
typedef unsigned char   hbx_u8;

typedef hbx_i32 hbx_fix;
typedef hbx_u32 hbx_handle;

#ifndef HBX_MAX_BODIES
#define HBX_MAX_BODIES   64
#endif

#ifndef HBX_MAX_BOXES
#define HBX_MAX_BOXES    256
#endif

#ifndef HBX_MAX_PAIRS
#define HBX_MAX_PAIRS    512
#endif

#ifndef HBX_MAX_EVENTS
#define HBX_MAX_EVENTS   512
#endif

#ifndef HBX_MAX_HIT_MEMO
#define HBX_MAX_HIT_MEMO 512
#endif

#define HBX_INVALID_HANDLE  ((hbx_handle)0U)
#define HBX_FIX_SHIFT       16
#define HBX_FIX_ONE         ((hbx_fix)65536)
#define HBX_FIX_HALF        ((hbx_fix)32768)

#define HBX_SEM_NONE        0U
#define HBX_SEM_HIT_HURT    1U
#define HBX_SEM_PUSH_PUSH   2U
#define HBX_SEM_OVERLAP     4U

#define HBX_BODYF_ACTIVE        0x0001U
#define HBX_BODYF_IMMOVABLE     0x0002U
#define HBX_BODYF_USE_INTERNAL  0x0004U

#define HBX_BOXF_ACTIVE         0x0001U
#define HBX_BOXF_SELF_COLLIDE   0x0002U
#define HBX_BOXF_EMIT_STAY      0x0004U
#define HBX_BOXF_SENSOR_ONLY    0x0008U

#define HBX_HITMODE_ON_TOUCH    0U
#define HBX_HITMODE_COOLDOWN    1U
#define HBX_HITMODE_EVERY_STEP  2U
#define HBX_HITMODE_ONCE_PER_ARM 3U

#define HBX_ROLE_NONE 0
#define HBX_ROLE_HIT  1
#define HBX_ROLE_HURT 2
#define HBX_ROLE_PUSH 3

#define HBX_EVT_NONE        0
#define HBX_EVT_PAIR_BEGIN  1
#define HBX_EVT_PAIR_STAY   2
#define HBX_EVT_PAIR_END    3
#define HBX_EVT_HIT         4
#define HBX_EVT_PUSH        5

struct hbx_world;

typedef struct hbx_v2
{
    hbx_fix x;
    hbx_fix y;
} hbx_v2;

typedef struct hbx_rect
{
    hbx_fix min_x;
    hbx_fix min_y;
    hbx_fix max_x;
    hbx_fix max_y;
} hbx_rect;

typedef struct hbx_pose
{
    hbx_fix x;
    hbx_fix y;
    hbx_fix sx;
    hbx_fix sy;
    hbx_i8 face_x;
    hbx_i8 face_y;
} hbx_pose;

typedef int (*hbx_world_rect_fn)(
    void *user,
    const struct hbx_world *world,
    hbx_handle body_id,
    hbx_handle box_id,
    const hbx_rect *local_rect,
    hbx_rect *out_world_rect);

typedef int (*hbx_pair_filter_fn)(
    void *user,
    const struct hbx_world *world,
    hbx_handle a,
    hbx_handle b,
    hbx_u32 semantic_bits);

typedef void (*hbx_push_commit_fn)(
    void *user,
    struct hbx_world *world,
    hbx_handle body_id,
    hbx_fix dx,
    hbx_fix dy);

typedef struct hbx_world_desc
{
    hbx_world_rect_fn  world_rect_fn;
    void              *world_rect_user;

    hbx_pair_filter_fn pair_filter_fn;
    void              *pair_filter_user;

    hbx_push_commit_fn push_commit_fn;
    void              *push_commit_user;
} hbx_world_desc;

typedef struct hbx_body_desc
{
    hbx_u32 user_tag;
    hbx_u32 flags;
    hbx_pose pose;
} hbx_body_desc;

typedef struct hbx_box_desc
{
    hbx_handle body;
    hbx_u8 role;
    hbx_u8 hit_mode;
    hbx_u16 cooldown_steps;
    hbx_u32 flags;
    hbx_u32 layer_bits;
    hbx_u32 mask_bits;
    hbx_u16 group;
    hbx_u16 priority;
    hbx_u32 trait_bits;
    hbx_u32 accept_bits;
    hbx_u32 user_tag;
    hbx_rect local_rect;
} hbx_box_desc;

typedef struct hbx_event
{
    hbx_u8 type;
    hbx_u8 role_a;
    hbx_u8 role_b;
    hbx_u8 reserved0;
    hbx_u32 semantic_bits;
    hbx_u32 step;
    hbx_handle a;
    hbx_handle b;
    hbx_handle body_a;
    hbx_handle body_b;
    hbx_v2 normal;
    hbx_fix depth;
    hbx_fix dx;
    hbx_fix dy;
} hbx_event;

typedef struct hbx_body
{
    hbx_u16 generation;
    hbx_u16 used;
    hbx_u32 user_tag;
    hbx_u32 flags;
    hbx_pose pose;
    hbx_v2 pending_push;
} hbx_body;

typedef struct hbx_box
{
    hbx_u16 generation;
    hbx_u16 used;
    hbx_u16 body_index;
    hbx_u8  role;
    hbx_u8  hit_mode;
    hbx_u16 cooldown_steps;
    hbx_u16 group;
    hbx_u16 priority;
    hbx_u32 flags;
    hbx_u32 layer_bits;
    hbx_u32 mask_bits;
    hbx_u32 trait_bits;
    hbx_u32 accept_bits;
    hbx_u32 user_tag;
    hbx_u16 arm_epoch;
    hbx_rect local_rect;
    hbx_rect world_rect;
} hbx_box;

typedef struct hbx_pair_state
{
    hbx_u16 used;
    hbx_u16 active;
    hbx_handle a;
    hbx_handle b;
    hbx_u32 last_seen_step;
    hbx_u32 next_hit_step;
    hbx_u16 touch_hit_done;
} hbx_pair_state;

typedef struct hbx_hit_memo
{
    hbx_u16 used;
    hbx_u16 hit_arm_epoch;
    hbx_u16 hurt_arm_epoch;
    hbx_handle hit_box;
    hbx_handle hurt_box;
} hbx_hit_memo;

typedef struct hbx_world
{
    hbx_world_desc desc;
    hbx_u32 step;
    hbx_u32 overflow_flags;
    hbx_u32 begin_called;

    hbx_body bodies[HBX_MAX_BODIES];
    hbx_box boxes[HBX_MAX_BOXES];
    hbx_pair_state pairs[HBX_MAX_PAIRS];
    hbx_hit_memo hit_memos[HBX_MAX_HIT_MEMO];
    hbx_event events[HBX_MAX_EVENTS];
    hbx_u16 event_count;
} hbx_world;

/* fixed-point helpers */
hbx_fix hbx_fix_from_int(int v);
int     hbx_fix_to_int_floor(hbx_fix v);
hbx_fix hbx_fix_mul(hbx_fix a, hbx_fix b);

/* world lifecycle */
void hbx_world_init(hbx_world *w, const hbx_world_desc *desc);
void hbx_world_reset(hbx_world *w);

/* body API */
hbx_handle hbx_body_create(hbx_world *w, const hbx_body_desc *desc);
int        hbx_body_destroy(hbx_world *w, hbx_handle body);
int        hbx_body_set_pose(hbx_world *w, hbx_handle body, const hbx_pose *pose);
int        hbx_body_get(hbx_world *w, hbx_handle body, const hbx_body **out_body);

/* box API */
hbx_handle hbx_box_create(hbx_world *w, const hbx_box_desc *desc);
int        hbx_box_destroy(hbx_world *w, hbx_handle box);
int        hbx_box_enable(hbx_world *w, hbx_handle box, int enabled);
int        hbx_box_rearm(hbx_world *w, hbx_handle box);
int        hbx_box_get(hbx_world *w, hbx_handle box, const hbx_box **out_box);
int        hbx_box_get_world_rect(hbx_world *w, hbx_handle box, hbx_rect *out_rect);

/* stepping */
void hbx_world_begin(hbx_world *w);
void hbx_world_consider_pair(hbx_world *w, hbx_handle a, hbx_handle b);
void hbx_world_end(hbx_world *w);
void hbx_world_step_internal(hbx_world *w);

/* events */
int              hbx_world_event_count(const hbx_world *w);
const hbx_event *hbx_world_event_at(const hbx_world *w, int index);

#ifdef __cplusplus
}
#endif

#endif
