#ifndef VNGN_SYMTAB_H
#define VNGN_SYMTAB_H

#include "vngn_arena.h"
#include "vngn_catalog.h"

typedef struct VngnSymbol {
    const char *text;
    unsigned long hash;
} VngnSymbol;

typedef struct VngnSymtab {
    VngnArena *arena;
    VngnSymbol entries[VNGN_MAX_SYMBOLS];
    int count;
} VngnSymtab;

void vngn_symtab_init(VngnSymtab *tab, VngnArena *arena);
int vngn_symtab_intern_n(VngnSymtab *tab, const char *text, int len);
int vngn_symtab_intern(VngnSymtab *tab, const char *text);
const char *vngn_symtab_text(const VngnSymtab *tab, int sym);
void vngn_dump_symtab(FILE *out, const VngnSymtab *tab);

#endif
