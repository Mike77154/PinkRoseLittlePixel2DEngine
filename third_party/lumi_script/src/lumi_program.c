#include "lumi_program.h"

void lumi_program_init(lumi_program* p, const lumi_program_buffers* b)
{
    lumi_ast_init(&p->ast, b->nodes, b->nodes_cap, b->lists, b->lists_cap);
    lumi_symtab_init(&p->symbols, b->symbols, b->symbols_cap);
    lumi_ir_init(&p->ir, b->ir, b->ir_cap);
    lumi_bytecode_init(&p->bytecode, b->code, b->code_cap, b->consts, b->consts_cap);
    p->entry_name = lumi_slice_from_parts(0, 0u);
    p->generation = 0u;
}

void lumi_program_reset(lumi_program* p)
{
    if (p == 0) return;
    lumi_ast_reset(&p->ast);
    lumi_symtab_reset(&p->symbols);
    lumi_ir_reset(&p->ir);
    lumi_bytecode_reset(&p->bytecode);
    p->entry_name = lumi_slice_from_parts(0, 0u);
    p->generation = p->generation + 1u;
}

static int find_pc_by_kind(const lumi_program* p, lumi_slice name, lumi_u8 kind, lumi_u32* out_pc)
{
    lumi_u16 idx;
    int rc;
    if (p == 0 || out_pc == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_symtab_find(&p->symbols, name, kind, &idx);
    if (rc != LUMI_OK) return rc;
    *out_pc = p->symbols.items[idx].aux;
    return LUMI_OK;
}

int lumi_program_find_block_pc(const lumi_program* p, lumi_slice name, lumi_u32* out_pc)
{
    return find_pc_by_kind(p, name, (lumi_u8)LUMI_SYM_BLOCK, out_pc);
}

int lumi_program_find_event_pc(const lumi_program* p, lumi_slice name, lumi_u32* out_pc)
{
    return find_pc_by_kind(p, name, (lumi_u8)LUMI_SYM_EVENT, out_pc);
}

int lumi_program_default_entry(const lumi_program* p, lumi_slice preferred, lumi_slice* out_entry)
{
    lumi_u16 i;
    if (p == 0 || out_entry == 0) return LUMI_ERR_BAD_ARG;
    if (!lumi_slice_is_empty(preferred)) {
        *out_entry = preferred;
        return LUMI_OK;
    }
    if (!lumi_slice_is_empty(p->entry_name)) {
        *out_entry = p->entry_name;
        return LUMI_OK;
    }
    for (i = 0u; i < p->symbols.len; i = (lumi_u16)(i + 1u)) {
        if (p->symbols.items[i].kind == (lumi_u8)LUMI_SYM_BLOCK) {
            if (lumi_slice_eq_cstr(p->symbols.items[i].name, "Main")) {
                *out_entry = p->symbols.items[i].name;
                return LUMI_OK;
            }
        }
    }
    for (i = 0u; i < p->symbols.len; i = (lumi_u16)(i + 1u)) {
        if (p->symbols.items[i].kind == (lumi_u8)LUMI_SYM_BLOCK) {
            *out_entry = p->symbols.items[i].name;
            return LUMI_OK;
        }
    }
    return LUMI_ERR_NOT_FOUND;
}

void lumi_program_set_entry(lumi_program* p, lumi_slice entry)
{
    if (p != 0) p->entry_name = entry;
}
