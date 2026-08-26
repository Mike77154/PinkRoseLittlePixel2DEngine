#ifndef PBB2D_COLLISION_H
#define PBB2D_COLLISION_H

#include "pbb2d_core.h"

int pbb2d_shape_valid(int shape);
const char *pbb2d_shape_name(int shape);
void pbb2d_reflect_velocity(pbb2d_fp vx, pbb2d_fp vy, pbb2d_fp normal_x, pbb2d_fp normal_y, pbb2d_fp damping, pbb2d_fp *out_x, pbb2d_fp *out_y);
void pbb2d_projectile_get_aabb(const PBB2D_Projectile *p, pbb2d_fp *min_x, pbb2d_fp *min_y, pbb2d_fp *max_x, pbb2d_fp *max_y);
int pbb2d_projectile_matches_layer(const PBB2D_Projectile *p, int layer_bit);

#endif
