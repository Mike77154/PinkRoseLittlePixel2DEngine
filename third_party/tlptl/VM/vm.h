#ifndef GK_VM_H
#define GK_VM_H

#include "runtime.h"

typedef struct GK_VM
{
    int last_pc;
} GK_VM;

void gk_vm_init(GK_VM *vm);
int  gk_vm_run_event(GK_VM *vm, GK_Runtime *runtime, const GK_BoundProgram *bound, const char *object_name, const char *event_name, GK_Error *error);

#endif
