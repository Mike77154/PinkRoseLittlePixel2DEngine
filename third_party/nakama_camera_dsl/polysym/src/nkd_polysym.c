#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_polysym_kind_from_text(const char *text)
{
    if (nkd_text_eq(text, "camera")) {
        return NKD_SYM_CAMERA;
    }
    if (nkd_text_eq(text, "var")) {
        return NKD_SYM_VAR;
    }
    return NKD_SYM_POLY;
}

int nkd_polysym_find_any(const nkd_program *p, const char *name)
{
    int i;
    if (p == 0 || name == 0) {
        return -1;
    }
    for (i = 0; i < p->symbol_count; ++i) {
        if (nkd_text_eq(p->symbols[i].name, name)) {
            return i;
        }
    }
    return -1;
}

int nkd_polysym_declare(nkd_program *p, const char *name, int kind)
{
    if (kind == NKD_SYM_POLY) {
        return nkd_symtab_find_or_add(p, name, NKD_SYM_POLY);
    }
    return nkd_symtab_find_or_add(p, name, kind);
}
