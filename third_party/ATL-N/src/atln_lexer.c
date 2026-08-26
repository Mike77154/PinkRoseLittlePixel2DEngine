#include "atln/atln_lexer.h"

static ATLN_Bool atln_is_alpha(int ch)
{
    return (ATLN_Bool) ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'));
}

static ATLN_Bool atln_is_digit(int ch)
{
    return (ATLN_Bool) (ch >= '0' && ch <= '9');
}

static ATLN_Bool atln_is_ident_start(int ch)
{
    return (ATLN_Bool) (ch == '_' || atln_is_alpha(ch));
}

static ATLN_Bool atln_is_ident_continue(int ch)
{
    return (ATLN_Bool) (ch == '_' || atln_is_alpha(ch) || atln_is_digit(ch));
}

static ATLN_Token atln_make_token(ATLN_TokenKind kind, const char *ptr, int len, int line, int column)
{
    ATLN_Token t;
    t.kind = kind;
    t.lexeme.ptr = ptr;
    t.lexeme.len = len;
    t.fixed_value = 0;
    t.line = line;
    t.column = column;
    return t;
}

static int atln_peek_char(const ATLN_Lexer *lexer)
{
    if (lexer->pos >= lexer->length) {
        return -1;
    }
    return (unsigned char) lexer->source[lexer->pos];
}

static int atln_peek_next_char(const ATLN_Lexer *lexer)
{
    if (lexer->pos + 1 >= lexer->length) {
        return -1;
    }
    return (unsigned char) lexer->source[lexer->pos + 1];
}

static int atln_advance_char(ATLN_Lexer *lexer)
{
    int ch;
    if (lexer->pos >= lexer->length) {
        return -1;
    }
    ch = (unsigned char) lexer->source[lexer->pos];
    lexer->pos = lexer->pos + 1;
    if (ch == '\n') {
        lexer->line = lexer->line + 1;
        lexer->column = 1;
        lexer->at_line_start = ATLN_TRUE;
    } else {
        lexer->column = lexer->column + 1;
    }
    return ch;
}

static ATLN_TokenKind atln_keyword_kind(ATLN_Span s)
{
    if (atln_span_eq_cstr(s, "transform")) return ATLN_TK_KW_TRANSFORM;
    if (atln_span_eq_cstr(s, "image")) return ATLN_TK_KW_IMAGE;
    if (atln_span_eq_cstr(s, "show")) return ATLN_TK_KW_SHOW;
    if (atln_span_eq_cstr(s, "scene")) return ATLN_TK_KW_SCENE;
    if (atln_span_eq_cstr(s, "block")) return ATLN_TK_KW_BLOCK;
    if (atln_span_eq_cstr(s, "pass")) return ATLN_TK_KW_PASS;
    if (atln_span_eq_cstr(s, "pause")) return ATLN_TK_KW_PAUSE;
    if (atln_span_eq_cstr(s, "repeat")) return ATLN_TK_KW_REPEAT;
    if (atln_span_eq_cstr(s, "parallel")) return ATLN_TK_KW_PARALLEL;
    if (atln_span_eq_cstr(s, "choice")) return ATLN_TK_KW_CHOICE;
    if (atln_span_eq_cstr(s, "animation")) return ATLN_TK_KW_ANIMATION;
    if (atln_span_eq_cstr(s, "on")) return ATLN_TK_KW_ON;
    if (atln_span_eq_cstr(s, "contains")) return ATLN_TK_KW_CONTAINS;
    if (atln_span_eq_cstr(s, "function")) return ATLN_TK_KW_FUNCTION;
    if (atln_span_eq_cstr(s, "time")) return ATLN_TK_KW_TIME;
    if (atln_span_eq_cstr(s, "event")) return ATLN_TK_KW_EVENT;
    if (atln_span_eq_cstr(s, "warp")) return ATLN_TK_KW_WARP;
    if (atln_span_eq_cstr(s, "with")) return ATLN_TK_KW_WITH;
    if (atln_span_eq_cstr(s, "knot")) return ATLN_TK_KW_KNOT;
    if (atln_span_eq_cstr(s, "clockwise")) return ATLN_TK_KW_CLOCKWISE;
    if (atln_span_eq_cstr(s, "counterclockwise")) return ATLN_TK_KW_COUNTERCLOCKWISE;
    if (atln_span_eq_cstr(s, "circles")) return ATLN_TK_KW_CIRCLES;
    return ATLN_TK_IDENTIFIER;
}

