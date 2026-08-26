#include "gk_value.h"
#include "gk_common.h"

void gk_value_none(GK_Value *v)
{
    if (v == 0) return;
    v->kind = GK_VALUE_NONE;
    v->int_value = 0;
    gk_copy_text(v->text, sizeof(v->text), "");
}

void gk_value_bool(GK_Value *v, int b)
{
    if (v == 0) return;
    v->kind = GK_VALUE_BOOL;
    v->int_value = b ? 1 : 0;
    gk_copy_text(v->text, sizeof(v->text), "");
}

void gk_value_int(GK_Value *v, long n)
{
    if (v == 0) return;
    v->kind = GK_VALUE_INT;
    v->int_value = n;
    gk_copy_text(v->text, sizeof(v->text), "");
}

void gk_value_text(GK_Value *v, const char *s)
{
    if (v == 0) return;
    v->kind = GK_VALUE_TEXT;
    v->int_value = 0;
    gk_copy_text(v->text, sizeof(v->text), s);
}

int gk_value_equals(const GK_Value *a, const GK_Value *b)
{
    if (a == 0 || b == 0) return GK_FALSE;
    if (a->kind != b->kind) return GK_FALSE;
    if (a->kind == GK_VALUE_TEXT) return gk_text_eq(a->text, b->text);
    return (a->int_value == b->int_value) ? GK_TRUE : GK_FALSE;
}
