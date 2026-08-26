#ifndef LUMI_IR_H
#define LUMI_IR_H

#include "lumi_symtab.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_ir_op {
    LUMI_IR_NOP = 0,
    LUMI_IR_BLOCK,
    LUMI_IR_EVENT,
    LUMI_IR_STMT,
    LUMI_IR_RET,
    LUMI_IR_END
} lumi_ir_op;

typedef struct lumi_ir_instr {
    lumi_u8    op;
    lumi_u8    kind;
    lumi_u16   flags;
    lumi_id    node;
    lumi_slice text;
    lumi_u32   aux;
} lumi_ir_instr;

typedef struct lumi_ir {
    lumi_ir_instr* code;
    lumi_u16       cap;
    lumi_u16       len;
} lumi_ir;

void lumi_ir_init(lumi_ir* ir, lumi_ir_instr* buf, lumi_u16 cap);
void lumi_ir_reset(lumi_ir* ir);
int  lumi_ir_emit(lumi_ir* ir, lumi_u8 op, lumi_u8 kind, lumi_id node, lumi_slice text, lumi_u32 aux, lumi_u16* out_pc);
int  lumi_ir_from_ast(lumi_ir* ir, const lumi_ast* ast);
const char* lumi_ir_op_name(lumi_u8 op);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_IR_H */
