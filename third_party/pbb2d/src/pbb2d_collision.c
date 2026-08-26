#include "pbb2d_collision.h"

int pbb2d_shape_valid(int shape)
{
    return shape >= PBB2D_SHAPE_POINT && shape <= PBB2D_SHAPE_CUSTOM;
}

const char *pbb2d_shape_name(int shape)
{
    switch (shape) {
    case PBB2D_SHAPE_POINT:
        return "point";
    case PBB2D_SHAPE_CIRCLE:
        return "circle";
    case PBB2D_SHAPE_AABB:
        return "aabb";
    case PBB2D_SHAPE_CUSTOM:
        return "custom";
    default:
        return "unknown";
    }
}

void pbb2d_reflect_velocity(pbb2d_fp vx, pbb2d_fp vy, pbb2d_fp normal_x, pbb2d_fp normal_y, pbb2d_fp damping, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp rx;
    pbb2d_fp ry;

    if (out_x == 0 || out_y == 0) {
        return;
    }
    pbb2d_vec_reflect(vx, vy, normal_x, normal_y, &rx, &ry);
    if (damping > 0 && damping != PBB2D_FP_ONE) {
        rx = pbb2d_fp_mul(rx, damping);
        ry = pbb2d_fp_mul(ry, damping);
    }
    *out_x = rx;
    *out_y = ry;
}

void pbb2d_projectile_get_aabb(const PBB2D_Projectile *p, pbb2d_fp *min_x, pbb2d_fp *min_y, pbb2d_fp *max_x, pbb2d_fp *max_y)
{
    pbb2d_fp hx;
    pbb2d_fp hy;
    pbb2d_fp r;

    if (min_x == 0 || min_y == 0 || max_x == 0 || max_y == 0) {
        return;
    }
    if (p == 0) {
        *min_x = 0;
        *min_y = 0;
        *max_x = 0;
        *max_y = 0;
        return;
    }
    if (p->shape == PBB2D_SHAPE_CIRCLE) {
        r = p->radius;
        if (r <= 0) {
            r = pbb2d_fp_max(p->w, p->h) >> 1;
        }
        *min_x = p->x - r;
        *min_y = p->y - r;
        *max_x = p->x + r;
        *max_y = p->y + r;
    } else if (p->shape == PBB2D_SHAPE_POINT) {
        *min_x = p->x;
        *min_y = p->y;
        *max_x = p->x;
        *max_y = p->y;
    } else {
        hx = p->w >> 1;
        hy = p->h >> 1;
        *min_x = p->x - hx;
        *min_y = p->y - hy;
        *max_x = p->x + hx;
        *max_y = p->y + hy;
    }
}

int pbb2d_projectile_matches_layer(const PBB2D_Projectile *p, int layer_bit)
{
    if (p == 0) {
        return 0;
    }
    if (p->layer_mask == 0) {
        return 1;
    }
    return (p->layer_mask & layer_bit) != 0;
}
