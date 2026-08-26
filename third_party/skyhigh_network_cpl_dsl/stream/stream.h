#ifndef CPL_STREAM_H
#define CPL_STREAM_H

typedef struct CplStream {
    const char *text;
    int pos;
    int line;
    int column;
} CplStream;

void stream_init(CplStream *stream, const char *text);
int stream_peek(const CplStream *stream);
int stream_advance(CplStream *stream);

#endif
