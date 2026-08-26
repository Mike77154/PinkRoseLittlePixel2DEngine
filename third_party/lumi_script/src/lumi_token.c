#include "lumi_token.h"

lumi_slice lumi_token_as_slice(const lumi_token* t)
{
    if (t == 0) return lumi_slice_from_parts(0, 0u);
    return lumi_slice_from_parts(t->start, t->len);
}


lumi_span lumi_token_span(const lumi_token* t)
{
    if (t == 0) return lumi_span_invalid();
    return lumi_span_from_line_col(t->line, t->col, (lumi_u32)t->len);
}

lumi_bool lumi_token_is_word(lumi_token_kind k)
{
    if (k == LUMI_TOK_IDENT) return LUMI_TRUE;
    if (k >= LUMI_TOK_KW_WHEN && k <= LUMI_TOK_KW_NOT) return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_token_is_block_keyword(lumi_token_kind k)
{
    if (k == LUMI_TOK_KW_SCENE) return LUMI_TRUE;
    if (k == LUMI_TOK_KW_SCREEN) return LUMI_TRUE;
    if (k == LUMI_TOK_KW_TASK) return LUMI_TRUE;
    if (k == LUMI_TOK_KW_FLOW) return LUMI_TRUE;
    if (k == LUMI_TOK_KW_FUNCTION) return LUMI_TRUE;
    return LUMI_FALSE;
}

const char* lumi_token_kind_name(lumi_token_kind k)
{
    switch (k) {
        case LUMI_TOK_EOF: return "EOF";
        case LUMI_TOK_NEWLINE: return "NEWLINE";
        case LUMI_TOK_IDENT: return "IDENT";
        case LUMI_TOK_INT: return "INT";
        case LUMI_TOK_FIXED: return "FIXED";
        case LUMI_TOK_STRING: return "STRING";
        case LUMI_TOK_ARROW: return "ARROW";
        case LUMI_TOK_FATARROW: return "FATARROW";
        case LUMI_TOK_EQ: return "EQ";
        case LUMI_TOK_PLUSEQ: return "PLUSEQ";
        case LUMI_TOK_MINUSEQ: return "MINUSEQ";
        case LUMI_TOK_EQEQ: return "EQEQ";
        case LUMI_TOK_NEQ: return "NEQ";
        case LUMI_TOK_LT: return "LT";
        case LUMI_TOK_LTE: return "LTE";
        case LUMI_TOK_GT: return "GT";
        case LUMI_TOK_GTE: return "GTE";
        case LUMI_TOK_COLON: return "COLON";
        case LUMI_TOK_COMMA: return "COMMA";
        case LUMI_TOK_DOT: return "DOT";
        case LUMI_TOK_LPAREN: return "LPAREN";
        case LUMI_TOK_RPAREN: return "RPAREN";
        case LUMI_TOK_LBRACE: return "LBRACE";
        case LUMI_TOK_RBRACE: return "RBRACE";
        case LUMI_TOK_LBRACKET: return "LBRACKET";
        case LUMI_TOK_RBRACKET: return "RBRACKET";
        case LUMI_TOK_KW_WHEN: return "when";
        case LUMI_TOK_KW_WHILE: return "while";
        case LUMI_TOK_KW_ON: return "on";
        case LUMI_TOK_KW_BEGIN: return "begin";
        case LUMI_TOK_KW_DO: return "do";
        case LUMI_TOK_KW_END: return "end";
        case LUMI_TOK_KW_SHOW: return "show";
        case LUMI_TOK_KW_IF: return "if";
        case LUMI_TOK_KW_TRUE: return "true";
        case LUMI_TOK_KW_FALSE: return "false";
        case LUMI_TOK_KW_NULL: return "null";
        case LUMI_TOK_KW_ELSE: return "else";
        case LUMI_TOK_KW_THEN: return "then";
        case LUMI_TOK_KW_GO: return "go";
        case LUMI_TOK_KW_FUNCTION: return "function";
        case LUMI_TOK_KW_SPEED: return "speed";
        case LUMI_TOK_KW_BEHAVIOR: return "behavior";
        case LUMI_TOK_KW_INPUT: return "input";
        case LUMI_TOK_KW_BUTTON: return "button";
        case LUMI_TOK_KW_NOTE: return "note";
        case LUMI_TOK_KW_REPEAT: return "repeat";
        case LUMI_TOK_KW_TIMES: return "times";
        case LUMI_TOK_KW_FOREVER: return "forever";
        case LUMI_TOK_KW_EVERY: return "every";
        case LUMI_TOK_KW_WAIT: return "wait";
        case LUMI_TOK_KW_RESTART: return "restart";
        case LUMI_TOK_KW_SCENE: return "scene";
        case LUMI_TOK_KW_SCREEN: return "screen";
        case LUMI_TOK_KW_TASK: return "task";
        case LUMI_TOK_KW_APP: return "app";
        case LUMI_TOK_KW_FLOW: return "flow";
        case LUMI_TOK_KW_LET: return "let";
        case LUMI_TOK_KW_SET: return "set";
        case LUMI_TOK_KW_EMIT: return "emit";
        case LUMI_TOK_KW_CALL: return "call";
        case LUMI_TOK_KW_RETURN: return "return";
        case LUMI_TOK_KW_AND: return "and";
        case LUMI_TOK_KW_OR: return "or";
        case LUMI_TOK_KW_NOT: return "not";
        default: return "UNKNOWN";
    }
}
