#ifndef LUMI_REGISTRY_H
#define LUMI_REGISTRY_H

#include "lumi_ast.h"
#include "lumi_polysym.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

struct lumi_runtime;

typedef int (*lumi_cmd_fn)(void* user,
                           struct lumi_runtime* rt,
                           const lumi_slice* argv,
                           lumi_u16 argc,
                           lumi_id action_stmt);

typedef struct lumi_binding {
    lumi_slice name;
    lumi_u16   min_args;
    lumi_u16   max_args;
    lumi_cmd_fn fn;
    void*      user;
    lumi_u16   flags;
} lumi_binding;

typedef struct lumi_registry {
    lumi_binding   bindings[LUMI_MAX_BINDINGS];
    lumi_u16       binding_count;
    lumi_poly_entry poly_entries[LUMI_MAX_POLYSYMS];
    lumi_polysym   polysym;
} lumi_registry;

void lumi_registry_init(lumi_registry* r);
void lumi_registry_reset(lumi_registry* r);
int  lumi_registry_bind_ex(lumi_registry* r,
                           lumi_slice name,
                           lumi_u16 min_args,
                           lumi_u16 max_args,
                           lumi_cmd_fn fn,
                           void* user,
                           lumi_u16 flags);
int  lumi_registry_bind(lumi_registry* r,
                        const char* name,
                        lumi_u16 name_len,
                        lumi_cmd_fn fn,
                        void* user);
int  lumi_registry_find(const lumi_registry* r, lumi_slice name, lumi_u16 argc, lumi_u16* out_index);
int  lumi_registry_call(lumi_registry* r,
                        struct lumi_runtime* rt,
                        lumi_slice name,
                        const lumi_slice* argv,
                        lumi_u16 argc,
                        lumi_id action_stmt);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_REGISTRY_H */
