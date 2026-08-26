#ifndef NKD_SYMTAB_H
#define NKD_SYMTAB_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_symtab_reset(nkd_program *p);
NKD_API int nkd_symtab_find(const nkd_program *p, const char *name, int kind);
NKD_API int nkd_symtab_find_or_add(nkd_program *p, const char *name, int kind);
NKD_API int nkd_symtab_slot_count(const nkd_program *p, int kind);

#ifdef __cplusplus
}
#endif

#endif
