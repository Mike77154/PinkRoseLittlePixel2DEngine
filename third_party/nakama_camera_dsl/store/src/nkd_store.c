#include <string.h>
#include "nakama_camera_dsl/nkd_store.h"
#include "nakama_camera_dsl/nkd_common.h"

void nkd_store_init(nkd_store *store)
{
    if (store == 0) {
        return;
    }
    memset(store, 0, sizeof(*store));
}

int nkd_store_find(const nkd_store *store, const char *name, int kind)
{
    int i;
    if (store == 0 || name == 0) {
        return -1;
    }
    for (i = 0; i < store->count; ++i) {
        if (store->entries[i].used && store->entries[i].kind == kind && nkd_text_eq(store->entries[i].name, name)) {
            return i;
        }
    }
    return -1;
}

int nkd_store_put(nkd_store *store, const char *name, int kind, nkd_fx value)
{
    int i;
    if (store == 0 || name == 0) {
        return -1;
    }
    i = nkd_store_find(store, name, kind);
    if (i >= 0) {
        store->entries[i].value = value;
        return i;
    }
    if (store->count >= NKD_MAX_SYMBOLS) {
        return -1;
    }
    i = store->count;
    store->entries[i].used = 1;
    store->entries[i].kind = kind;
    store->entries[i].value = value;
    nkd_text_copy(store->entries[i].name, NKD_MAX_IDENT + 1, name);
    store->count += 1;
    return i;
}

int nkd_store_get(const nkd_store *store, const char *name, int kind, nkd_fx *out_value)
{
    int i;
    if (out_value != 0) {
        *out_value = 0;
    }
    i = nkd_store_find(store, name, kind);
    if (i < 0) {
        return 0;
    }
    if (out_value != 0) {
        *out_value = store->entries[i].value;
    }
    return 1;
}
