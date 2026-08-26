#ifndef ATLN_SYMTAB_H
#define ATLN_SYMTAB_H

#include "atln_arena.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_Symbol {
    int id;
    ATLN_Span name;
    struct ATLN_Symbol *next;
} ATLN_Symbol;

typedef struct ATLN_Symtab {
    ATLN_Symbol *first;
    ATLN_Symbol *last;
    int count;
} ATLN_Symtab;

void atln_symtab_init(ATLN_Symtab *symtab);
int atln_symtab_intern(ATLN_Symtab *symtab, ATLN_Arena *arena, ATLN_Span name);
int atln_symtab_find(const ATLN_Symtab *symtab, ATLN_Span name);
ATLN_Span atln_symtab_name(const ATLN_Symtab *symtab, int symbol_id);

#ifdef __cplusplus
}
#endif

#endif
