#ifndef NKD_IO_H
#define NKD_IO_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_io_read_file(const char *path, char *out_text, int out_cap, int *out_size);
NKD_API int nkd_io_write_text_file(const char *path, const char *text);

#ifdef __cplusplus
}
#endif

#endif
