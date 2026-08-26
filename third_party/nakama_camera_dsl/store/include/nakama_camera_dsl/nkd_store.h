#ifndef NKD_STORE_H
#define NKD_STORE_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nkd_store_entry_s {
    int used;
    int kind;
    nkd_fx value;
    char name[NKD_MAX_IDENT + 1];
} nkd_store_entry;

typedef struct nkd_store_s {
    nkd_store_entry entries[NKD_MAX_SYMBOLS];
    int count;
} nkd_store;

NKD_API void nkd_store_init(nkd_store *store);
NKD_API int nkd_store_find(const nkd_store *store, const char *name, int kind);
NKD_API int nkd_store_put(nkd_store *store, const char *name, int kind, nkd_fx value);
NKD_API int nkd_store_get(const nkd_store *store, const char *name, int kind, nkd_fx *out_value);

#ifdef __cplusplus
}
#endif

#endif
