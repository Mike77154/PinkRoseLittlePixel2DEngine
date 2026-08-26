#ifndef LUMI_VM_H
#define LUMI_VM_H

#include "lumi_program.h"

#ifdef __cplusplus
extern "C" {
#endif

struct lumi_runtime;

typedef struct lumi_loop_frame {
    lumi_u32 begin_pc;
    lumi_u32 remaining;
} lumi_loop_frame;

typedef struct lumi_vm {
    const lumi_program* program;
    lumi_u32 ip;
    lumi_u32 entry_pc;
    lumi_u32 steps;
    lumi_u8  running;
    lumi_u8  has_return;
    lumi_u16 call_count;
    lumi_u16 loop_count;
    lumi_u32 calls[LUMI_MAX_CALL_FRAMES];
    lumi_loop_frame loops[LUMI_MAX_LOOP_FRAMES];
    lumi_value return_value;
} lumi_vm;

void lumi_vm_init(lumi_vm* vm);
void lumi_vm_reset(lumi_vm* vm);
int  lumi_vm_run(lumi_vm* vm, struct lumi_runtime* rt, const lumi_program* program, lumi_slice entry_name);
int  lumi_vm_run_pc(lumi_vm* vm, struct lumi_runtime* rt, const lumi_program* program, lumi_u32 pc);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_VM_H */
