#include "gk_store.h"
#include "gk_common.h"

static int gk_find_named(const GK_NamedValue *items, int count, const char *name)
{
    int i;
    for (i = 0; i < count; ++i) {
        if (items[i].used && gk_text_eq(items[i].name, name)) return i;
    }
    return -1;
}

void gk_store_init(GK_Store *store)
{
    if (store == 0) return;
    gk_zero(store, sizeof(*store));
}

int gk_store_add_item(GK_Store *store, const char *item)
{
    GK_Value v;
    if (store == 0 || gk_text_empty(item)) return GK_STATUS_BAD_ARG;
    if (gk_store_has_item(store, item)) return GK_STATUS_OK;
    if (store->inventory_count >= GK_MAX_INVENTORY) return GK_STATUS_FULL;
    gk_copy_text(store->inventory[store->inventory_count].name, GK_MAX_NAME, item);
    gk_value_bool(&v, GK_TRUE);
    store->inventory[store->inventory_count].value = v;
    store->inventory[store->inventory_count].used = GK_TRUE;
    store->inventory_count++;
    return GK_STATUS_OK;
}

int gk_store_has_item(const GK_Store *store, const char *item)
{
    if (store == 0 || gk_text_empty(item)) return GK_FALSE;
    return (gk_find_named(store->inventory, store->inventory_count, item) >= 0) ? GK_TRUE : GK_FALSE;
}

int gk_store_remove_item(GK_Store *store, const char *item)
{
    int idx;
    int i;
    if (store == 0 || gk_text_empty(item)) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->inventory, store->inventory_count, item);
    if (idx < 0) return GK_STATUS_NOT_FOUND;
    for (i = idx; i + 1 < store->inventory_count; ++i) store->inventory[i] = store->inventory[i + 1];
    store->inventory_count--;
    gk_zero(&store->inventory[store->inventory_count], sizeof(store->inventory[store->inventory_count]));
    return GK_STATUS_OK;
}

int gk_store_set_flag(GK_Store *store, const char *name, int value)
{
    int idx;
    if (store == 0 || gk_text_empty(name)) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->flags, store->flag_count, name);
    if (idx < 0) {
        if (store->flag_count >= GK_MAX_FLAGS) return GK_STATUS_FULL;
        idx = store->flag_count++;
        store->flags[idx].used = GK_TRUE;
        gk_copy_text(store->flags[idx].name, GK_MAX_NAME, name);
    }
    gk_value_bool(&store->flags[idx].value, value);
    return GK_STATUS_OK;
}

int gk_store_get_flag(const GK_Store *store, const char *name, int *out_value)
{
    int idx;
    if (out_value != 0) *out_value = GK_FALSE;
    if (store == 0 || gk_text_empty(name)) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->flags, store->flag_count, name);
    if (idx < 0) return GK_STATUS_NOT_FOUND;
    if (out_value != 0) *out_value = (int)store->flags[idx].value.int_value;
    return GK_STATUS_OK;
}

int gk_store_set_var(GK_Store *store, const char *name, const GK_Value *value)
{
    int idx;
    if (store == 0 || gk_text_empty(name) || value == 0) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->vars, store->var_count, name);
    if (idx < 0) {
        if (store->var_count >= GK_MAX_VARS) return GK_STATUS_FULL;
        idx = store->var_count++;
        store->vars[idx].used = GK_TRUE;
        gk_copy_text(store->vars[idx].name, GK_MAX_NAME, name);
    }
    store->vars[idx].value = *value;
    return GK_STATUS_OK;
}

int gk_store_get_var(const GK_Store *store, const char *name, GK_Value *out_value)
{
    int idx;
    if (out_value != 0) gk_value_none(out_value);
    if (store == 0 || gk_text_empty(name)) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->vars, store->var_count, name);
    if (idx < 0) return GK_STATUS_NOT_FOUND;
    if (out_value != 0) *out_value = store->vars[idx].value;
    return GK_STATUS_OK;
}

int gk_store_clear_var(GK_Store *store, const char *name)
{
    int idx;
    int i;
    if (store == 0 || gk_text_empty(name)) return GK_STATUS_BAD_ARG;
    idx = gk_find_named(store->vars, store->var_count, name);
    if (idx < 0) return GK_STATUS_NOT_FOUND;
    for (i = idx; i + 1 < store->var_count; ++i) store->vars[i] = store->vars[i + 1];
    store->var_count--;
    gk_zero(&store->vars[store->var_count], sizeof(store->vars[store->var_count]));
    return GK_STATUS_OK;
}
