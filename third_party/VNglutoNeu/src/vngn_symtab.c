#include "vngn_symtab.h"

static unsigned long vngn_hash_n(const char *text, int len)
{
    unsigned long hash;
    int i;

    hash = 2166136261UL;
    for (i = 0; i < len; ++i) {
        hash ^= (unsigned long)(unsigned char)text[i];
        hash *= 16777619UL;
    }
    return hash;
}

void vngn_symtab_init(VngnSymtab *tab, VngnArena *arena)
{
    tab->arena = arena;
    tab->count = 0;
}

int vngn_symtab_intern_n(VngnSymtab *tab, const char *text, int len)
{
    unsigned long hash;
    int i;
    char *copy;

    if (text == NULL || len < 0) {
        return VNGN_ERR;
    }

    hash = vngn_hash_n(text, len);

    for (i = 0; i < tab->count; ++i) {
        if (tab->entries[i].hash == hash &&
            (int)strlen(tab->entries[i].text) == len &&
            strncmp(tab->entries[i].text, text, (size_t)len) == 0) {
            return i;
        }
    }

    if (tab->count >= VNGN_MAX_SYMBOLS) {
        return VNGN_ERR;
    }

    copy = vngn_arena_strdup_n(tab->arena, text, len);
    if (copy == NULL) {
        return VNGN_ERR;
    }

    tab->entries[tab->count].text = copy;
    tab->entries[tab->count].hash = hash;
    tab->count += 1;
    return tab->count - 1;
}

int vngn_symtab_intern(VngnSymtab *tab, const char *text)
{
    if (text == NULL) {
        return VNGN_ERR;
    }
    return vngn_symtab_intern_n(tab, text, (int)strlen(text));
}

const char *vngn_symtab_text(const VngnSymtab *tab, int sym)
{
    if (sym < 0 || sym >= tab->count) {
        return NULL;
    }
    return tab->entries[sym].text;
}

void vngn_dump_symtab(FILE *out, const VngnSymtab *tab)
{
    int i;
    for (i = 0; i < tab->count; ++i) {
        fprintf(out, "%4d  %s\n", i, tab->entries[i].text);
    }
}
