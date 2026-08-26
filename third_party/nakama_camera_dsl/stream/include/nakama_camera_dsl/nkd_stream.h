#ifndef NKD_STREAM_H
#define NKD_STREAM_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nkd_stream_s {
    const char *text;
    int pos;
    int line;
    int column;
} nkd_stream;

NKD_API void nkd_stream_init(nkd_stream *s, const char *text);
NKD_API int nkd_stream_peek(const nkd_stream *s);
NKD_API int nkd_stream_next(nkd_stream *s);
NKD_API int nkd_stream_done(const nkd_stream *s);

#ifdef __cplusplus
}
#endif

#endif
