#include "store.h"

void gk_store_init(GK_Store *store)
{
    store->count = 0;
}

int gk_store_set(GK_Store *store, const char *key, const GK_Value *value)
{
    int i;
    if (!store || !key || !value) return GK_ERROR;
    for (i = 0; i < store->count; ++i)
    {
        if (gk_streq(store->entries[i].key, key))
        {
            store->entries[i].value = *value;
            return GK_OK;
        }
    }
    if (store->count >= GK_MAX_PROPERTIES) return GK_ERROR;
    store->entries[store->count].key = key;
    store->entries[store->count].value = *value;
    store->count += 1;
    return GK_OK;
}

int gk_store_get(const GK_Store *store, const char *key, GK_Value *out_value)
{
    int i;
    if (!store || !key || !out_value) return 0;
    for (i = 0; i < store->count; ++i)
    {
        if (gk_streq(store->entries[i].key, key))
        {
            *out_value = store->entries[i].value;
            return 1;
        }
    }
    return 0;
}
