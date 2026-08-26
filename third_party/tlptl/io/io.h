#ifndef GK_IO_H
#define GK_IO_H

#include "common.h"

int gk_io_read_file(const char *path, char *out_buffer, int capacity, GK_Error *error);
int gk_io_write_file(const char *path, const char *data, int length, GK_Error *error);

#endif
