#ifndef LUMI_PROGRAM_H
#define LUMI_PROGRAM_H

#include "lumi_bytecode.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_program_buffers {
    lumi_node*       nodes;
    lumi_u16         nodes_cap;
    lumi_list_node*  lists;
    lumi_u16         lists_cap;
    lumi_symbol*     symbols;
    lumi_u16         symbols_cap;
    lumi_ir_instr*   ir;
    lumi_u16         ir_cap;
    lumi_bc_instr*   code;
    lumi_u16         code_cap;
    lumi_value*      consts;
    lumi_u16         consts_cap;
} lumi_program_buffers;

typedef struct lumi_program {
    lumi_ast      ast;
    lumi_symtab   symbols;
    lumi_ir       ir;
    lumi_bytecode bytecode;
    lumi_slice    entry_name;
    lumi_u32      generation;
} lumi_program;

void lumi_program_init(lumi_program* p, const lumi_program_buffers* b);
void lumi_program_reset(lumi_program* p);
int  lumi_program_find_block_pc(const lumi_program* p, lumi_slice name, lumi_u32* out_pc);
int  lumi_program_find_event_pc(const lumi_program* p, lumi_slice name, lumi_u32* out_pc);
int  lumi_program_default_entry(const lumi_program* p, lumi_slice preferred, lumi_slice* out_entry);
void lumi_program_set_entry(lumi_program* p, lumi_slice entry);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_PROGRAM_H */
