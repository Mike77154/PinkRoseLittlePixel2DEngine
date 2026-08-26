#ifndef CPL_IO_H
#define CPL_IO_H

#include <stddef.h>

int io_read_file(const char *path, char *buffer, size_t capacity, char *error, size_t error_cap);

#endif
