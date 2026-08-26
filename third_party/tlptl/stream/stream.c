#include "stream.h"

void gk_stream_init(GK_Stream *stream, const char *data, int length)
{
    stream->data = data;
    stream->length = length;
    stream->position = 0;
}

int gk_stream_eof(const GK_Stream *stream)
{
    return !stream || stream->position >= stream->length;
}

int gk_stream_peek(const GK_Stream *stream)
{
    if (gk_stream_eof(stream)) return 0;
    return stream->data[stream->position];
}

int gk_stream_next(GK_Stream *stream)
{
    int ch;
    if (gk_stream_eof(stream)) return 0;
    ch = stream->data[stream->position];
    stream->position += 1;
    return ch;
}
