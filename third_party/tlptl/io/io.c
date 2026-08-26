#include "io.h"

#include <stdio.h>

int gk_io_read_file(const char *path, char *out_buffer, int capacity, GK_Error *error)
{
    FILE *f;
    int n;
    if (!path || !out_buffer || capacity <= 0)
    {
        gk_error_set(error, 0, 0, "bad io read args %s%s", "", "");
        return GK_ERROR;
    }
    f = fopen(path, "rb");
    if (!f)
    {
        gk_error_set(error, 0, 0, "could not open file %s%s", path, "");
        return GK_ERROR;
    }
    n = (int)fread(out_buffer, 1, (size_t)(capacity - 1), f);
    out_buffer[n] = '\0';
    fclose(f);
    return GK_OK;
}

int gk_io_write_file(const char *path, const char *data, int length, GK_Error *error)
{
    FILE *f;
    int n;
    if (!path || !data || length < 0)
    {
        gk_error_set(error, 0, 0, "bad io write args %s%s", "", "");
        return GK_ERROR;
    }
    f = fopen(path, "wb");
    if (!f)
    {
        gk_error_set(error, 0, 0, "could not write file %s%s", path, "");
        return GK_ERROR;
    }
    n = (int)fwrite(data, 1, (size_t)length, f);
    fclose(f);
    return n == length ? GK_OK : GK_ERROR;
}
