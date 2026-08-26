#include "vngn_token.h"

const char *vngn_token_type_name(VngnTokenType type)
{
    switch (type) {
        case VNGN_TOK_EOF: return "EOF";
        case VNGN_TOK_IDENT: return "IDENT";
        case VNGN_TOK_STRING: return "STRING";
        case VNGN_TOK_NUMBER: return "NUMBER";
        case VNGN_TOK_NEWLINE: return "NEWLINE";
        case VNGN_TOK_COLON: return "COLON";
        case VNGN_TOK_ARROW: return "ARROW";
        case VNGN_TOK_FATARROW: return "FATARROW";
        case VNGN_TOK_EQUALS: return "EQUALS";
        case VNGN_TOK_LPAREN: return "LPAREN";
        case VNGN_TOK_RPAREN: return "RPAREN";
        case VNGN_TOK_LBRACK: return "LBRACK";
        case VNGN_TOK_RBRACK: return "RBRACK";
        case VNGN_TOK_COMMA: return "COMMA";
        case VNGN_TOK_DOT: return "DOT";
        case VNGN_TOK_OTHER: return "OTHER";
        default: return "UNKNOWN";
    }
}
