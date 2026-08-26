#include "symtab.h"

#include <string.h>

static unsigned long symtab_hash_bytes(const char *text, int length)
{
    unsigned long hash;
    int i;

    hash = 5381u;
    for (i = 0; i < length; ++i) {
        hash = ((hash << 5u) + hash) ^ (unsigned long)(unsigned char)text[i];
    }
    return hash;
}

void symtab_init(Symtab *symtab, Arena *arena)
{
    symtab->arena = arena;
    symtab->count = 1;
    symtab->entries[0].hash = 0u;
    symtab->entries[0].text = "";
    symtab->entries[0].length = 0;
}

int symtab_intern_n(Symtab *symtab, const char *text, int length)
{
    unsigned long hash;
    int i;
    char *copy;

    if (text == (const char *)0 || length <= 0) {
        return 0;
    }

    hash = symtab_hash_bytes(text, length);

    for (i = 1; i < symtab->count; ++i) {
        if (symtab->entries[i].hash == hash &&
            symtab->entries[i].length == length &&
            strncmp(symtab->entries[i].text, text, (size_t)length) == 0 &&
            symtab->entries[i].text[length] == '\0') {
            return i;
        }
    }

    if (symtab->count >= CPL_MAX_SYMBOLS) {
        return 0;
    }

    copy = arena_strdup_n(symtab->arena, text, (size_t)length);
    if (copy == (char *)0) {
        return 0;
    }

    symtab->entries[symtab->count].hash = hash;
    symtab->entries[symtab->count].text = copy;
    symtab->entries[symtab->count].length = length;
    ++symtab->count;
    return symtab->count - 1;
}

int symtab_intern(Symtab *symtab, const char *text)
{
    return symtab_intern_n(symtab, text, (int)strlen(text));
}

const char *symtab_get(const Symtab *symtab, int symbol_id)
{
    if (symbol_id < 0 || symbol_id >= symtab->count) {
        return "";
    }
    return symtab->entries[symbol_id].text;
}
