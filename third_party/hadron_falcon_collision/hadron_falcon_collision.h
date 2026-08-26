/* hadron_falcon_collision.h
 *
 * Hadron Falcon Collision System (HFCS)
 *  - 2D collision system
 *  - C89 compatible
 *  - No float, no double, no stdio, no math
 *  - Optional fixed-point (16.16) or plain integer
 *
 * Config:
 *   - Define HF_USE_FIXED for 16.16 fixed point.
 *   - Define HF_FP_TYPE to override the scalar type used by hf_fp_t.
 *   - Define HF_TOUCH_IS_COLLISION to 1 if touching edges count as collision.
 *   - Define HF_SEPARATION_BIAS to add a small post-contact push.
 *   - Define HF_MOVE_MAX_ITER to change the max iterations in hf_move_aabb().
 */

#ifndef HADRON_FALCON_COLLISION_H
#define HADRON_FALCON_COLLISION_H

/* ============================ */
/*     NUMERIC / FIXED POINT    */
/* ============================ */

#ifndef HF_FP_TYPE
typedef long hf_fp_t; /* signed long with at least 32 bits recommended */
#else
typedef HF_FP_TYPE hf_fp_t;
#endif

#ifdef HF_USE_FIXED

/* 16.16 fixed-point */
#define HF_FP_SHIFT       16
#define HF_FP_ONE         (1L << HF_FP_SHIFT)
#define HF_FP_FROM_INT(x) ((hf_fp_t)(x) << HF_FP_SHIFT)
#define HF_FP_TO_INT(x)   ((int)((x) >> HF_FP_SHIFT))
#define HF_FP_MUL(a,b)    ((hf_fp_t)(((a) * (b)) >> HF_FP_SHIFT))
#define HF_FP_DIV(a,b)    ((hf_fp_t)(((a) << HF_FP_SHIFT) / (b)))

#else

/* Plain integer mode: 1 unit = 1 pixel (or whatever you want) */
#define HF_FP_ONE         1L
#define HF_FP_FROM_INT(x) ((hf_fp_t)(x))
#define HF_FP_TO_INT(x)   ((int)(x))
#define HF_FP_MUL(a,b)    ((hf_fp_t)((a) * (b)))
#define HF_FP_DIV(a,b)    ((hf_fp_t)((a) / (b)))

#endif /* HF_USE_FIXED */

#ifndef HF_TOUCH_IS_COLLISION
#define HF_TOUCH_IS_COLLISION 0
#endif

#ifndef HF_SEPARATION_BIAS
#define HF_SEPARATION_BIAS ((hf_fp_t)0)
#endif

#ifndef HF_MOVE_MAX_ITER
#define HF_MOVE_MAX_ITER 4
#endif

#define HF_ALL_FILTER_BITS ((unsigned short)0xFFFFu)

/* Sweep / normalized time values are always 16.16, even in integer space mode. */
#define HF_TIME_SHIFT       16
#define HF_TIME_ONE         ((hf_fp_t)(1L << HF_TIME_SHIFT))
#define HF_TIME_FROM_INT(x) ((hf_fp_t)(x) << HF_TIME_SHIFT)
#define HF_TIME_TO_INT(x)   ((int)((x) >> HF_TIME_SHIFT))
#define HF_TIME_MUL(v,t)    ((hf_fp_t)(((v) * (t)) >> HF_TIME_SHIFT))
#define HF_TIME_DIV(a,b)    ((hf_fp_t)(((a) << HF_TIME_SHIFT) / (b)))

/* ============================ */
/*           VECTORS           */
/* ============================ */

typedef struct hfVec2 {
    hf_fp_t x;
    hf_fp_t y;
} hfVec2;

hfVec2 hf_vec2(hf_fp_t x, hf_fp_t y);
hfVec2 hf_vec2_add(hfVec2 a, hfVec2 b);
hfVec2 hf_vec2_sub(hfVec2 a, hfVec2 b);
hfVec2 hf_vec2_scale(hfVec2 v, hf_fp_t s);

/* ============================ */
/*             AABB             */
/* ============================ */

typedef struct hfAABB {
    hf_fp_t min_x;
    hf_fp_t min_y;
    hf_fp_t max_x;
    hf_fp_t max_y;
} hfAABB;

