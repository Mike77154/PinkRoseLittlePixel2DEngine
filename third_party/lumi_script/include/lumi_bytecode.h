#ifndef LUMI_BYTECODE_H
#define LUMI_BYTECODE_H

#include "lumi_ir.h"
#include "lumi_opcodes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_bc_instr {
    lumi_u8    op;
    lumi_u8    flags;
    lumi_u16   a;
    lumi_u32   x;
    lumi_u32   y;
    lumi_id    node;
    lumi_slice text;
} lumi_bc_instr;

typedef struct lumi_bytecode {
    lumi_bc_instr* code;
    lumi_u16       cap;
    lumi_u16       len;
    lumi_value*    consts;
    lumi_u16       consts_cap;
    lumi_u16       consts_len;
} lumi_bytecode;

void lumi_bytecode_init(lumi_bytecode* bc,
                        lumi_bc_instr* code,
                        lumi_u16 code_cap,
                        lumi_value* consts,
                        lumi_u16 consts_cap);
void lumi_bytecode_reset(lumi_bytecode* bc);
int  lumi_bytecode_emit(lumi_bytecode* bc, lumi_u8 op, lumi_id node, lumi_slice text, lumi_u32 x, lumi_u32 y, lumi_u16* out_pc);
int  lumi_bytecode_patch_x(lumi_bytecode* bc, lumi_u16 pc, lumi_u32 x);
int  lumi_bytecode_patch_y(lumi_bytecode* bc, lumi_u16 pc, lumi_u32 y);
int  lumi_bytecode_from_ir(lumi_bytecode* bc, const lumi_ir* ir, const lumi_ast* ast, lumi_symtab* symtab);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_BYTECODE_H */
