#include "vngn_api.h"

int vngn_api_bind_statement_alias(VngnBindings *bindings,
                                  VngnSymtab *symtab,
                                  VngnArena *arena,
                                  const char *alias,
                                  VngnOpcode op)
{
    int sym;
    int len;
    char *buf;
    int i;

    len = (int)strlen(alias);
    buf = (char *)vngn_arena_alloc(arena, (long)len + 1L);
    if (buf == NULL) {
        return VNGN_ERR;
    }

    for (i = 0; i < len; ++i) {
        buf[i] = (char)tolower((unsigned char)alias[i]);
    }
    buf[len] = '\0';

    sym = vngn_symtab_intern_n(symtab, buf, len);
    if (sym < 0) {
        return VNGN_ERR;
    }

    return vngn_bind_statement(bindings, sym, op);
}

int vngn_api_bind_native_name(VngnBindings *bindings,
                              VngnSymtab *symtab,
                              VngnArena *arena,
                              const char *name,
                              VngnNativeFn fn,
                              void *user)
{
    int sym;
    int len;
    char *buf;
    int i;

    len = (int)strlen(name);
    buf = (char *)vngn_arena_alloc(arena, (long)len + 1L);
    if (buf == NULL) {
        return VNGN_ERR;
    }

    for (i = 0; i < len; ++i) {
        buf[i] = (char)tolower((unsigned char)name[i]);
    }
    buf[len] = '\0';

    sym = vngn_symtab_intern_n(symtab, buf, len);
    if (sym < 0) {
        return VNGN_ERR;
    }

    return vngn_bind_native(bindings, sym, fn, user);
}

int vngn_api_native_print(struct VngnVm *vm, const char *args, void *user)
{
    VNGN_UNUSED(vm);
    VNGN_UNUSED(user);
    printf("[NATIVE print] %s\n", args != NULL ? args : "");
    return VNGN_OK;
}
