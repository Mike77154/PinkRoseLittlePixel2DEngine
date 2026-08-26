#include "sldsl_internal.h"

const char *sldsl_token_kind_name(int kind)
{
    switch (kind) {
        case SLDSL_TOK_END: return "END";
        case SLDSL_TOK_EOL: return "EOL";
        case SLDSL_TOK_NAME: return "NAME";
        case SLDSL_TOK_TEXT: return "TEXT";
        case SLDSL_TOK_NUMBER: return "NUMBER";
        case SLDSL_TOK_COLON: return "COLON";
        case SLDSL_TOK_EQUAL: return "EQUAL";
        case SLDSL_TOK_LPAREN: return "LPAREN";
        case SLDSL_TOK_RPAREN: return "RPAREN";
        case SLDSL_TOK_SYMBOL: return "SYMBOL";
    }
    return "INVALID";
}

void sldsl_token_clear(SlDslToken *token)
{
    if (token == 0) return;
    sldsl_zero(token, (int)sizeof(*token));
}
