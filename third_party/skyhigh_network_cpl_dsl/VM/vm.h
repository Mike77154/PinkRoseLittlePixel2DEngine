#ifndef CPL_VM_H
#define CPL_VM_H

#include "bytecode.h"
#include "runtime.h"

int vm_load(const Bytecode *bc, Runtime *runtime, char *error, size_t error_cap);

#endif
