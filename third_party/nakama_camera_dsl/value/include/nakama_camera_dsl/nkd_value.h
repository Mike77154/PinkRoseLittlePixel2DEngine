#ifndef NKD_VALUE_H
#define NKD_VALUE_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API nkd_fx nkd_fx_from_int(long v);
NKD_API nkd_fx nkd_fx_from_parts(int sign, long whole, long frac, int frac_digits);
NKD_API nkd_fx nkd_fx_ratio(nkd_fx numerator, nkd_fx denominator);
NKD_API long nkd_fx_to_int(nkd_fx v);
NKD_API nkd_fx nkd_fx_add(nkd_fx a, nkd_fx b);
NKD_API nkd_fx nkd_fx_sub(nkd_fx a, nkd_fx b);
NKD_API nkd_fx nkd_fx_mul(nkd_fx a, nkd_fx b);
NKD_API nkd_fx nkd_fx_div(nkd_fx a, nkd_fx b);
NKD_API void nkd_fx_to_text(nkd_fx v, char *out_text, int out_cap);
NKD_API nkd_vec3 nkd_vec3_make(nkd_fx x, nkd_fx y, nkd_fx z);
NKD_API nkd_vec3 nkd_vec3_zero(void);
NKD_API nkd_vec3 nkd_vec3_add(nkd_vec3 a, nkd_vec3 b);

#ifdef __cplusplus
}
#endif

#endif
