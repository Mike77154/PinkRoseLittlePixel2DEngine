#ifndef ATLN_LEXER_H
#define ATLN_LEXER_H

#include "atln_token.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_Lexer {
    const char *source;
    int length;
    int pos;
    int line;
    int column;
    int at_line_start;
    int indent_stack[ATLN_MAX_INDENT];
    int indent_top;
    int pending_dedent;
    ATLN_Token lookahead;
    ATLN_Bool has_lookahead;
    ATLN_Diagnostic diag;
} ATLN_Lexer;

void atln_lexer_init(ATLN_Lexer *lexer, const char *source, int length);
ATLN_Token atln_lexer_next(ATLN_Lexer *lexer);
ATLN_Token atln_lexer_peek(ATLN_Lexer *lexer);
ATLN_Result atln_lexer_capture_parenthesized(ATLN_Lexer *lexer, const ATLN_Token *open_token, ATLN_Span *out_expr);

#ifdef __cplusplus
}
#endif

#endif
