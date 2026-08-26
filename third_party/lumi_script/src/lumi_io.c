#include "lumi_io.h"
#include <stdio.h>

void lumi_io_init(lumi_io* io)
{
    if (io == 0) return;
    io->out = 0;
    io->out_user = 0;
    io->emit = 0;
    io->emit_user = 0;
    io->read_file = 0;
    io->read_file_user = 0;
}

int lumi_io_write(lumi_io* io, const char* data, lumi_u32 len)
{
    if (io == 0 || data == 0) return LUMI_ERR_BAD_ARG;
    if (io->emit != 0) return io->emit(io->emit_user, data, len);
    if (io->out != 0) {
        io->out(io->out_user, LUMI_LOG_INFO, data, len);
        return LUMI_OK;
    }
    return LUMI_ERR_BAD_ARG;
}

int lumi_io_write_cstr(lumi_io* io, const char* text)
{
    if (text == 0) return LUMI_ERR_BAD_ARG;
    return lumi_io_write(io, text, lumi_cstr_len32(text));
}

int lumi_io_write_slice(lumi_io* io, lumi_slice text)
{
    if (text.ptr == 0 && text.len != 0u) return LUMI_ERR_BAD_ARG;
    return lumi_io_write(io, text.ptr, (lumi_u32)text.len);
}

int lumi_io_read_file(lumi_io* io, const char* path, char* out_buf, lumi_u32 out_cap, lumi_u32* out_len)
{
    if (io == 0 || io->read_file == 0) return LUMI_ERR_BAD_ARG;
    return io->read_file(io->read_file_user, path, out_buf, out_cap, out_len);
}

int lumi_io_read_file_stdio(void* user, const char* path, char* out_buf, lumi_u32 out_cap, lumi_u32* out_len)
{
    FILE* f;
    size_t n;
    LUMI_UNUSED(user);
    if (path == 0 || out_buf == 0 || out_len == 0) return LUMI_ERR_BAD_ARG;
    if (out_cap == 0u) return LUMI_ERR_RANGE;
    f = fopen(path, "rb");
    if (f == 0) return LUMI_ERR_NOT_FOUND;
    n = fread(out_buf, 1u, (size_t)(out_cap - 1u), f);
    if (ferror(f)) {
        fclose(f);
        return LUMI_ERR;
    }
    fclose(f);
    out_buf[n] = '\0';
    *out_len = (lumi_u32)n;
    return LUMI_OK;
}

void lumi_io_log_stdio(void* user, int level, const char* msg, lumi_u32 len)
{
    FILE* f;
    LUMI_UNUSED(level);
    f = (FILE*)user;
    if (f == 0) f = stdout;
    if (msg != 0 && len != 0u) {
        fwrite(msg, 1u, (size_t)len, f);
    }
}
