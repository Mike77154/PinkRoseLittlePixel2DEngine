#include "lumi.h"

static lumi_u32 g_count;

static void test_log(void* user, int level, const char* msg, lumi_u32 len)
{
    LUMI_UNUSED(user);
    LUMI_UNUSED(level);
    LUMI_UNUSED(msg);
    g_count = g_count + len;
}

int main(void)
{
    static lumi_api_workspace ws;
    const char* src;
    int rc;
    lumi_value v;
    lumi_store local_store;
    lumi_error local_error;
    lumi_span local_span;

    g_count = 0u;
    lumi_api_init(&ws, test_log, 0);
    src =
        "app Smoke\n"
        "scene Main\n"
        "begin\n"
        "  let ready = true\n"
        "  show text \"ok\"\n"
        "  repeat 2 times\n"
        "  begin\n"
        "    show text \"tick\"\n"
        "  end\n"
        "end\n";
    rc = lumi_api_compile_and_run(&ws, src, lumi_cstr_len32(src), "Main");
    if (rc != LUMI_OK) return rc;
    rc = lumi_rt_get_var(&ws.runtime, lumi_slice_from_cstr("ready"), &v);
    if (rc != LUMI_OK) return rc;
    if (!lumi_value_truthy(v)) return 99;
    if (g_count == 0u) return 98;

    lumi_store_init(&local_store);
    rc = lumi_store_set(&local_store, lumi_slice_from_cstr("x"), lumi_value_u32(7u));
    if (rc != LUMI_OK) return rc;
    rc = lumi_store_get(&local_store, lumi_slice_from_cstr("x"), &v);
    if (rc != LUMI_OK) return rc;
    if (v.type != (lumi_u8)LUMI_TYPE_U32 || v.as.u32 != 7u) return 97;

    local_span = lumi_span_from_bounds(0u, 1u, 1u, 4u, 1u, 5u);
    lumi_error_init(&local_error);
    rc = lumi_error_set(&local_error, LUMI_ERR_PARSE, local_span, lumi_slice_from_cstr("sample"));
    if (rc != LUMI_ERR_PARSE) return 96;
    if (lumi_error_is_ok(&local_error)) return 95;
    if (!lumi_opcode_is_terminal((lumi_u8)LUMI_OP_END)) return 94;
    return 0;
}
