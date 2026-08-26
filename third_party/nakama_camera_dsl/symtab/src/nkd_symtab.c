#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_symtab_reset(nkd_program *p)
{
    if (p == 0) {
        return;
    }
    p->symbol_count = 0;
}

int nkd_symtab_find(const nkd_program *p, const char *name, int kind)
{
    int i;
    if (p == 0 || name == 0) {
        return -1;
    }
    for (i = 0; i < p->symbol_count; ++i) {
        if (p->symbols[i].kind == kind && nkd_text_eq(p->symbols[i].name, name)) {
            return i;
        }
    }
    return -1;
}

int nkd_symtab_slot_count(const nkd_program *p, int kind)
{
    int i;
    int count;
    if (p == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < p->symbol_count; ++i) {
        if (p->symbols[i].kind == kind) {
            count += 1;
        }
    }
    return count;
}

int nkd_symtab_find_or_add(nkd_program *p, const char *name, int kind)
{
    int found;
    int slot;
    nkd_symbol *sym;
    if (p == 0 || name == 0) {
        return -1;
    }
    found = nkd_symtab_find(p, name, kind);
    if (found >= 0) {
        return found;
    }
    if (p->symbol_count >= NKD_MAX_SYMBOLS) {
        nkd_set_error(p, "symbol table full near %s", name, 0);
        return -1;
    }
    slot = nkd_symtab_slot_count(p, kind);
    if (kind == NKD_SYM_CAMERA && slot >= NKD_MAX_CAMERAS) {
        nkd_set_error(p, "too many cameras near %s", name, 0);
        return -1;
    }
    if (kind == NKD_SYM_VAR && slot >= NKD_MAX_VARS) {
        nkd_set_error(p, "too many vars near %s", name, 0);
        return -1;
    }
    sym = &p->symbols[p->symbol_count];
    sym->kind = kind;
    sym->slot = slot;
    nkd_text_copy(sym->name, NKD_MAX_IDENT + 1, name);
    p->symbol_count += 1;
    return p->symbol_count - 1;
}
