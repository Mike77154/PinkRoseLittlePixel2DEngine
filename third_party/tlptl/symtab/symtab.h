#ifndef GK_SYMTAB_H
#define GK_SYMTAB_H

#include "common.h"

typedef struct GK_Symtab { const char *names[GK_MAX_CONSTS]; int count; } GK_Symtab;
void gk_symtab_init(GK_Symtab *tab);
int gk_symtab_intern(GK_Symtab *tab, const char *name);
const char *gk_symtab_get(const GK_Symtab *tab, int id);

#endif
