#ifndef ATLN_TYPES_H
#define ATLN_TYPES_H

#include <stddef.h>
#include "atln_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int ATLN_Bool;
typedef long ATLN_Fixed;

typedef enum ATLN_Result {
    ATLN_OK = 0,
    ATLN_ERR_BAD_ARGUMENT,
    ATLN_ERR_OOM,
    ATLN_ERR_LEX,
    ATLN_ERR_PARSE,
    ATLN_ERR_SEMANTIC,
    ATLN_ERR_COMPILE,
    ATLN_ERR_RUNTIME,
    ATLN_ERR_NOT_FOUND,
    ATLN_ERR_OVERFLOW,
    ATLN_ERR_CALLBACK,
    ATLN_ERR_UNSUPPORTED
} ATLN_Result;

typedef struct ATLN_Span {
    const char *ptr;
    int len;
} ATLN_Span;

typedef struct ATLN_Diagnostic {
    ATLN_Result code;
    int line;
    int column;
    char message[192];
} ATLN_Diagnostic;

void atln_diag_clear(ATLN_Diagnostic *diag);
void atln_diag_set(ATLN_Diagnostic *diag, ATLN_Result code, int line, int column, const char *message);

ATLN_Span atln_span_make(const char *ptr, int len);
ATLN_Bool atln_span_eq(ATLN_Span a, ATLN_Span b);
ATLN_Bool atln_span_eq_cstr(ATLN_Span a, const char *b);
int atln_cstr_len(const char *s);

ATLN_Fixed atln_fixed_from_int(long value);
long atln_fixed_to_int(ATLN_Fixed value);
ATLN_Fixed atln_fixed_abs(ATLN_Fixed value);
ATLN_Fixed atln_fixed_mul(ATLN_Fixed a, ATLN_Fixed b);
ATLN_Fixed atln_fixed_div(ATLN_Fixed a, ATLN_Fixed b);
ATLN_Result atln_fixed_parse(ATLN_Span text, ATLN_Fixed *out_value);

#ifdef __cplusplus
}
#endif

#endif
