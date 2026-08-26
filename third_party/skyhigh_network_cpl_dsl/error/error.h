#ifndef CPL_ERROR_H
#define CPL_ERROR_H

#include <stddef.h>

void error_clear(char *buffer, size_t buffer_cap);
void error_set(char *buffer, size_t buffer_cap, const char *message);

#endif
