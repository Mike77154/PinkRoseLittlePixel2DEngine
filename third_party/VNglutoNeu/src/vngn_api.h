#ifndef VNGN_API_H
#define VNGN_API_H

#include "vngn_vm.h"

int vngn_api_bind_statement_alias(VngnBindings *bindings,
                                  VngnSymtab *symtab,
                                  VngnArena *arena,
                                  const char *alias,
                                  VngnOpcode op);

int vngn_api_bind_native_name(VngnBindings *bindings,
                              VngnSymtab *symtab,
                              VngnArena *arena,
                              const char *name,
                              VngnNativeFn fn,
                              void *user);

int vngn_api_native_print(struct VngnVm *vm, const char *args, void *user);

#endif
