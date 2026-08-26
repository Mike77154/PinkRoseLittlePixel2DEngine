#include "lumi.h"
#include <stdio.h>

static void host_log(void* user, int level, const char* msg, lumi_u32 len)
{
    LUMI_UNUSED(user);
    LUMI_UNUSED(level);
    fwrite(msg, 1u, (size_t)len, stdout);
}

int main(int argc, const char** argv)
{
    static lumi_token tokens[LUMI_MAX_TOKENS];
    static lumi_node nodes[LUMI_MAX_NODES];
    static lumi_list_node lists[LUMI_MAX_LIST_NODES];
    static lumi_symbol symbols[LUMI_MAX_SYMBOLS];
    static lumi_ir_instr ir[LUMI_MAX_IR];
    static lumi_bc_instr code[LUMI_MAX_BYTECODE];
    static lumi_value consts[LUMI_MAX_CONSTS];
    static char file_buf[32768];

    lumi_cli_io io;
    lumi_cli_buffers bufs;
    lumi_runtime rt;

    io.out = host_log;
    io.out_user = 0;
    io.read_file = 0;
    io.read_file_user = 0;

    bufs.tokens = tokens;
    bufs.tokens_cap = (lumi_u16)LUMI_MAX_TOKENS;
    bufs.nodes = nodes;
    bufs.nodes_cap = (lumi_u16)LUMI_MAX_NODES;
    bufs.lists = lists;
    bufs.lists_cap = (lumi_u16)LUMI_MAX_LIST_NODES;
    bufs.symbols = symbols;
    bufs.symbols_cap = (lumi_u16)LUMI_MAX_SYMBOLS;
    bufs.ir = ir;
    bufs.ir_cap = (lumi_u16)LUMI_MAX_IR;
    bufs.code = code;
    bufs.code_cap = (lumi_u16)LUMI_MAX_BYTECODE;
    bufs.consts = consts;
    bufs.consts_cap = (lumi_u16)LUMI_MAX_CONSTS;
    bufs.file_buf = file_buf;
    bufs.file_buf_cap = (lumi_u32)sizeof(file_buf);

    lumi_rt_init(&rt, host_log, 0);
    lumi_stdlib_install(&rt, 0);

    if (argc == 1) {
        const char* demo_argv[5];
        demo_argv[0] = argv[0];
        demo_argv[1] = "--src";
        demo_argv[2] =
            "app Demo\n"
            "scene Main\n"
            "begin\n"
            "  let ready = true\n"
            "  show text \"hola\"\n"
            "  if ready then button \"Ir\" -> go Next\n"
            "end\n"
            "scene Next\n"
            "begin\n"
            "  show text \"adios\"\n"
            "end\n";
        demo_argv[3] = "--run";
        demo_argv[4] = "Main";
        return lumi_cli_run(5, demo_argv, &io, &bufs, &rt);
    }
    return lumi_cli_run(argc, argv, &io, &bufs, &rt);
}
