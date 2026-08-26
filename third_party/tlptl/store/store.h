#ifndef GK_STORE_H
#define GK_STORE_H

#include "common.h"

typedef struct GK_StoreEntry { const char *key; GK_Value value; } GK_StoreEntry;
typedef struct GK_Store { GK_StoreEntry entries[GK_MAX_PROPERTIES]; int count; } GK_Store;
void gk_store_init(GK_Store *store);
int gk_store_set(GK_Store *store, const char *key, const GK_Value *value);
int gk_store_get(const GK_Store *store, const char *key, GK_Value *out_value);

#endif
