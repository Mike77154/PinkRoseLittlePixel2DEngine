#include "token.h"

const char *token_kind_name(TokenKind kind)
{
    switch (kind) {
    case TOK_EOF: return "EOF";
    case TOK_PROFILE: return "PROFILE";
    case TOK_ON: return "ON";
    case TOK_STATE: return "STATE";
    case TOK_RULES: return "RULES";
    case TOK_TARGET: return "TARGET";
    case TOK_IDENT: return "IDENT";
    case TOK_PAREN_TEXT: return "PAREN_TEXT";
    case TOK_COLON: return "COLON";
    case TOK_EQUALS: return "EQUALS";
    case TOK_VALUE_TEXT: return "VALUE_TEXT";
    case TOK_PERFORM_EXECUTE: return "PERFORM_EXECUTE";
    case TOK_NEWLINE: return "NEWLINE";
    case TOK_INDENT: return "INDENT";
    case TOK_DEDENT: return "DEDENT";
    }
    return "UNKNOWN";
}
