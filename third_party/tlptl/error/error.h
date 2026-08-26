#ifndef GK_ERROR_H
#define GK_ERROR_H

typedef struct GK_Error
{
    int         line;
    int         column;
    char        message[256];
} GK_Error;

void gk_error_set(GK_Error *error, int line, int column, const char *fmt, const char *a, const char *b);

#endif
