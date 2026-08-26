#include "lumi_registry.h"

void lumi_registry_init(lumi_registry* r)
{
    if (r == 0) return;
    r->binding_count = 0u;
    lumi_polysym_init(&r->polysym, r->poly_entries, (lumi_u16)LUMI_MAX_POLYSYMS);
}

void lumi_registry_reset(lumi_registry* r)
{
    if (r == 0) return;
    r->binding_count = 0u;
    lumi_polysym_reset(&r->polysym);
}

int lumi_registry_bind_ex(lumi_registry* r,
                          lumi_slice name,
                          lumi_u16 min_args,
                          lumi_u16 max_args,
                          lumi_cmd_fn fn,
                          void* user,
                          lumi_u16 flags)
{
    lumi_u16 i;
    int rc;
    if (r == 0 || fn == 0) return LUMI_ERR_BAD_ARG;
    for (i = 0u; i < r->binding_count; i = (lumi_u16)(i + 1u)) {
        if (lumi_slice_eq(r->bindings[i].name, name) &&
            r->bindings[i].min_args == min_args &&
            r->bindings[i].max_args == max_args) {
            r->bindings[i].fn = fn;
            r->bindings[i].user = user;
            r->bindings[i].flags = flags;
            return LUMI_OK;
        }
    }
    if (r->binding_count >= (lumi_u16)LUMI_MAX_BINDINGS) return LUMI_ERR_OOM;
    i = r->binding_count;
    r->bindings[i].name = name;
    r->bindings[i].min_args = min_args;
    r->bindings[i].max_args = max_args;
    r->bindings[i].fn = fn;
    r->bindings[i].user = user;
    r->bindings[i].flags = flags;
    r->binding_count = (lumi_u16)(r->binding_count + 1u);
    rc = lumi_polysym_add(&r->polysym, name, min_args, max_args, 0u, i);
    if (rc != LUMI_OK) return rc;
    return LUMI_OK;
}

int lumi_registry_bind(lumi_registry* r,
                       const char* name,
                       lumi_u16 name_len,
                       lumi_cmd_fn fn,
                       void* user)
{
    return lumi_registry_bind_ex(r, lumi_slice_from_parts(name, name_len), 0u, 0xFFFFu, fn, user, 0u);
}

int lumi_registry_find(const lumi_registry* r, lumi_slice name, lumi_u16 argc, lumi_u16* out_index)
{
    if (r == 0) return LUMI_ERR_BAD_ARG;
    return lumi_polysym_resolve(&r->polysym, name, argc, 0u, out_index);
}

int lumi_registry_call(lumi_registry* r,
                       struct lumi_runtime* rt,
                       lumi_slice name,
                       const lumi_slice* argv,
                       lumi_u16 argc,
                       lumi_id action_stmt)
{
    lumi_u16 index;
    int rc;
    if (r == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_registry_find(r, name, argc, &index);
    if (rc != LUMI_OK) return rc;
    return r->bindings[index].fn(r->bindings[index].user, rt, argv, argc, action_stmt);
}
