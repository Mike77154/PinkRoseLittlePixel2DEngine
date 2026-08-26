#include "lumi_stream.h"
#include "lumi_util.h"

void lumi_stream_init(lumi_stream* st, const char* src, lumi_u32 len)
{
    if (st == 0) return;
    st->src = src;
    st->len = len;
    st->pos = 0u;
    st->line = 1u;
    st->col = 1u;
}

lumi_bool lumi_stream_eof(const lumi_stream* st)
{
    if (st == 0 || st->src == 0) return LUMI_TRUE;
    return (st->pos >= st->len) ? LUMI_TRUE : LUMI_FALSE;
}

char lumi_stream_peek(const lumi_stream* st, lumi_u32 off)
{
    lumi_u32 p;
    if (st == 0 || st->src == 0) return '\0';
    p = st->pos + off;
    if (p >= st->len) return '\0';
    return st->src[p];
}

char lumi_stream_next(lumi_stream* st)
{
    char c;
    if (st == 0 || st->src == 0 || st->pos >= st->len) return '\0';
    c = st->src[st->pos];
    st->pos = st->pos + 1u;
    if (lumi_char_is_newline(c)) {
        st->line = st->line + 1u;
        st->col = 1u;
    } else {
        st->col = st->col + 1u;
    }
    return c;
}

lumi_bool lumi_stream_match(lumi_stream* st, char c)
{
    if (lumi_stream_peek(st, 0u) != c) return LUMI_FALSE;
    lumi_stream_next(st);
    return LUMI_TRUE;
}

lumi_span lumi_stream_span_here(const lumi_stream* st)
{
    lumi_pos a;
    lumi_pos b;
    if (st == 0) return lumi_span_invalid();
    a = lumi_pos_make(st->pos, st->line, st->col);
    b = lumi_pos_make(st->pos, st->line, st->col);
    return lumi_span_make(a, b);
}
