#include "stream.h"

void stream_init(CplStream *stream, const char *text)
{
    stream->text = text;
    stream->pos = 0;
    stream->line = 1;
    stream->column = 1;
}

int stream_peek(const CplStream *stream)
{
    if (stream->text == (const char *)0) {
        return 0;
    }
    return (unsigned char)stream->text[stream->pos];
}

int stream_advance(CplStream *stream)
{
    int ch;
    ch = stream_peek(stream);
    if (ch == 0) {
        return 0;
    }
    ++stream->pos;
    if (ch == '\n') {
        ++stream->line;
        stream->column = 1;
    } else {
        ++stream->column;
    }
    return ch;
}
