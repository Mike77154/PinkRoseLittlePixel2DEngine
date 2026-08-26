#ifndef GS_SYMTAB_H
#define GS_SYMTAB_H

#include "gs_cfg.h"
#include "gs_types.h"

typedef enum GsSymKind
{
    GS_SYM_USER = 0,
    GS_SYM_KEYWORD,
    GS_SYM_PROP,
    GS_SYM_UNIT,
    GS_SYM_CMD,
    GS_SYM_TAG
} GsSymKind;

typedef struct GsSymEntry
{
    gs_u32 hash;
    gs_u16 off;
    gs_u16 len;
    gs_u16 id;
    gs_u8  used;
    gs_u8  kind;
} GsSymEntry;

typedef struct GsSymtab
{
    GsSymEntry slots[GS_MAX_SYMBOLS];
    char       strpool[GS_MAX_STRPOOL];
    gs_u16     offsets[GS_MAX_SYMBOLS];
    gs_u16     lengths[GS_MAX_SYMBOLS];
    gs_u16     str_used;
    gs_u16     count;
} GsSymtab;

void gs_symtab_init(GsSymtab *st);
gs_u16 gs_sym_intern(GsSymtab *st, const char *s, gs_u16 len, gs_u8 kind);
gs_u16 gs_sym_lookup(GsSymtab *st, const char *s, gs_u16 len);
const char *gs_sym_cstr(const GsSymtab *st, gs_u16 id);
gs_u16 gs_sym_len(const GsSymtab *st, gs_u16 id);

#endif
