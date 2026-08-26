#ifndef GK_STORE_H
#define GK_STORE_H

#include "gk_value.h"

typedef struct GK_NamedValue
{
    char name[GK_MAX_NAME];
    GK_Value value;
    int used;
} GK_NamedValue;

typedef struct GK_Store
{
    GK_NamedValue inventory[GK_MAX_INVENTORY];
    GK_NamedValue flags[GK_MAX_FLAGS];
    GK_NamedValue vars[GK_MAX_VARS];
    int inventory_count;
    int flag_count;
    int var_count;
} GK_Store;

void gk_store_init(GK_Store *store);
int  gk_store_add_item(GK_Store *store, const char *item);
int  gk_store_has_item(const GK_Store *store, const char *item);
int  gk_store_remove_item(GK_Store *store, const char *item);
int  gk_store_set_flag(GK_Store *store, const char *name, int value);
int  gk_store_get_flag(const GK_Store *store, const char *name, int *out_value);
int  gk_store_set_var(GK_Store *store, const char *name, const GK_Value *value);
int  gk_store_get_var(const GK_Store *store, const char *name, GK_Value *out_value);
int  gk_store_clear_var(GK_Store *store, const char *name);

#endif
