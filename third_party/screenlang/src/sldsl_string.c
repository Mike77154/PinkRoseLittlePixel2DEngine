#include "sldsl_internal.h"

void sldsl_string_table_init(SlDslStringTable *table)
{
    if (table == 0) return;
    sldsl_zero(table, (int)sizeof(*table));
}

int sldsl_string_table_find(const SlDslStringTable *table, const char *text)
{
    int i;
    if (table == 0 || text == 0) return -1;
    for (i = 0; i < table->string_count; ++i) {
        if (sldsl_eq(table->strings[i], text)) return i;
    }
    return -1;
}

int sldsl_string_table_intern(SlDslStringTable *table, const char *text)
{
    int idx;
    if (table == 0 || text == 0) return SLDSL_ERR;
    idx = sldsl_string_table_find(table, text);
    if (idx >= 0) return idx;
    if (table->string_count >= SLDSL_MAX_INTERNED_STRINGS) return SLDSL_ERR_CAPACITY;
    idx = table->string_count;
    ++table->string_count;
    sldsl_copy(table->strings[idx], SLDSL_INTERN_TEXT_SIZE, text);
    return idx;
}
