#ifndef PBB2D_FIXED_H
#define PBB2D_FIXED_H

#include "pbb2d_config.h"

typedef PBB2D_FP_TYPE pbb2d_fp;
typedef PBB2D_FP_WIDE_TYPE pbb2d_fp_wide;

#define PBB2D_FP_ONE   ((pbb2d_fp)1 << PBB2D_FP_SHIFT)
#define PBB2D_FP_HALF  ((pbb2d_fp)1 << (PBB2D_FP_SHIFT - 1))
#define PBB2D_FP_ZERO  ((pbb2d_fp)0)
#define PBB2D_FP_FROM_INT(n) ((pbb2d_fp)(n) << PBB2D_FP_SHIFT)
#define PBB2D_FP_TO_INT(n)   ((int)((n) >> PBB2D_FP_SHIFT))

pbb2d_fp pbb2d_fp_mul(pbb2d_fp a, pbb2d_fp b);
pbb2d_fp pbb2d_fp_div(pbb2d_fp a, pbb2d_fp b);
pbb2d_fp pbb2d_fp_abs(pbb2d_fp v);
pbb2d_fp pbb2d_fp_min(pbb2d_fp a, pbb2d_fp b);
pbb2d_fp pbb2d_fp_max(pbb2d_fp a, pbb2d_fp b);
pbb2d_fp pbb2d_fp_clamp(pbb2d_fp v, pbb2d_fp lo, pbb2d_fp hi);
int pbb2d_fp_sign(pbb2d_fp v);
pbb2d_fp pbb2d_fp_dot(pbb2d_fp ax, pbb2d_fp ay, pbb2d_fp bx, pbb2d_fp by);

pbb2d_fp pbb2d_vec_len_approx(pbb2d_fp x, pbb2d_fp y);
void pbb2d_vec_set_len_approx(pbb2d_fp x, pbb2d_fp y, pbb2d_fp len, pbb2d_fp *out_x, pbb2d_fp *out_y);
void pbb2d_vec_limit_approx(pbb2d_fp *x, pbb2d_fp *y, pbb2d_fp max_len);
void pbb2d_vec_reflect(pbb2d_fp vx, pbb2d_fp vy, pbb2d_fp normal_x, pbb2d_fp normal_y, pbb2d_fp *out_x, pbb2d_fp *out_y);
int pbb2d_vec_phase_approx(pbb2d_fp x, pbb2d_fp y);
unsigned int pbb2d_rng_next(unsigned int *state);
int pbb2d_rng_range(unsigned int *state, int min_value, int max_value);

pbb2d_fp pbb2d_sin_u8(int phase);
pbb2d_fp pbb2d_cos_u8(int phase);
pbb2d_fp pbb2d_triangle_u8(int phase);
void pbb2d_vec_from_angle_u8(int phase, pbb2d_fp len, pbb2d_fp *out_x, pbb2d_fp *out_y);

#endif
