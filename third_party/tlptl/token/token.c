#include "token.h"

#include <stdio.h>

const char *gk_token_kind_name(GK_TokenKind kind)
{
    switch (kind)
    {
        case GK_TOKEN_EOF: return "EOF";
        case GK_TOKEN_NEWLINE: return "NEWLINE";
        case GK_TOKEN_LBRACKET: return "LBRACKET";
        case GK_TOKEN_RBRACKET: return "RBRACKET";
        case GK_TOKEN_LPAREN: return "LPAREN";
        case GK_TOKEN_RPAREN: return "RPAREN";
        case GK_TOKEN_COLON: return "COLON";
        case GK_TOKEN_EQUALS: return "EQUALS";
        case GK_TOKEN_EQEQ: return "EQEQ";
        case GK_TOKEN_NEQ: return "NEQ";
        case GK_TOKEN_LT: return "LT";
        case GK_TOKEN_LTE: return "LTE";
        case GK_TOKEN_GT: return "GT";
        case GK_TOKEN_GTE: return "GTE";
        case GK_TOKEN_BANG: return "BANG";
        case GK_TOKEN_AT: return "AT";
        case GK_TOKEN_COMMA: return "COMMA";
        case GK_TOKEN_IDENT: return "IDENT";
        case GK_TOKEN_STRING: return "STRING";
        case GK_TOKEN_NUMBER: return "NUMBER";
        case GK_TOKEN_COMMENT: return "COMMENT";
        default: return "UNKNOWN";
    }
}

void gk_token_print(const GK_Token *token)
{
    int i;
    printf("%4d:%-3d %-10s ", token->line, token->column, gk_token_kind_name(token->kind));
    if (token->kind == GK_TOKEN_NEWLINE)
    {
        printf("\\n");
        return;
    }
    putchar('"');
    for (i = 0; i < token->length; ++i)
    {
        putchar(token->text[i]);
    }
    putchar('"');
    putchar('\n');
}
