#include "nakama_camera_dsl/nkd_stream.h"

void nkd_stream_init(nkd_stream *s, const char *text)
{
    if (s == 0) {
        return;
    }
    s->text = text == 0 ? "" : text;
    s->pos = 0;
    s->line = 1;
    s->column = 1;
}

int nkd_stream_peek(const nkd_stream *s)
{
    if (s == 0 || s->text == 0) {
        return 0;
    }
    return (unsigned char) s->text[s->pos];
}

int nkd_stream_next(nkd_stream *s)
{
    int c;
    if (s == 0 || s->text == 0) {
        return 0;
    }
    c = (unsigned char) s->text[s->pos];
    if (c == 0) {
        return 0;
    }
    s->pos += 1;
    if (c == '\n') {
        s->line += 1;
        s->column = 1;
    } else {
        s->column += 1;
    }
    return c;
}

int nkd_stream_done(const nkd_stream *s)
{
    return nkd_stream_peek(s) == 0;
}
