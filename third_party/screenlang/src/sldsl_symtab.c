#include "sldsl_internal.h"

void sldsl_symtab_init(SlDslSymtab *symtab)
{
    if (symtab == 0) return;
    sldsl_zero(symtab, (int)sizeof(*symtab));
}

int sldsl_symtab_find(const SlDslSymtab *symtab, const char *name, int kind)
{
    int i;
    if (symtab == 0 || name == 0) return -1;
    for (i = 0; i < symtab->symbol_count; ++i) {
        if (symtab->symbols[i].kind == kind && sldsl_eq(symtab->symbols[i].name, name)) return i;
    }
    return -1;
}

int sldsl_symtab_add(SlDslSymtab *symtab, const char *name, int kind, int index)
{
    int found;
    int idx;
    if (symtab == 0 || name == 0 || name[0] == '\0') return SLDSL_ERR;
    found = sldsl_symtab_find(symtab, name, kind);
    if (found >= 0) return found;
    if (symtab->symbol_count >= SLDSL_MAX_SYMBOLS) return SLDSL_ERR_CAPACITY;
    idx = symtab->symbol_count;
    ++symtab->symbol_count;
    sldsl_zero(&symtab->symbols[idx], (int)sizeof(symtab->symbols[idx]));
    sldsl_copy(symtab->symbols[idx].name, SLDSL_NAME_SIZE, name);
    symtab->symbols[idx].kind = kind;
    symtab->symbols[idx].index = index;
    return idx;
}
