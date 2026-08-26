#include "store.h"

void store_init(Store *store)
{
    store->count = 0;
}

int store_set(Store *store, int key_sym, const CplValue *value)
{
    int i;
    for (i = 0; i < store->count; ++i) {
        if (store->entries[i].key_sym == key_sym) {
            store->entries[i].value = *value;
            return 1;
        }
    }
    if (store->count >= CPL_STORE_MAX) {
        return 0;
    }
    store->entries[store->count].key_sym = key_sym;
    store->entries[store->count].value = *value;
    ++store->count;
    return 1;
}

const CplValue *store_get(const Store *store, int key_sym)
{
    int i;
    for (i = 0; i < store->count; ++i) {
        if (store->entries[i].key_sym == key_sym) {
            return &store->entries[i].value;
        }
    }
    return (const CplValue *)0;
}
