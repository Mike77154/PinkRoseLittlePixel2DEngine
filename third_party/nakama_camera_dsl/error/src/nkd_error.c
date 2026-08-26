#include <stdio.h>
#include "nakama_camera_dsl/nkd_error.h"
#include "nakama_camera_dsl/nkd_common.h"

void nkd_error_clear(nkd_program *p)
{
    if (p == 0) {
        return;
    }
    p->error[0] = '\0';
}

void nkd_error_set(nkd_program *p, const char *message)
{
    if (p == 0) {
        return;
    }
    nkd_text_copy(p->error, NKD_ERROR_CHARS, message == 0 ? "unknown error" : message);
}

void nkd_error_set_number(nkd_program *p, const char *message, int number)
{
    char text[160];
    if (p == 0) {
        return;
    }
    if (message == 0) {
        nkd_error_set(p, "unknown error");
        return;
    }
    sprintf(text, message, number);
    nkd_text_copy(p->error, NKD_ERROR_CHARS, text);
}

int nkd_error_has(const nkd_program *p)
{
    if (p == 0) {
        return 0;
    }
    return p->error[0] != '\0';
}

const char *nkd_error_message(const nkd_program *p)
{
    if (p == 0) {
        return "program is null";
    }
    if (p->error[0] == '\0') {
        return "";
    }
    return p->error;
}
