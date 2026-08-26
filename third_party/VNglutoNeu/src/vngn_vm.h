#ifndef VNGN_VM_H
#define VNGN_VM_H

#include "vngn_runtime.h"

typedef struct VngnVar {
    int name_sym;
    long value;
} VngnVar;

typedef struct VngnVm {
    const VngnProgram *program;
    VngnSymtab *symtab;
    VngnBindings *bindings;
    VngnRuntimeApi runtime;
    int ip;
    int halted;
    int call_stack[256];
    int call_sp;
    VngnVar vars[VNGN_MAX_VARS];
    int var_count;
} VngnVm;

void vngn_vm_init(VngnVm *vm,
                  const VngnProgram *program,
                  VngnSymtab *symtab,
                  VngnBindings *bindings,
                  const VngnRuntimeApi *runtime_api);

int vngn_vm_run(VngnVm *vm);

#endif
