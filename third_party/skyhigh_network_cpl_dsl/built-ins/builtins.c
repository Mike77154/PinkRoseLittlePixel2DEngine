#include "builtins.h"

#include <string.h>

int builtins_is_action_primitive(const char *text)
{
    if (text == (const char *)0) {
        return 0;
    }
    if (strncmp(text, "enter ", 6) == 0) {
        return 1;
    }
    if (strncmp(text, "exit ", 5) == 0) {
        return 1;
    }
    if (strchr(text, '.') != (const char *)0 && strchr(text, '=') != (const char *)0) {
        return 1;
    }
    return 0;
}
