#include <string.h>
#include "gs_diag.h"
#include "gs_symtab.h"

static gs_u32 gs_hash_bytes(const char *s, gs_u16 len)
{
    gs_u32 h;
    gs_u16 i;

    h = 2166136261ul;
    for (i = 0; i < len; ++i)
    {
        h ^= (gs_u8)s[i];
        h *= 16777619ul;
    }
    if (h == 0ul)
        h = 1ul;
    return h;
}

void gs_symtab_init(GsSymtab *st)
{
    gs_u16 i;

    st->str_used = 0;
    st->count = 0;
    for (i = 0; i < GS_MAX_SYMBOLS; ++i)
    {
        st->slots[i].hash = 0ul;
        st->slots[i].off = 0;
        st->slots[i].len = 0;
        st->slots[i].id = 0;
        st->slots[i].used = 0;
        st->slots[i].kind = 0;
        st->offsets[i] = 0;
        st->lengths[i] = 0;
    }
    st->strpool[0] = '\0';
}

gs_u16 gs_sym_lookup(GsSymtab *st, const char *s, gs_u16 len)
{
    gs_u32 h;
    gs_u16 start;
    gs_u16 idx;

    h = gs_hash_bytes(s, len);
    start = (gs_u16)(h % GS_MAX_SYMBOLS);
    idx = start;

    do
    {
        GsSymEntry *e;
        e = &st->slots[idx];
        if (!e->used)
            return GS_INVALID_U16;

        if (e->hash == h && e->len == len)
        {
            if (memcmp(st->strpool + e->off, s, (size_t)len) == 0)
                return e->id;
        }

        idx = (gs_u16)((idx + 1u) % GS_MAX_SYMBOLS);
    } while (idx != start);

    return GS_INVALID_U16;
}

gs_u16 gs_sym_intern(GsSymtab *st, const char *s, gs_u16 len, gs_u8 kind)
{
    gs_u16 found;
    gs_u32 h;
    gs_u16 start;
    gs_u16 idx;
    gs_u16 id;
    GsSymEntry *e;

    found = gs_sym_lookup(st, s, len);
    if (found != GS_INVALID_U16)
        return found;

    if (st->count >= GS_MAX_SYMBOLS)
        return GS_INVALID_U16;

    if ((gs_u32)st->str_used + (gs_u32)len + 1ul > GS_MAX_STRPOOL)
        return GS_INVALID_U16;

    h = gs_hash_bytes(s, len);
    start = (gs_u16)(h % GS_MAX_SYMBOLS);
    idx = start;

    do
    {
        e = &st->slots[idx];
        if (!e->used)
            break;
        idx = (gs_u16)((idx + 1u) % GS_MAX_SYMBOLS);
    } while (idx != start);

    if (e->used)
        return GS_INVALID_U16;

    id = st->count;

    memcpy(st->strpool + st->str_used, s, (size_t)len);
    st->strpool[st->str_used + len] = '\0';

    e->hash = h;
    e->off = st->str_used;
    e->len = len;
    e->id = id;
    e->used = 1;
    e->kind = kind;

    st->offsets[id] = st->str_used;
    st->lengths[id] = len;

    st->str_used = (gs_u16)(st->str_used + len + 1u);
    st->count = (gs_u16)(st->count + 1u);

    return id;
}

const char *gs_sym_cstr(const GsSymtab *st, gs_u16 id)
{
    if (id == GS_INVALID_U16 || id >= st->count)
        return "";
    return st->strpool + st->offsets[id];
}

gs_u16 gs_sym_len(const GsSymtab *st, gs_u16 id)
{
    if (id == GS_INVALID_U16 || id >= st->count)
        return 0;
    return st->lengths[id];
}
