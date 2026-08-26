#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nkd_io.h"

static char nkd_io_read_buffer[4096];
static char nkd_io_write_buffer[4096];

int nkd_io_read_file(const char *path, char *out_text, int out_cap, int *out_size)
{
    FILE *fp;
    size_t n;

    if (out_size != 0) {
        *out_size = 0;
    }
    if (path == 0 || out_text == 0 || out_cap <= 1) {
        return 0;
    }

    out_text[0] = '\0';
    fp = fopen(path, "rb");
    if (fp == 0) {
        return 0;
    }

    setvbuf(fp, nkd_io_read_buffer, _IOFBF, sizeof(nkd_io_read_buffer));
    n = fread(out_text, 1U, (size_t) (out_cap - 1), fp);
    out_text[n] = '\0';

    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);

    if (out_size != 0) {
        *out_size = (int) n;
    }
    return 1;
}

int nkd_io_write_text_file(const char *path, const char *text)
{
    FILE *fp;
    size_t len;
    size_t written;

    if (path == 0 || text == 0) {
        return 0;
    }

    fp = fopen(path, "wb");
    if (fp == 0) {
        return 0;
    }

    setvbuf(fp, nkd_io_write_buffer, _IOFBF, sizeof(nkd_io_write_buffer));
    len = strlen(text);
    written = fwrite(text, 1U, len, fp);
    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return written == len;
}