hfAABB hf_aabb_from_center(hfVec2 c, hfVec2 half);
hfVec2 hf_aabb_center(const hfAABB *b);

/* ============================ */
/*            CIRCLE            */
/* ============================ */

typedef struct hfCircle {
    hfVec2 center;
    hf_fp_t radius; /* in HF units */
} hfCircle;

/* ============================ */
/*       SHAPES AND COLLIDERS   */
/* ============================ */

typedef enum hfShapeType {
    HF_SHAPE_AABB = 0,
    HF_SHAPE_CIRCLE = 1
} hfShapeType;

typedef struct hfCollider {
    hfShapeType type;
    int is_trigger;           /* 1 = trigger, 0 = solid */

    unsigned short category_bits;
    unsigned short mask_bits;

    /* concrete shape */
    hfAABB aabb;              /* used if type == HF_SHAPE_AABB */
    hfCircle circle;          /* used if type == HF_SHAPE_CIRCLE */

    void *user_data;          /* for the game */
} hfCollider;

/* ============================ */
/*       MANIFOLD (CONTACT)     */
/* ============================ */

typedef struct hfContact {
    int has_contact;    /* 1 if there is collision */
    hfVec2 normal;      /* collision normal from A to B */
    hf_fp_t penetration;
} hfContact;

/* ============================ */
/*     SWEPT / MOVE RESULT      */
/* ============================ */

typedef struct hfMoveHit {
    int hit;              /* 1 = blocked by solid, 0 = no blocking hit */
    int collider_index;   /* collider index */
    hfVec2 normal;        /* impact normal (blocking surface normal) */
} hfMoveHit;

/* ============================ */
/*       COLLISION FILTERING    */
/* ============================ */

int hf_can_collide(const hfCollider *a, const hfCollider *b);

/* ============================ */
/*        TEST 1D INTERVAL      */
/* ============================ */

int hf_interval_overlaps(hf_fp_t min_a, hf_fp_t max_a,
                         hf_fp_t min_b, hf_fp_t max_b);

/* ============================ */
/*   TESTS AABB / CIRCLE / MIX  */
/* ============================ */

int hf_aabb_overlaps(const hfAABB *a, const hfAABB *b);
hf_fp_t hf_vec2_len2(hfVec2 v);
int hf_circle_overlaps(const hfCircle *a, const hfCircle *b);
int hf_aabb_circle_overlaps(const hfAABB *box, const hfCircle *c);

/* ============================ */
/*      DETAILED 2D CONTACT     */
/* ============================ */

hfContact hf_contact_aabb_aabb(const hfAABB *a, const hfAABB *b);

/* ============================ */
/*     SWEPT AABB (simple CCD)  */
/* ============================ */

/*
 * Dynamic AABB vs static AABB only.
 * If the box starts already overlapping the target, returns hit = 1,
 * t = 0, and a blocking normal suitable for movement resolution.
 * out_t uses the HF_TIME_* 16.16 normalized-time macros.
 */
int hf_sweep_aabb(
    const hfAABB *box,
    hfVec2 vel,
    const hfAABB *target,
    hf_fp_t *out_t,
    hfVec2 *out_normal
);

/* ============================ */
/*     MOVE AABB AGAINST WORLD  */
/* ============================ */

typedef void (*hfCollisionCallback)(
    int dynamic_id,
    const hfAABB *box,
    int collider_index,
    const hfCollider *collider,
    hfVec2 normal,
    int blocked     /* 1 if movement was blocked, 0 if it was only a trigger */
);

/*
 * Backwards-compatible wrapper.
 * The dynamic box is treated as if all filter bits were enabled.
 */
hfMoveHit hf_move_aabb(
    hfAABB *box,
    hfVec2 vel,
    const hfCollider *colliders,
    int count,
    int dynamic_id,
    hfCollisionCallback cb
);

/*
 * Filter-aware variant.
 * dynamic_category_bits and dynamic_mask_bits are used against each collider.
 */
hfMoveHit hf_move_aabb_filtered(
    hfAABB *box,
    hfVec2 vel,
    unsigned short dynamic_category_bits,
    unsigned short dynamic_mask_bits,
    const hfCollider *colliders,
    int count,
    int dynamic_id,
    hfCollisionCallback cb
);

#endif /* HADRON_FALCON_COLLISION_H */
