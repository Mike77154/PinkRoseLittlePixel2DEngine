#include "symtab.h"

void gk_symtab_init(GK_Symtab *tab)
{
    int i;
    tab->count = 0;
    for (i = 0; i < GK_MAX_CONSTS; ++i) tab->names[i] = 0;
}

int gk_symtab_intern(GK_Symtab *tab, const char *name)
{
    int i;
    if (!tab || !name) return -1;
    for (i = 0; i < tab->count; ++i)
    {
        if (gk_streq(tab->names[i], name)) return i;
    }
    if (tab->count >= GK_MAX_CONSTS) return -1;
    tab->names[tab->count] = name;
    tab->count += 1;
    return tab->count - 1;
}

const char *gk_symtab_get(const GK_Symtab *tab, int id)
{
    if (!tab || id < 0 || id >= tab->count) return 0;
    return tab->names[id];
}
