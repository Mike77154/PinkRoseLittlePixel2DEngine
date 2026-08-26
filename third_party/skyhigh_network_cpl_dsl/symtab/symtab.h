#ifndef CPL_SYMTAB_H
#define CPL_SYMTAB_H

#include "arena.h"

#define CPL_MAX_SYMBOLS 2048

typedef struct SymbolEntry {
    unsigned long hash;
    const char *text;
    int length;
} SymbolEntry;

typedef struct Symtab {
    Arena *arena;
    SymbolEntry entries[CPL_MAX_SYMBOLS];
    int count;
} Symtab;

void symtab_init(Symtab *symtab, Arena *arena);
int symtab_intern(Symtab *symtab, const char *text);
int symtab_intern_n(Symtab *symtab, const char *text, int length);
const char *symtab_get(const Symtab *symtab, int symbol_id);

#endif
