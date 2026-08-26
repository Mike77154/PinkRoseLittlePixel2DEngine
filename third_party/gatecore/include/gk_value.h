#ifndef GK_VALUE_H
#define GK_VALUE_H

#include "gk_types.h"

typedef enum GK_ValueKind
{
    GK_VALUE_NONE = 0,
    GK_VALUE_BOOL,
    GK_VALUE_INT,
    GK_VALUE_TEXT
} GK_ValueKind;

typedef struct GK_Value
{
    int  kind;
    long int_value;
    char text[GK_MAX_TEXT];
} GK_Value;

void gk_value_none(GK_Value *v);
void gk_value_bool(GK_Value *v, int b);
void gk_value_int(GK_Value *v, long n);
void gk_value_text(GK_Value *v, const char *s);
int  gk_value_equals(const GK_Value *a, const GK_Value *b);

#endif
