#include "io.h"

#include <stdio.h>

int io_read_file(const char *path, char *buffer, size_t capacity, char *error, size_t error_cap)
{
    FILE *fp;
    size_t bytes;

    (void)error_cap;
    if (capacity == 0u) {
        sprintf(error, "read buffer has zero capacity");
        return 0;
    }

    fp = fopen(path, "rb");
    if (fp == (FILE *)0) {
        sprintf(error, "could not open '%s'", path);
        return 0;
    }

    bytes = fread(buffer, 1u, capacity - 1u, fp);
    if (ferror(fp)) {
        fclose(fp);
        sprintf(error, "failed while reading '%s'", path);
        return 0;
    }
    buffer[bytes] = '\0';

    if (!feof(fp)) {
        fclose(fp);
        sprintf(error, "file '%s' exceeds %u bytes", path, (unsigned)(capacity - 1u));
        return 0;
    }

    fclose(fp);
    return 1;
}
