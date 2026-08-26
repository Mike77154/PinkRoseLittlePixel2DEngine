#ifndef GK_STREAM_H
#define GK_STREAM_H

typedef struct GK_Stream
{
    const char *data;
    int length;
    int position;
} GK_Stream;

void gk_stream_init(GK_Stream *stream, const char *data, int length);
int  gk_stream_eof(const GK_Stream *stream);
int  gk_stream_peek(const GK_Stream *stream);
int  gk_stream_next(GK_Stream *stream);

#endif
