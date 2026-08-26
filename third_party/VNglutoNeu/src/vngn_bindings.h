#ifndef VNGN_BINDINGS_H
#define VNGN_BINDINGS_H

#include "vngn_symtab.h"

struct VngnVm;
typedef int (*VngnNativeFn)(struct VngnVm *vm, const char *args, void *user);

typedef struct VngnStmtAlias {
    int alias_sym;
    VngnOpcode op;
} VngnStmtAlias;

typedef struct VngnNativeBinding {
    int name_sym;
    VngnNativeFn fn;
    void *user;
} VngnNativeBinding;

typedef struct VngnBindings {
    VngnStmtAlias aliases[VNGN_MAX_BINDINGS];
    int alias_count;
    VngnNativeBinding natives[VNGN_MAX_NATIVE_BINDINGS];
    int native_count;
} VngnBindings;

void vngn_bindings_init(VngnBindings *bindings);
int vngn_bind_statement(VngnBindings *bindings, int alias_sym, VngnOpcode op);
VngnOpcode vngn_resolve_statement(const VngnBindings *bindings, int alias_sym);
int vngn_bind_native(VngnBindings *bindings, int name_sym, VngnNativeFn fn, void *user);
VngnNativeBinding *vngn_find_native(VngnBindings *bindings, int name_sym);
int vngn_seed_default_aliases(VngnBindings *bindings, VngnSymtab *symtab);

#endif