static void atln_skip_horizontal_ws(ATLN_Lexer *lexer)
{
    int ch;
    ch = atln_peek_char(lexer);
    while (ch == ' ' || ch == '\t' || ch == '\r') {
        atln_advance_char(lexer);
        ch = atln_peek_char(lexer);
    }
}

static ATLN_Token atln_lex_indent_or_dedent(ATLN_Lexer *lexer)
{
    int indent;
    int ch;
    int start_line;
    int start_col;
    start_line = lexer->line;
    start_col = lexer->column;
    indent = 0;
    while (ATLN_TRUE) {
        ch = atln_peek_char(lexer);
        if (ch == ' ') {
            indent = indent + 1;
            atln_advance_char(lexer);
        } else if (ch == '\t') {
            indent = indent + 8 - (indent % 8);
            atln_advance_char(lexer);
        } else if (ch == '\r') {
            atln_advance_char(lexer);
        } else {
            break;
        }
    }
    ch = atln_peek_char(lexer);
    if (ch == '\n') {
        atln_advance_char(lexer);
        return atln_make_token(ATLN_TK_NEWLINE, lexer->source + lexer->pos - 1, 1, start_line, start_col);
    }
    if (ch == '#') {
        while (atln_peek_char(lexer) != -1 && atln_peek_char(lexer) != '\n') {
            atln_advance_char(lexer);
        }
        if (atln_peek_char(lexer) == '\n') {
            atln_advance_char(lexer);
            return atln_make_token(ATLN_TK_NEWLINE, lexer->source + lexer->pos - 1, 1, start_line, start_col);
        }
    }
    lexer->at_line_start = ATLN_FALSE;
    if (indent > lexer->indent_stack[lexer->indent_top]) {
        if (lexer->indent_top + 1 >= ATLN_MAX_INDENT) {
            atln_diag_set(&lexer->diag, ATLN_ERR_LEX, start_line, start_col, "indent stack overflow");
            return atln_make_token(ATLN_TK_ERROR, lexer->source + lexer->pos, 0, start_line, start_col);
        }
        lexer->indent_top = lexer->indent_top + 1;
        lexer->indent_stack[lexer->indent_top] = indent;
        return atln_make_token(ATLN_TK_INDENT, lexer->source + lexer->pos, 0, start_line, start_col);
    }
    if (indent < lexer->indent_stack[lexer->indent_top]) {
        while (lexer->indent_top > 0 && indent < lexer->indent_stack[lexer->indent_top]) {
            lexer->indent_top = lexer->indent_top - 1;
            lexer->pending_dedent = lexer->pending_dedent + 1;
        }
        if (indent != lexer->indent_stack[lexer->indent_top]) {
            atln_diag_set(&lexer->diag, ATLN_ERR_LEX, start_line, start_col, "inconsistent dedent");
            return atln_make_token(ATLN_TK_ERROR, lexer->source + lexer->pos, 0, start_line, start_col);
        }
        if (lexer->pending_dedent > 0) {
            lexer->pending_dedent = lexer->pending_dedent - 1;
            return atln_make_token(ATLN_TK_DEDENT, lexer->source + lexer->pos, 0, start_line, start_col);
        }
    }
    return atln_lexer_next(lexer);
}

void atln_lexer_init(ATLN_Lexer *lexer, const char *source, int length)
{
    if (lexer == 0) {
        return;
    }
    lexer->source = source;
    lexer->length = length;
    lexer->pos = 0;
    lexer->line = 1;
    lexer->column = 1;
    lexer->at_line_start = ATLN_TRUE;
    lexer->indent_top = 0;
    lexer->indent_stack[0] = 0;
    lexer->pending_dedent = 0;
    lexer->has_lookahead = ATLN_FALSE;
    atln_diag_clear(&lexer->diag);
}

