#ifndef SLDSL_INTERNAL_LOCAL_H
#define SLDSL_INTERNAL_LOCAL_H

#include "screenlang_dsl.h"
#include <string.h>

int sldsl_ch_space(int ch);
int sldsl_ch_name_start(int ch);
int sldsl_ch_name(int ch);
int sldsl_len(const char *s);
int sldsl_eq(const char *a, const char *b);
int sldsl_n_eq(const char *a, const char *b, int n);
void sldsl_zero(void *ptr, int size);
void sldsl_copy(char *dst, int dst_size, const char *src);
void sldsl_copy_len(char *dst, int dst_size, const char *src, int len);
void sldsl_join2(char *dst, int dst_size, const char *a, const char *b);
void sldsl_trim_bounds(const char *s, int len, int *out_start, int *out_len);
void sldsl_trim_copy(char *dst, int dst_size, const char *s, int len);
int sldsl_first_word_len(const char *s);
int sldsl_find_matching_rparen(const char *s, int lp);
int sldsl_find_char_top(const char *s, char target);
int sldsl_strip_comment(char *line);
int sldsl_indent_of(const char *line);
int sldsl_has_suffix_colon(char *line);
void sldsl_remove_suffix_colon(char *line);
int sldsl_split_top_ws(const char *s, char out[][SLDSL_TEXT_SIZE], int max);
void sldsl_make_pos_key(char *dst, int dst_size, int pos_idx);
void sldsl_msg1(char *dst, int dst_size, const char *a);
void sldsl_msg2(char *dst, int dst_size, const char *a, const char *b);
void sldsl_msg3(char *dst, int dst_size, const char *a, const char *b, const char *c);
void sldsl_emit(SlDslEmitFn emit, void *user, const char *s);
void sldsl_emit_char(SlDslEmitFn emit, void *user, char ch);
void sldsl_emit_int(SlDslEmitFn emit, void *user, int value);
void sldsl_emit_int_pad3(SlDslEmitFn emit, void *user, int value);
void sldsl_emit_indent(SlDslEmitFn emit, void *user, int depth);
void sldsl_emit_lf(SlDslEmitFn emit, void *user);
int sldsl_spec_has_positional(const SlDslStmtSpec *spec, const char *name);
int sldsl_is_action_property(const char *name);
int sldsl_internal_sanity(void);

#endif
