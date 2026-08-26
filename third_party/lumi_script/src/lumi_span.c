#include "lumi_span.h"

lumi_pos lumi_pos_make(lumi_u32 offset, lumi_u32 line, lumi_u32 col)
{
    lumi_pos p;
    p.offset = offset;
    p.line = line;
    p.col = col;
    return p;
}

lumi_span lumi_span_make(lumi_pos start, lumi_pos end)
{
    lumi_span s;
    s.start = start;
    s.end = end;
    return s;
}

lumi_span lumi_span_from_line_col(lumi_u32 line, lumi_u32 col, lumi_u32 len)
{
    lumi_pos a;
    lumi_pos b;
    a = lumi_pos_make(0u, line, col);
    b = lumi_pos_make(len, line, col + len);
    return lumi_span_make(a, b);
}

lumi_span lumi_span_from_bounds(lumi_u32 start_offset,
                                lumi_u32 start_line,
                                lumi_u32 start_col,
                                lumi_u32 end_offset,
                                lumi_u32 end_line,
                                lumi_u32 end_col)
{
    lumi_pos a;
    lumi_pos b;
    a = lumi_pos_make(start_offset, start_line, start_col);
    b = lumi_pos_make(end_offset, end_line, end_col);
    return lumi_span_make(a, b);
}

lumi_span lumi_span_invalid(void)
{
    lumi_pos p;
    p = lumi_pos_make(0u, 0u, 0u);
    return lumi_span_make(p, p);
}

lumi_bool lumi_span_is_valid(lumi_span s)
{
    if (s.start.line == 0u) return LUMI_FALSE;
    if (s.start.col == 0u) return LUMI_FALSE;
    if (s.end.line < s.start.line) return LUMI_FALSE;
    if (s.end.line == s.start.line && s.end.col < s.start.col) return LUMI_FALSE;
    return LUMI_TRUE;
}

lumi_u32 lumi_span_len(lumi_span s)
{
    if (s.end.offset >= s.start.offset) return s.end.offset - s.start.offset;
    if (s.end.line == s.start.line && s.end.col >= s.start.col) return s.end.col - s.start.col;
    return 0u;
}

lumi_span lumi_span_join(lumi_span a, lumi_span b)
{
    lumi_span out;
    if (!lumi_span_is_valid(a)) return b;
    if (!lumi_span_is_valid(b)) return a;
    out = a;
    if (b.start.line < out.start.line ||
        (b.start.line == out.start.line && b.start.col < out.start.col)) {
        out.start = b.start;
    }
    if (b.end.line > out.end.line ||
        (b.end.line == out.end.line && b.end.col > out.end.col)) {
        out.end = b.end;
    }
    return out;
}
