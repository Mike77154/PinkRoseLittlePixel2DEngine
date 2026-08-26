#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_ascii_is_alpha(char c)
{
    if (c >= 'a' && c <= 'z') {
        return 1;
    }
    if (c >= 'A' && c <= 'Z') {
        return 1;
    }
    if (c == '_') {
        return 1;
    }
    return 0;
}

int nkd_ascii_is_digit(char c)
{
    return c >= '0' && c <= '9';
}

int nkd_ascii_is_alnum(char c)
{
    if (nkd_ascii_is_alpha(c)) {
        return 1;
    }
    return nkd_ascii_is_digit(c);
}

int nkd_text_eq(const char *a, const char *b)
{
    if (a == 0 || b == 0) {
        return 0;
    }
    return strcmp(a, b) == 0;
}

void nkd_text_clear(char *dst, int cap)
{
    if (dst == 0 || cap <= 0) {
        return;
    }
    dst[0] = '\0';
}

void nkd_text_copy(char *dst, int cap, const char *src)
{
    int i;
    if (dst == 0 || cap <= 0) {
        return;
    }
    if (src == 0) {
        dst[0] = '\0';
        return;
    }
    i = 0;
    while (src[i] != '\0' && i < cap - 1) {
        dst[i] = src[i];
        i += 1;
    }
    dst[i] = '\0';
}

void nkd_text_append(char *dst, int cap, const char *src)
{
    int len;
    int i;
    if (dst == 0 || src == 0 || cap <= 0) {
        return;
    }
    len = (int) strlen(dst);
    if (len >= cap - 1) {
        return;
    }
    i = 0;
    while (src[i] != '\0' && len < cap - 1) {
        dst[len] = src[i];
        len += 1;
        i += 1;
    }
    dst[len] = '\0';
}

void nkd_text_append_line(char *dst, int cap, const char *src)
{
    nkd_text_append(dst, cap, src);
    nkd_text_append(dst, cap, "\n");
}

void nkd_set_error(nkd_program *p, const char *msg, const char *text, int number)
{
    char line[160];
    if (p == 0) {
        return;
    }
    if (msg == 0) {
        nkd_text_copy(p->error, NKD_ERROR_CHARS, "unknown error");
        return;
    }
    if (text != 0) {
        sprintf(line, msg, text, number);
    } else {
        sprintf(line, msg, number);
    }
    nkd_text_copy(p->error, NKD_ERROR_CHARS, line);
}

int nkd_has_error(const nkd_program *p)
{
    if (p == 0) {
        return 0;
    }
    return p->error[0] != '\0';
}
