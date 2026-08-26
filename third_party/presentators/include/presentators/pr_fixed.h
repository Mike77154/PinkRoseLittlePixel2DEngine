#ifndef PR_FIXED_H
#define PR_FIXED_H

#include "pr_types.h"

PR_EXTERN_C_BEGIN

typedef pr_i32 pr_fixed;

#define PR_FIXED_SHIFT      16
#define PR_FIXED_ONE        ((pr_fixed)65536L)
#define PR_FIXED_HALF       ((pr_fixed)32768L)
#define PR_FIXED_FRAC_MASK  ((pr_fixed)0x0000FFFFL)

pr_fixed pr_fixed_from_int(pr_i32 value);
pr_i32   pr_fixed_to_int_floor(pr_fixed value);
pr_i32   pr_fixed_to_int_round(pr_fixed value);
pr_fixed pr_fixed_abs(pr_fixed value);
pr_fixed pr_fixed_clamp(pr_fixed value, pr_fixed lo, pr_fixed hi);
pr_fixed pr_fixed_mul(pr_fixed a, pr_fixed b);
pr_fixed pr_fixed_mul_int(pr_fixed a, pr_i32 b);
pr_fixed pr_fixed_div(pr_fixed a, pr_fixed b);
pr_fixed pr_fixed_from_ratio(pr_i32 numerator, pr_i32 denominator);
pr_fixed pr_fixed_lerp(pr_fixed a, pr_fixed b, pr_fixed t);
pr_fixed pr_fixed_sin_turns(pr_fixed turns);
pr_fixed pr_fixed_cos_turns(pr_fixed turns);

PR_EXTERN_C_END

#endif
