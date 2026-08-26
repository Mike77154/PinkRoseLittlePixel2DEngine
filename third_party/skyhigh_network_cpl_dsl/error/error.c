#include "error.h"

#include <string.h>

void error_clear(char *buffer, size_t buffer_cap)
{
    if (buffer_cap > 0u) {
        buffer[0] = '\0';
    }
}

void error_set(char *buffer, size_t buffer_cap, const char *message)
{
    if (buffer_cap == 0u) {
        return;
    }
    strncpy(buffer, message, buffer_cap - 1u);
    buffer[buffer_cap - 1u] = '\0';
}