static ATLN_Token atln_lex_number(ATLN_Lexer *lexer)
{
    int start;
    int line;
    int col;
    ATLN_Token t;
    ATLN_Result r;
    start = lexer->pos;
    line = lexer->line;
    col = lexer->column;
    if (atln_peek_char(lexer) == '.') {
        atln_advance_char(lexer);
    }
    while (atln_is_digit(atln_peek_char(lexer))) {
        atln_advance_char(lexer);
    }
    if (atln_peek_char(lexer) == '.') {
        atln_advance_char(lexer);
        while (atln_is_digit(atln_peek_char(lexer))) {
            atln_advance_char(lexer);
        }
    }
    t = atln_make_token(ATLN_TK_NUMBER, lexer->source + start, lexer->pos - start, line, col);
    r = atln_fixed_parse(t.lexeme, &t.fixed_value);
    if (r != ATLN_OK) {
        t.kind = ATLN_TK_ERROR;
        atln_diag_set(&lexer->diag, ATLN_ERR_LEX, line, col, "bad fixed-point literal");
    }
    return t;
}

static ATLN_Token atln_lex_identifier(ATLN_Lexer *lexer)
{
    int start;
    int line;
    int col;
    ATLN_Span s;
    start = lexer->pos;
    line = lexer->line;
    col = lexer->column;
    atln_advance_char(lexer);
    while (atln_is_ident_continue(atln_peek_char(lexer))) {
        atln_advance_char(lexer);
    }
    s.ptr = lexer->source + start;
    s.len = lexer->pos - start;
    return atln_make_token(atln_keyword_kind(s), s.ptr, s.len, line, col);
}

static ATLN_Token atln_lex_string(ATLN_Lexer *lexer)
{
    int quote;
    int start;
    int content_start;
    int line;
    int col;
    ATLN_Token t;
    quote = atln_peek_char(lexer);
    line = lexer->line;
    col = lexer->column;
    atln_advance_char(lexer);
    content_start = lexer->pos;
    while (ATLN_TRUE) {
        int ch;
        ch = atln_peek_char(lexer);
        if (ch == -1 || ch == '\n') {
            atln_diag_set(&lexer->diag, ATLN_ERR_LEX, line, col, "unterminated string literal");
            return atln_make_token(ATLN_TK_ERROR, lexer->source + content_start, lexer->pos - content_start, line, col);
        }
        if (ch == '\\') {
            atln_advance_char(lexer);
            if (atln_peek_char(lexer) != -1) {
                atln_advance_char(lexer);
            }
        } else if (ch == quote) {
            break;
        } else {
            atln_advance_char(lexer);
        }
    }
    start = content_start;
    t = atln_make_token(ATLN_TK_STRING, lexer->source + start, lexer->pos - start, line, col);
    atln_advance_char(lexer);
    return t;
}

