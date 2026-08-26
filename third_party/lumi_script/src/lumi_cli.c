#include "lumi_cli.h"
#include "lumi_io.h"

static void cli_log(void* user, int level, const char* msg, lumi_u32 len)
{
    const lumi_cli_io* io;
    LUMI_UNUSED(level);
    io = (const lumi_cli_io*)user;
    if (io != 0 && io->out != 0) io->out(io->out_user, LUMI_LOG_INFO, msg, len);
}

static int cli_emit(void* user, const char* data, lumi_u32 len)
{
    const lumi_cli_io* io;
    io = (const lumi_cli_io*)user;
    if (io == 0 || io->out == 0) return LUMI_ERR_BAD_ARG;
    io->out(io->out_user, LUMI_LOG_INFO, data, len);
    return LUMI_OK;
}

static int arg_eq(const char* a, const char* b)
{
    return lumi_slice_eq_cstr(lumi_slice_from_cstr(a), b) ? 1 : 0;
}

static void program_buffers_from_cli(const lumi_cli_buffers* bufs, lumi_program_buffers* pb)
{
    pb->nodes = bufs->nodes;
    pb->nodes_cap = bufs->nodes_cap;
    pb->lists = bufs->lists;
    pb->lists_cap = bufs->lists_cap;
    pb->symbols = bufs->symbols;
    pb->symbols_cap = bufs->symbols_cap;
    pb->ir = bufs->ir;
    pb->ir_cap = bufs->ir_cap;
    pb->code = bufs->code;
    pb->code_cap = bufs->code_cap;
    pb->consts = bufs->consts;
    pb->consts_cap = bufs->consts_cap;
}

int lumi_cli_run(int argc,
                 const char** argv,
                 const lumi_cli_io* io,
                 const lumi_cli_buffers* bufs,
                 lumi_runtime* rt)
{
    const char* src;
    const char* file_path;
    const char* entry;
    const char* target_name;
    lumi_u32 src_len;
    lumi_u32 file_len;
    int do_transpile;
    int i;
    int rc;
    lumi_program_buffers pb;
    lumi_program program;
    lumi_compile_options opt;
    lumi_compile_stats stats;
    lumi_u8 target;

    if (io == 0 || bufs == 0 || rt == 0) return LUMI_ERR_BAD_ARG;
    src = 0;
    file_path = 0;
    entry = "Main";
    target_name = "canon";
    src_len = 0u;
    file_len = 0u;
    do_transpile = 0;

    i = 1;
    while (i < argc) {
        if (arg_eq(argv[i], "--src") && i + 1 < argc) {
            src = argv[i + 1];
            src_len = lumi_cstr_len32(src);
            i = i + 2;
        } else if (arg_eq(argv[i], "--file") && i + 1 < argc) {
            file_path = argv[i + 1];
            i = i + 2;
        } else if (arg_eq(argv[i], "--run") && i + 1 < argc) {
            entry = argv[i + 1];
            i = i + 2;
        } else if (arg_eq(argv[i], "--transpile") && i + 1 < argc) {
            do_transpile = 1;
            target_name = argv[i + 1];
            i = i + 2;
        } else if (arg_eq(argv[i], "--strict")) {
            i = i + 1;
        } else {
            i = i + 1;
        }
    }

    if (file_path != 0) {
        if (io->read_file == 0 || bufs->file_buf == 0) {
            cli_log((void*)io, LUMI_LOG_ERROR, "cli: file input requires read_file callback\n", 44u);
            return LUMI_ERR_BAD_ARG;
        }
        {
            lumi_io local_io;
            lumi_io_init(&local_io);
            local_io.read_file = io->read_file;
            local_io.read_file_user = io->read_file_user;
            rc = lumi_io_read_file(&local_io, file_path, bufs->file_buf, bufs->file_buf_cap, &file_len);
            if (rc != LUMI_OK) return rc;
        }
        src = bufs->file_buf;
        src_len = file_len;
    }
    if (src == 0) {
        cli_log((void*)io, LUMI_LOG_ERROR, "cli: pass --src or --file\n", 25u);
        return LUMI_ERR_BAD_ARG;
    }

    program_buffers_from_cli(bufs, &pb);
    lumi_program_init(&program, &pb);
    lumi_compile_options_default(&opt);
    opt.log = cli_log;
    opt.log_user = (void*)io;
    i = 1;
    while (i < argc) {
        if (arg_eq(argv[i], "--strict")) opt.parse_mode = (lumi_u8)LUMI_PARSE_STRICT;
        i = i + 1;
    }
    rc = lumi_compile_source(src, src_len, bufs->tokens, bufs->tokens_cap, &program, &opt, &stats);
    if (rc != LUMI_OK) return rc;
    LUMI_UNUSED(stats);
    lumi_rt_mount(rt, &program);
    lumi_stdlib_install(rt, 0);
    if (do_transpile) {
        target = lumi_transpile_target_from_cstr(target_name);
        return lumi_transpile_program(&program, target, cli_emit, (void*)io);
    }
    return lumi_rt_run(rt, lumi_slice_from_cstr(entry));
}
