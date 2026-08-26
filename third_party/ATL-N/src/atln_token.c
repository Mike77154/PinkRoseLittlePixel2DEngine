#include "atln/atln_token.h"

const char *atln_token_kind_name(ATLN_TokenKind kind)
{
    switch (kind) {
    case ATLN_TK_EOF: return "EOF";
    case ATLN_TK_ERROR: return "ERROR";
    case ATLN_TK_NEWLINE: return "NEWLINE";
    case ATLN_TK_INDENT: return "INDENT";
    case ATLN_TK_DEDENT: return "DEDENT";
    case ATLN_TK_IDENTIFIER: return "IDENTIFIER";
    case ATLN_TK_NUMBER: return "NUMBER";
    case ATLN_TK_STRING: return "STRING";
    case ATLN_TK_COLON: return "COLON";
    case ATLN_TK_COMMA: return "COMMA";
    case ATLN_TK_DOT: return "DOT";
    case ATLN_TK_LPAREN: return "LPAREN";
    case ATLN_TK_RPAREN: return "RPAREN";
    case ATLN_TK_EQUAL: return "EQUAL";
    case ATLN_TK_PLUS: return "PLUS";
    case ATLN_TK_MINUS: return "MINUS";
    case ATLN_TK_STAR: return "STAR";
    case ATLN_TK_SLASH: return "SLASH";
    case ATLN_TK_LBRACE: return "LBRACE";
    case ATLN_TK_RBRACE: return "RBRACE";
    case ATLN_TK_LBRACKET: return "LBRACKET";
    case ATLN_TK_RBRACKET: return "RBRACKET";
    case ATLN_TK_SEMICOLON: return "SEMICOLON";
    case ATLN_TK_KW_TRANSFORM: return "KW_TRANSFORM";
    case ATLN_TK_KW_IMAGE: return "KW_IMAGE";
    case ATLN_TK_KW_SHOW: return "KW_SHOW";
    case ATLN_TK_KW_SCENE: return "KW_SCENE";
    case ATLN_TK_KW_BLOCK: return "KW_BLOCK";
    case ATLN_TK_KW_PASS: return "KW_PASS";
    case ATLN_TK_KW_PAUSE: return "KW_PAUSE";
    case ATLN_TK_KW_REPEAT: return "KW_REPEAT";
    case ATLN_TK_KW_PARALLEL: return "KW_PARALLEL";
    case ATLN_TK_KW_CHOICE: return "KW_CHOICE";
    case ATLN_TK_KW_ANIMATION: return "KW_ANIMATION";
    case ATLN_TK_KW_ON: return "KW_ON";
    case ATLN_TK_KW_CONTAINS: return "KW_CONTAINS";
    case ATLN_TK_KW_FUNCTION: return "KW_FUNCTION";
    case ATLN_TK_KW_TIME: return "KW_TIME";
    case ATLN_TK_KW_EVENT: return "KW_EVENT";
    case ATLN_TK_KW_WARP: return "KW_WARP";
    case ATLN_TK_KW_WITH: return "KW_WITH";
    case ATLN_TK_KW_KNOT: return "KW_KNOT";
    case ATLN_TK_KW_CLOCKWISE: return "KW_CLOCKWISE";
    case ATLN_TK_KW_COUNTERCLOCKWISE: return "KW_COUNTERCLOCKWISE";
    case ATLN_TK_KW_CIRCLES: return "KW_CIRCLES";
    default: return "UNKNOWN";
    }
}
