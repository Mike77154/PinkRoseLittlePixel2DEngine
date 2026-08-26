#ifndef LUMI_SPAN_H
#define LUMI_SPAN_H

#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_pos {
    lumi_u32 offset;
    lumi_u32 line;
    lumi_u32 col;
} lumi_pos;

typedef struct lumi_span {
    lumi_pos start;
    lumi_pos end;
} lumi_span;

lumi_pos  lumi_pos_make(lumi_u32 offset, lumi_u32 line, lumi_u32 col);
lumi_span lumi_span_make(lumi_pos start, lumi_pos end);
lumi_span lumi_span_from_line_col(lumi_u32 line, lumi_u32 col, lumi_u32 len);
lumi_span lumi_span_from_bounds(lumi_u32 start_offset,
                                lumi_u32 start_line,
                                lumi_u32 start_col,
                                lumi_u32 end_offset,
                                lumi_u32 end_line,
                                lumi_u32 end_col);
lumi_span lumi_span_invalid(void);
lumi_bool lumi_span_is_valid(lumi_span s);
lumi_u32  lumi_span_len(lumi_span s);
lumi_span lumi_span_join(lumi_span a, lumi_span b);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_SPAN_H */
