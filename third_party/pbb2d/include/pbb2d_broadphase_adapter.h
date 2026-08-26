#ifndef PBB2D_BROADPHASE_ADAPTER_H
#define PBB2D_BROADPHASE_ADAPTER_H

#include "pbb2d_fixed.h"

struct PBB2D_Projectile;

#define PBB2D_COLLISION_CATEGORY_NONE       0
#define PBB2D_COLLISION_CATEGORY_PROJECTILE 1
#define PBB2D_COLLISION_CATEGORY_ACTOR      2
#define PBB2D_COLLISION_CATEGORY_HURTBOX    4
#define PBB2D_COLLISION_CATEGORY_WORLD      8
#define PBB2D_COLLISION_CATEGORY_SENSOR     16
#define PBB2D_COLLISION_CATEGORY_CUSTOM0    256
#define PBB2D_COLLISION_CATEGORY_CUSTOM1    512
#define PBB2D_COLLISION_CATEGORY_CUSTOM2    1024
#define PBB2D_COLLISION_CATEGORY_CUSTOM3    2048
#define PBB2D_COLLISION_MASK_ALL            (-1)

#define PBB2D_TAG_NONE 0
#define PBB2D_TAG_0    1
#define PBB2D_TAG_1    2
#define PBB2D_TAG_2    4
#define PBB2D_TAG_3    8
#define PBB2D_TAG_4    16
#define PBB2D_TAG_5    32
#define PBB2D_TAG_6    64
#define PBB2D_TAG_7    128
#define PBB2D_TAG_8    256
#define PBB2D_TAG_9    512
#define PBB2D_TAG_10   1024
#define PBB2D_TAG_11   2048
#define PBB2D_TAG_12   4096
#define PBB2D_TAG_13   8192
#define PBB2D_TAG_14   16384
#define PBB2D_TAG_15   32768
#define PBB2D_TAG_ALL  (-1)

typedef struct PBB2D_BroadphaseAABB {
    pbb2d_fp min_x;
    pbb2d_fp min_y;
    pbb2d_fp max_x;
    pbb2d_fp max_y;
} PBB2D_BroadphaseAABB;

typedef struct PBB2D_BroadphaseQuery {
    int projectile_id;
    int projectile_type;
    int owner_id;
    int team;
    int team_mask;
    int layer_mask;
    int category_bits;
    int mask_bits;
    int tag_mask;

    pbb2d_fp from_x;
    pbb2d_fp from_y;
    pbb2d_fp to_x;
    pbb2d_fp to_y;
    PBB2D_BroadphaseAABB swept_aabb;

    const int *ignore_ids;
    int ignore_count;

    int world_mask;
    int hit_mask;
    int user_i0;
    int user_i1;
} PBB2D_BroadphaseQuery;

typedef struct PBB2D_BroadphaseHit {
    int object_id;
    int object_type;
    int material;
    int team;
    int category_bits;
    int layer_bits;
    int tag_mask;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp normal_x;
    pbb2d_fp normal_y;
} PBB2D_BroadphaseHit;

typedef struct PBB2D_BroadphaseAdapter {
    void *user;

    /* World/tile bucket contract: return non-zero and fill hit when the swept
     * projectile path collides with map bounds, solid tiles or static world.
     */
    int (*trace_world)(void *user, const struct PBB2D_Projectile *projectile, const PBB2D_BroadphaseQuery *query, PBB2D_BroadphaseHit *hit);

    /* Object bucket contract: return the closest/first object hit matching
     * query->mask_bits/layer_mask/tag_mask, excluding query->ignore_ids.
     */
    int (*query_object)(void *user, const struct PBB2D_Projectile *projectile, const PBB2D_BroadphaseQuery *query, PBB2D_BroadphaseHit *hit);
} PBB2D_BroadphaseAdapter;

#endif
