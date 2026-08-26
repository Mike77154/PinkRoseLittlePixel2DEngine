#include "atln/atln_symtab.h"

void atln_symtab_init(ATLN_Symtab *symtab)
{
    if (symtab == 0) {
        return;
    }
    symtab->first = 0;
    symtab->last = 0;
    symtab->count = 0;
}

int atln_symtab_find(const ATLN_Symtab *symtab, ATLN_Span name)
{
    const ATLN_Symbol *it;
    if (symtab == 0) {
        return -1;
    }
    it = symtab->first;
    while (it != 0) {
        if (atln_span_eq(it->name, name)) {
            return it->id;
        }
        it = it->next;
    }
    return -1;
}

int atln_symtab_intern(ATLN_Symtab *symtab, ATLN_Arena *arena, ATLN_Span name)
{
    int existing;
    ATLN_Symbol *symbol;
    char *copy;
    if (symtab == 0 || arena == 0 || name.ptr == 0) {
        return -1;
    }
    existing = atln_symtab_find(symtab, name);
    if (existing >= 0) {
        return existing;
    }
    symbol = (ATLN_Symbol *) atln_arena_alloc_zero(arena, sizeof(ATLN_Symbol), sizeof(void *));
    if (symbol == 0) {
        return -1;
    }
    copy = atln_arena_span_copy0(arena, name);
    if (copy == 0) {
        return -1;
    }
    symbol->id = symtab->count;
    symbol->name.ptr = copy;
    symbol->name.len = name.len;
    symbol->next = 0;
    if (symtab->last == 0) {
        symtab->first = symbol;
        symtab->last = symbol;
    } else {
        symtab->last->next = symbol;
        symtab->last = symbol;
    }
    symtab->count = symtab->count + 1;
    return symbol->id;
}

ATLN_Span atln_symtab_name(const ATLN_Symtab *symtab, int symbol_id)
{
    const ATLN_Symbol *it;
    ATLN_Span empty;
    empty.ptr = 0;
    empty.len = 0;
    if (symtab == 0) {
        return empty;
    }
    it = symtab->first;
    while (it != 0) {
        if (it->id == symbol_id) {
            return it->name;
        }
        it = it->next;
    }
    return empty;
}
