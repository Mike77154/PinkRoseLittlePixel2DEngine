#include "sldsl_internal.h"

void sldsl_value_none(SlDslValue *value)
{
    if (value == 0) return;
    sldsl_zero(value, (int)sizeof(*value));
    value->kind = SLDSL_VALUE_NONE;
}

void sldsl_value_int(SlDslValue *value, int n)
{
    if (value == 0) return;
    sldsl_value_none(value);
    value->kind = SLDSL_VALUE_INT;
    value->int_value = n;
}

void sldsl_value_bool(SlDslValue *value, int b)
{
    if (value == 0) return;
    sldsl_value_none(value);
    value->kind = SLDSL_VALUE_BOOL;
    value->int_value = b ? 1 : 0;
}

void sldsl_value_text(SlDslValue *value, const char *text, int kind)
{
    if (value == 0) return;
    sldsl_value_none(value);
    value->kind = kind;
    sldsl_copy(value->text, SLDSL_TEXT_SIZE, text != 0 ? text : "");
}
