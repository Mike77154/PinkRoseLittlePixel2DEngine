#include "sldsl_internal.h"

#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static HANDLE sldsl_win_std_handle(int fd)
{
    if (fd == 2) return GetStdHandle(STD_ERROR_HANDLE);
    return GetStdHandle(STD_OUTPUT_HANDLE);
}

int sldsl_io_read_all(const char *path, char *buffer, int capacity, int *out_len)
{
    HANDLE file;
    DWORD got;
    DWORD want;
    int total;

    if (out_len != 0) *out_len = 0;
    if (path == 0 || buffer == 0 || capacity <= 1) return SLDSL_ERR;

    file = CreateFileA(path,
                       GENERIC_READ,
                       FILE_SHARE_READ,
                       0,
                       OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL,
                       0);
    if (file == INVALID_HANDLE_VALUE) return SLDSL_ERR_IO;

    total = 0;
    while (total < capacity - 1) {
        want = (DWORD)(capacity - 1 - total);
        got = 0;
        if (!ReadFile(file, buffer + total, want, &got, 0)) {
            CloseHandle(file);
            buffer[0] = '\0';
            return SLDSL_ERR_IO;
        }
        if (got == 0) break;
        total += (int)got;
    }

    buffer[total] = '\0';
    CloseHandle(file);
    if (out_len != 0) *out_len = total;
    return SLDSL_OK;
}

int sldsl_io_write_all(int fd, const char *text)
{
    HANDLE out;
    DWORD written;
    DWORD want;
    int len;
    int sent;

    if (text == 0) return SLDSL_ERR;

    out = sldsl_win_std_handle(fd);
    if (out == INVALID_HANDLE_VALUE || out == 0) return SLDSL_ERR_IO;

    len = sldsl_len(text);
    sent = 0;
    while (sent < len) {
        want = (DWORD)(len - sent);
        written = 0;
        if (!WriteFile(out, text + sent, want, &written, 0)) return SLDSL_ERR_IO;
        if (written == 0) return SLDSL_ERR_IO;
        sent += (int)written;
    }
    return SLDSL_OK;
}

int sldsl_io_write_file_binary(const char *path, const unsigned char *buffer, int size)
{
    HANDLE file;
    DWORD written;
    DWORD want;
    int sent;
    if (path == 0 || buffer == 0 || size < 0) return SLDSL_ERR;
    file = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE) return SLDSL_ERR_IO;
    sent = 0;
    while (sent < size) {
        want = (DWORD)(size - sent);
        written = 0;
        if (!WriteFile(file, buffer + sent, want, &written, 0)) { CloseHandle(file); return SLDSL_ERR_IO; }
        if (written == 0) { CloseHandle(file); return SLDSL_ERR_IO; }
        sent += (int)written;
    }
    CloseHandle(file);
    return SLDSL_OK;
}

#else
#include <fcntl.h>
#include <unistd.h>

int sldsl_io_read_all(const char *path, char *buffer, int capacity, int *out_len)
{
    int fd;
    int total;
    int got;
    if (out_len != 0) *out_len = 0;
    if (path == 0 || buffer == 0 || capacity <= 1) return SLDSL_ERR;
    fd = open(path, O_RDONLY);
    if (fd < 0) return SLDSL_ERR_IO;
    total = 0;
    while (total < capacity - 1) {
        got = (int)read(fd, buffer + total, (unsigned int)(capacity - 1 - total));
        if (got < 0) {
            close(fd);
            buffer[0] = '\0';
            return SLDSL_ERR_IO;
        }
        if (got == 0) break;
        total += got;
    }
    buffer[total] = '\0';
    close(fd);
    if (out_len != 0) *out_len = total;
    return SLDSL_OK;
}

int sldsl_io_write_all(int fd, const char *text)
{
    int len;
    int sent;
    int n;
    if (text == 0) return SLDSL_ERR;
    len = sldsl_len(text);
    sent = 0;
    while (sent < len) {
        n = (int)write(fd, text + sent, (unsigned int)(len - sent));
        if (n <= 0) return SLDSL_ERR_IO;
        sent += n;
    }
    return SLDSL_OK;
}

int sldsl_io_write_file_binary(const char *path, const unsigned char *buffer, int size)
{
    int fd;
    int sent;
    int n;
    if (path == 0 || buffer == 0 || size < 0) return SLDSL_ERR;
    fd = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (fd < 0) return SLDSL_ERR_IO;
    sent = 0;
    while (sent < size) {
        n = (int)write(fd, buffer + sent, (unsigned int)(size - sent));
        if (n <= 0) { close(fd); return SLDSL_ERR_IO; }
        sent += n;
    }
    close(fd);
    return SLDSL_OK;
}
#endif
