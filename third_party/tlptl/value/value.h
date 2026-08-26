#ifndef GK_VALUE_H
#define GK_VALUE_H

typedef enum GK_ValueKind
{
    GK_VALUE_NONE = 0,
    GK_VALUE_STRING,
    GK_VALUE_INT,
    GK_VALUE_BOOL,
    GK_VALUE_IDENT
} GK_ValueKind;

typedef struct GK_Value
{
    GK_ValueKind kind;
    long         int_value;
    const char  *str_value;
} GK_Value;

int  gk_is_true_name(const char *text);
int  gk_is_false_name(const char *text);
int  gk_value_truthy(const GK_Value *value);
int  gk_value_is_number(const GK_Value *value);
long gk_value_as_long(const GK_Value *value);

#endif
