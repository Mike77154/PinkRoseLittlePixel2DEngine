#include "lumi.h"

static int fail_if(int cond)
{
    return cond ? 1 : 0;
}

int main(void)
{
    lumi_stream st;
    lumi_store store;
    lumi_value v;
    lumi_span sp;
    lumi_error errors[4];
    lumi_error_sink sink;
    lumi_u32 out;
    int rc;

    lumi_stream_init(&st, "ab\n", 3u);
    if (fail_if(lumi_stream_next(&st) != 'a')) return 1;
    if (fail_if(lumi_stream_next(&st) != 'b')) return 1;
    if (fail_if(lumi_stream_next(&st) != '\n')) return 1;
    if (fail_if(st.line != 2u)) return 1;

    lumi_store_init(&store);
    rc = lumi_store_set(&store, lumi_slice_from_cstr("x"), lumi_value_i32(7));
    if (fail_if(rc != LUMI_OK)) return 1;
    rc = lumi_store_get(&store, lumi_slice_from_cstr("x"), &v);
    if (fail_if(rc != LUMI_OK)) return 1;
    if (fail_if(v.type != (lumi_u8)LUMI_TYPE_I32)) return 1;
    if (fail_if(v.as.i32 != 7)) return 1;

    sp = lumi_span_from_line_col(3u, 4u, 2u);
    if (fail_if(!lumi_span_is_valid(sp))) return 1;
    if (fail_if(lumi_span_len(sp) != 2u)) return 1;

    lumi_error_sink_init(&sink, errors, 4u);
    rc = lumi_error_push(&sink, LUMI_ERR_PARSE, (lumi_u8)LUMI_SEV_WARN, 1u, sp, lumi_slice_from_cstr("x"));
    if (fail_if(rc != LUMI_OK)) return 1;
    if (fail_if(sink.len != 1u)) return 1;

    rc = lumi_u32_add_checked(2u, 3u, &out);
    if (fail_if(rc != LUMI_OK)) return 1;
    if (fail_if(out != 5u)) return 1;
    if (fail_if(!lumi_opcode_is_branch((lumi_u8)LUMI_OP_JUMP))) return 1;

    return 0;
}
