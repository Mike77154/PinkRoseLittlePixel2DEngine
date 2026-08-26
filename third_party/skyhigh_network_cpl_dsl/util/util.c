#include "util.h"

#include <string.h>

int util_streq(const char *a, const char *b)
{
    if (a == (const char *)0 || b == (const char *)0) {
        return 0;
    }
    return strcmp(a, b) == 0;
}

int util_starts_with(const char *text, const char *prefix)
{
    size_t n;
    if (text == (const char *)0 || prefix == (const char *)0) {
        return 0;
    }
    n = strlen(prefix);
    return strncmp(text, prefix, n) == 0;
}
