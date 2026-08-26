#ifndef LUMI_UTIL_H
#define LUMI_UTIL_H

#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

lumi_bool lumi_char_is_space(char c);
lumi_bool lumi_char_is_newline(char c);
lumi_bool lumi_char_is_digit(char c);
lumi_bool lumi_char_is_alpha(char c);
lumi_bool lumi_char_is_alnum(char c);
lumi_bool lumi_char_is_ident_start(char c);
lumi_bool lumi_char_is_ident_part(char c);
char      lumi_char_lower(char c);
lumi_u32  lumi_u32_min(lumi_u32 a, lumi_u32 b);
lumi_u32  lumi_u32_max(lumi_u32 a, lumi_u32 b);
lumi_u32  lumi_u32_clamp(lumi_u32 v, lumi_u32 lo, lumi_u32 hi);
int       lumi_u32_add_checked(lumi_u32 a, lumi_u32 b, lumi_u32* out);
int       lumi_u32_mul_checked(lumi_u32 a, lumi_u32 b, lumi_u32* out);
lumi_slice lumi_slice_trim(lumi_slice s);
int       lumi_slice_find_cstr(lumi_slice s, const char* needle, lumi_u16* out_pos);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_UTIL_H */
