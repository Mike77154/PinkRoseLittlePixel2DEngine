#include "lumi_build.h"

const char* lumi_build_name(void)
{
    return LUMI_BUILD_NAME;
}

const char* lumi_build_version(void)
{
    return LUMI_BUILD_VERSION;
}

const char* lumi_build_standard(void)
{
    return "C89 bounded-memory fixed-point core";
}

static int emit_cap(lumi_emit_fn emit, void* user, const char* name, lumi_u32 value)
{
    char buf[24];
    int rc;
    rc = lumi_emit_cstr(emit, user, name); if (rc != LUMI_OK) return rc;
    rc = lumi_emit_cstr(emit, user, "="); if (rc != LUMI_OK) return rc;
    lumi_u32_to_cstr(value, buf, (lumi_u16)sizeof(buf));
    rc = lumi_emit_cstr(emit, user, buf); if (rc != LUMI_OK) return rc;
    return lumi_emit_nl(emit, user);
}

int lumi_build_emit_caps(lumi_emit_fn emit, void* user)
{
    int rc;
    if (emit == 0) return LUMI_ERR_BAD_ARG;
    rc = emit_cap(emit, user, "LUMI_MAX_TOKENS", (lumi_u32)LUMI_MAX_TOKENS); if (rc != LUMI_OK) return rc;
    rc = emit_cap(emit, user, "LUMI_MAX_NODES", (lumi_u32)LUMI_MAX_NODES); if (rc != LUMI_OK) return rc;
    rc = emit_cap(emit, user, "LUMI_MAX_LIST_NODES", (lumi_u32)LUMI_MAX_LIST_NODES); if (rc != LUMI_OK) return rc;
    rc = emit_cap(emit, user, "LUMI_MAX_SYMBOLS", (lumi_u32)LUMI_MAX_SYMBOLS); if (rc != LUMI_OK) return rc;
    rc = emit_cap(emit, user, "LUMI_MAX_IR", (lumi_u32)LUMI_MAX_IR); if (rc != LUMI_OK) return rc;
    rc = emit_cap(emit, user, "LUMI_MAX_BYTECODE", (lumi_u32)LUMI_MAX_BYTECODE); if (rc != LUMI_OK) return rc;
    return LUMI_OK;
}
