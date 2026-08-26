#ifndef LUMI_IO_H
#define LUMI_IO_H

#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_io {
    lumi_log_fn       out;
    void*             out_user;
    lumi_emit_fn      emit;
    void*             emit_user;
    lumi_read_file_fn read_file;
    void*             read_file_user;
} lumi_io;

void lumi_io_init(lumi_io* io);
int  lumi_io_write(lumi_io* io, const char* data, lumi_u32 len);
int  lumi_io_write_cstr(lumi_io* io, const char* text);
int  lumi_io_write_slice(lumi_io* io, lumi_slice text);
int  lumi_io_read_file(lumi_io* io, const char* path, char* out_buf, lumi_u32 out_cap, lumi_u32* out_len);
int  lumi_io_read_file_stdio(void* user, const char* path, char* out_buf, lumi_u32 out_cap, lumi_u32* out_len);
void lumi_io_log_stdio(void* user, int level, const char* msg, lumi_u32 len);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_IO_H */
