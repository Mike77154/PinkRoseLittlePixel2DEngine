#ifndef GK_ERROR_H
#define GK_ERROR_H

#include "gk_types.h"

typedef struct GK_Error
{
    int  code;
    char message[GK_MAX_ERRORS];
} GK_Error;

void gk_error_clear(GK_Error *error);
void gk_error_set(GK_Error *error, int code, const char *message);

#endif
