#ifndef CPL_STORE_H
#define CPL_STORE_H

#include "value.h"

#define CPL_STORE_MAX 64

typedef struct StoreEntry {
    int key_sym;
    CplValue value;
} StoreEntry;

typedef struct Store {
    StoreEntry entries[CPL_STORE_MAX];
    int count;
} Store;

void store_init(Store *store);
int store_set(Store *store, int key_sym, const CplValue *value);
const CplValue *store_get(const Store *store, int key_sym);

#endif
