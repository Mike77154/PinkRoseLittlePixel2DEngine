#include "common.h"

#include <stdio.h>
#include <string.h>

void gk_error_set(GK_Error *error, int line, int column, const char *fmt, const char *a, const char *b)
{
    if (!error)
    {
        return;
    }

    error->line = line;
    error->column = column;
    if (!fmt)
    {
        error->message[0] = '\0';
        return;
    }
    sprintf(error->message, fmt, a ? a : "", b ? b : "");
}

int gk_streq(const char *a, const char *b)
{
    if (!a || !b)
    {
        return 0;
    }
    return strcmp(a, b) == 0;
}

int gk_strneq(const char *a, const char *b, int len)
{
    if (!a || !b)
    {
        return 0;
    }
    return strncmp(a, b, (size_t)len) == 0 && b[len] == '\0';
}

int gk_is_true_name(const char *text)
{
    return gk_streq(text, "true") || gk_streq(text, "yes") || gk_streq(text, "on");
}

int gk_is_false_name(const char *text)
{
    return gk_streq(text, "false") || gk_streq(text, "no") || gk_streq(text, "off");
}

int gk_value_truthy(const GK_Value *value)
{
    if (!value)
    {
        return 0;
    }
    switch (value->kind)
    {
        case GK_VALUE_BOOL: return value->int_value != 0;
        case GK_VALUE_INT: return value->int_value != 0;
        case GK_VALUE_STRING:
        case GK_VALUE_IDENT: return value->str_value && value->str_value[0] != '\0';
        default: return 0;
    }
}

int gk_value_is_number(const GK_Value *value)
{
    if (!value)
    {
        return 0;
    }
    return value->kind == GK_VALUE_INT || value->kind == GK_VALUE_BOOL;
}

long gk_value_as_long(const GK_Value *value)
{
    if (!value)
    {
        return 0;
    }
    switch (value->kind)
    {
        case GK_VALUE_INT:
        case GK_VALUE_BOOL:
            return value->int_value;
        default:
            return 0;
    }
}
