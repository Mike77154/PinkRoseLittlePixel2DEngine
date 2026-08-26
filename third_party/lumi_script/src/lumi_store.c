#include "lumi_store.h"

void lumi_store_init(lumi_store* st)
{
    if (st == 0) return;
    st->cap = (lumi_u16)LUMI_MAX_STORE;
    st->len = 0u;
}

void lumi_store_reset(lumi_store* st)
{
    if (st == 0) return;
    st->len = 0u;
}

int lumi_store_find(const lumi_store* st, lumi_slice key, lumi_u16* out_index)
{
    lumi_u16 i;
    if (st == 0) return LUMI_ERR_BAD_ARG;
    for (i = 0u; i < st->len; i = (lumi_u16)(i + 1u)) {
        if (lumi_slice_eq(st->items[i].key, key)) {
            if (out_index != 0) *out_index = i;
            return LUMI_OK;
        }
    }
    return LUMI_ERR_NOT_FOUND;
}

int lumi_store_set(lumi_store* st, lumi_slice key, lumi_value value)
{
    lumi_u16 i;
    int rc;
    if (st == 0) return LUMI_ERR_BAD_ARG;
    if (lumi_slice_is_empty(key)) return LUMI_ERR_BAD_ARG;
    rc = lumi_store_find(st, key, &i);
    if (rc == LUMI_OK) {
        st->items[i].value = value;
        return LUMI_OK;
    }
    if (st->len >= st->cap) return LUMI_ERR_OOM;
    i = st->len;
    st->items[i].key = key;
    st->items[i].value = value;
    st->items[i].flags = 0u;
    st->len = (lumi_u16)(st->len + 1u);
    return LUMI_OK;
}

int lumi_store_get(const lumi_store* st, lumi_slice key, lumi_value* out_value)
{
    lumi_u16 i;
    int rc;
    if (out_value == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_store_find(st, key, &i);
    if (rc != LUMI_OK) return rc;
    *out_value = st->items[i].value;
    return LUMI_OK;
}

lumi_bool lumi_store_has(const lumi_store* st, lumi_slice key)
{
    return (lumi_store_find(st, key, 0) == LUMI_OK) ? LUMI_TRUE : LUMI_FALSE;
}

int lumi_store_remove(lumi_store* st, lumi_slice key)
{
    lumi_u16 i;
    int rc;
    if (st == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_store_find(st, key, &i);
    if (rc != LUMI_OK) return rc;
    while ((lumi_u16)(i + 1u) < st->len) {
        st->items[i] = st->items[i + 1u];
        i = (lumi_u16)(i + 1u);
    }
    st->len = (lumi_u16)(st->len - 1u);
    return LUMI_OK;
}
