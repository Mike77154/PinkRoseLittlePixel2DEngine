#include "lumi_polysym.h"

void lumi_polysym_init(lumi_polysym* ps, lumi_poly_entry* items, lumi_u16 cap)
{
    ps->items = items;
    ps->cap = cap;
    ps->len = 0u;
}

void lumi_polysym_reset(lumi_polysym* ps)
{
    if (ps != 0) ps->len = 0u;
}

int lumi_polysym_add(lumi_polysym* ps, lumi_slice name, lumi_u16 min_args, lumi_u16 max_args, lumi_u32 type_mask, lumi_u16 payload)
{
    lumi_u16 i;
    if (ps == 0 || ps->items == 0) return LUMI_ERR_BAD_ARG;
    for (i = 0u; i < ps->len; i = (lumi_u16)(i + 1u)) {
        if (lumi_slice_eq(ps->items[i].name, name) &&
            ps->items[i].min_args == min_args &&
            ps->items[i].max_args == max_args &&
            ps->items[i].type_mask == type_mask) {
            ps->items[i].payload = payload;
            return LUMI_OK;
        }
    }
    if (ps->len >= ps->cap) return LUMI_ERR_OOM;
    i = ps->len;
    ps->items[i].name = name;
    ps->items[i].min_args = min_args;
    ps->items[i].max_args = max_args;
    ps->items[i].type_mask = type_mask;
    ps->items[i].payload = payload;
    ps->len = (lumi_u16)(ps->len + 1u);
    return LUMI_OK;
}

int lumi_polysym_resolve(const lumi_polysym* ps, lumi_slice name, lumi_u16 argc, lumi_u32 type_mask, lumi_u16* out_payload)
{
    lumi_u16 i;
    lumi_u16 best;
    lumi_bool found;
    if (ps == 0 || ps->items == 0) return LUMI_ERR_BAD_ARG;
    best = 0u;
    found = LUMI_FALSE;
    for (i = 0u; i < ps->len; i = (lumi_u16)(i + 1u)) {
        const lumi_poly_entry* e;
        e = &ps->items[i];
        if (!lumi_slice_eq(e->name, name)) continue;
        if (argc < e->min_args) continue;
        if (e->max_args != 0xFFFFu && argc > e->max_args) continue;
        if (e->type_mask != 0u && type_mask != 0u && (e->type_mask & type_mask) == 0u) continue;
        if (!found || e->min_args >= ps->items[best].min_args) {
            best = i;
            found = LUMI_TRUE;
        }
    }
    if (!found) return LUMI_ERR_NOT_FOUND;
    if (out_payload != 0) *out_payload = ps->items[best].payload;
    return LUMI_OK;
}
