#ifndef LUMI_SYMTAB_H
#define LUMI_SYMTAB_H

#include "lumi_ast.h"
#include "lumi_value.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_symbol_kind {
    LUMI_SYM_NONE = 0,
    LUMI_SYM_BLOCK,
    LUMI_SYM_EVENT,
    LUMI_SYM_VAR,
    LUMI_SYM_COMMAND,
    LUMI_SYM_TYPE
} lumi_symbol_kind;

typedef struct lumi_symbol {
    lumi_slice name;
    lumi_u8    kind;
    lumi_u8    type;
    lumi_u16   flags;
    lumi_id    node;
    lumi_u32   aux;
} lumi_symbol;

typedef struct lumi_symtab {
    lumi_symbol* items;
    lumi_u16     cap;
    lumi_u16     len;
} lumi_symtab;

void lumi_symtab_init(lumi_symtab* st, lumi_symbol* items, lumi_u16 cap);
void lumi_symtab_reset(lumi_symtab* st);
int  lumi_symtab_add(lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u8 type, lumi_id node, lumi_u16* out_index);
int  lumi_symtab_find(const lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u16* out_index);
int  lumi_symtab_set_aux(lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u32 aux);
int  lumi_symtab_build_from_ast(lumi_symtab* st, const lumi_ast* ast);
const char* lumi_symbol_kind_name(lumi_u8 kind);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_SYMTAB_H */
