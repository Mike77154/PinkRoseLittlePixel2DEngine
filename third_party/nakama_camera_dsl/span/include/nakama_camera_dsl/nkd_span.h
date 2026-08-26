#ifndef NKD_SPAN_H
#define NKD_SPAN_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nkd_span_s {
    int line;
    int column;
    int offset;
    int length;
} nkd_span;

NKD_API nkd_span nkd_span_make(int line, int column, int offset, int length);
NKD_API nkd_span nkd_span_none(void);
NKD_API int nkd_span_is_valid(nkd_span span);

#ifdef __cplusplus
}
#endif

#endif