ATLN_Token atln_lexer_next(ATLN_Lexer *lexer)
{
    int ch;
    int line;
    int col;
    const char *ptr;
    if (lexer == 0) {
        return atln_make_token(ATLN_TK_EOF, 0, 0, 0, 0);
    }
    if (lexer->has_lookahead) {
        lexer->has_lookahead = ATLN_FALSE;
        return lexer->lookahead;
    }
    if (lexer->pending_dedent > 0) {
        lexer->pending_dedent = lexer->pending_dedent - 1;
        return atln_make_token(ATLN_TK_DEDENT, lexer->source + lexer->pos, 0, lexer->line, lexer->column);
    }
    if (lexer->at_line_start) {
        return atln_lex_indent_or_dedent(lexer);
    }
    atln_skip_horizontal_ws(lexer);
    ch = atln_peek_char(lexer);
    line = lexer->line;
    col = lexer->column;
    ptr = lexer->source + lexer->pos;
    if (ch == -1) {
        if (lexer->indent_top > 0) {
            lexer->indent_top = lexer->indent_top - 1;
            return atln_make_token(ATLN_TK_DEDENT, ptr, 0, line, col);
        }
        return atln_make_token(ATLN_TK_EOF, ptr, 0, line, col);
    }
    if (ch == '#') {
        while (atln_peek_char(lexer) != -1 && atln_peek_char(lexer) != '\n') {
            atln_advance_char(lexer);
        }
        ch = atln_peek_char(lexer);
    }
    if (ch == '\n') {
        atln_advance_char(lexer);
        return atln_make_token(ATLN_TK_NEWLINE, ptr, 1, line, col);
    }
    if (atln_is_digit(ch) || (ch == '.' && atln_is_digit(atln_peek_next_char(lexer)))) {
        return atln_lex_number(lexer);
    }
    if (atln_is_ident_start(ch)) {
        return atln_lex_identifier(lexer);
    }
    if (ch == '\'' || ch == '"') {
        return atln_lex_string(lexer);
    }
    atln_advance_char(lexer);
    switch (ch) {
    case ':': return atln_make_token(ATLN_TK_COLON, ptr, 1, line, col);
    case ',': return atln_make_token(ATLN_TK_COMMA, ptr, 1, line, col);
    case '.': return atln_make_token(ATLN_TK_DOT, ptr, 1, line, col);
    case '(': return atln_make_token(ATLN_TK_LPAREN, ptr, 1, line, col);
    case ')': return atln_make_token(ATLN_TK_RPAREN, ptr, 1, line, col);
    case '=': return atln_make_token(ATLN_TK_EQUAL, ptr, 1, line, col);
    case '+': return atln_make_token(ATLN_TK_PLUS, ptr, 1, line, col);
    case '-': return atln_make_token(ATLN_TK_MINUS, ptr, 1, line, col);
    case '*': return atln_make_token(ATLN_TK_STAR, ptr, 1, line, col);
    case '/': return atln_make_token(ATLN_TK_SLASH, ptr, 1, line, col);
    case '{': return atln_make_token(ATLN_TK_LBRACE, ptr, 1, line, col);
    case '}': return atln_make_token(ATLN_TK_RBRACE, ptr, 1, line, col);
    case '[': return atln_make_token(ATLN_TK_LBRACKET, ptr, 1, line, col);
    case ']': return atln_make_token(ATLN_TK_RBRACKET, ptr, 1, line, col);
    case ';': return atln_make_token(ATLN_TK_SEMICOLON, ptr, 1, line, col);
    default:
        atln_diag_set(&lexer->diag, ATLN_ERR_LEX, line, col, "unexpected character");
        return atln_make_token(ATLN_TK_ERROR, ptr, 1, line, col);
    }
}

ATLN_Token atln_lexer_peek(ATLN_Lexer *lexer)
{
    if (lexer->has_lookahead == ATLN_FALSE) {
        lexer->lookahead = atln_lexer_next(lexer);
        lexer->has_lookahead = ATLN_TRUE;
    }
    return lexer->lookahead;
}

ATLN_Result atln_lexer_capture_parenthesized(ATLN_Lexer *lexer, const ATLN_Token *open_token, ATLN_Span *out_expr)
{
    int depth;
    int start;
    int end;
    int ch;
    int quote;
    if (lexer == 0 || open_token == 0 || out_expr == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (open_token->kind != ATLN_TK_LPAREN) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    lexer->has_lookahead = ATLN_FALSE;
    depth = 1;
    start = lexer->pos;
    while (lexer->pos < lexer->length) {
        ch = atln_peek_char(lexer);
        if (ch == '\'' || ch == '"') {
            quote = ch;
            atln_advance_char(lexer);
            while (lexer->pos < lexer->length) {
                ch = atln_peek_char(lexer);
                if (ch == '\\') {
                    atln_advance_char(lexer);
                    if (atln_peek_char(lexer) != -1) {
                        atln_advance_char(lexer);
                    }
                } else if (ch == quote) {
                    atln_advance_char(lexer);
                    break;
                } else {
                    atln_advance_char(lexer);
                }
            }
        } else if (ch == '(') {
            depth = depth + 1;
            atln_advance_char(lexer);
        } else if (ch == ')') {
            depth = depth - 1;
            if (depth == 0) {
                end = lexer->pos;
                atln_advance_char(lexer);
                out_expr->ptr = lexer->source + start;
                out_expr->len = end - start;
                return ATLN_OK;
            }
            atln_advance_char(lexer);
        } else {
            atln_advance_char(lexer);
        }
    }
    atln_diag_set(&lexer->diag, ATLN_ERR_LEX, open_token->line, open_token->column, "unterminated parenthesized expression");
    return ATLN_ERR_LEX;
}
