#include "lumi_lexer.h"

static lumi_bool is_space(char c)
{
    if (c == ' ') return LUMI_TRUE;
    if (c == '\t') return LUMI_TRUE;
    if (c == '\v') return LUMI_TRUE;
    if (c == '\f') return LUMI_TRUE;
    if (c == '\r') return LUMI_TRUE;
    return LUMI_FALSE;
}

static lumi_bool is_newline(char c)
{
    return (c == '\n') ? LUMI_TRUE : LUMI_FALSE;
}

static lumi_bool is_alpha(char c)
{
    if (c >= 'A' && c <= 'Z') return LUMI_TRUE;
    if (c >= 'a' && c <= 'z') return LUMI_TRUE;
    if (c == '_') return LUMI_TRUE;
    return LUMI_FALSE;
}

static lumi_bool is_digit(char c)
{
    return (c >= '0' && c <= '9') ? LUMI_TRUE : LUMI_FALSE;
}

static lumi_bool is_alnum(char c)
{
    if (is_alpha(c)) return LUMI_TRUE;
    if (is_digit(c)) return LUMI_TRUE;
    return LUMI_FALSE;
}

static lumi_bool is_ident_continue(char c)
{
    if (is_alnum(c)) return LUMI_TRUE;
    if (c == '.') return LUMI_TRUE;
    if (c == '-') return LUMI_TRUE;
    if (c == '_') return LUMI_TRUE;
    return LUMI_FALSE;
}

static char peek(const lumi_lexer* lx, lumi_u32 off)
{
    lumi_u32 p;
    p = lx->pos + off;
    if (p >= lx->len) return '\0';
    return lx->src[p];
}

static void adv(lumi_lexer* lx)
{
    char c;
    if (lx->pos >= lx->len) return;
    c = lx->src[lx->pos];
    lx->pos = lx->pos + 1u;
    if (c == '\n') {
        lx->line = lx->line + 1u;
        lx->col = 1u;
    } else {
        lx->col = lx->col + 1u;
    }
}

static lumi_bool text_eq(const char* a, lumi_u16 alen, const char* b)
{
    lumi_u16 i;
    lumi_u16 blen;
    blen = lumi_cstr_len(b);
    if (alen != blen) return LUMI_FALSE;
    for (i = 0u; i < alen; i = (lumi_u16)(i + 1u)) {
        if (a[i] != b[i]) return LUMI_FALSE;
    }
    return LUMI_TRUE;
}

static lumi_token_kind keyword_kind(const char* p, lumi_u16 n)
{
    if (text_eq(p, n, "when")) return LUMI_TOK_KW_WHEN;
    if (text_eq(p, n, "while")) return LUMI_TOK_KW_WHILE;
    if (text_eq(p, n, "on")) return LUMI_TOK_KW_ON;
    if (text_eq(p, n, "begin")) return LUMI_TOK_KW_BEGIN;
    if (text_eq(p, n, "begini")) return LUMI_TOK_KW_BEGIN;
    if (text_eq(p, n, "do")) return LUMI_TOK_KW_DO;
    if (text_eq(p, n, "end")) return LUMI_TOK_KW_END;
    if (text_eq(p, n, "show")) return LUMI_TOK_KW_SHOW;
    if (text_eq(p, n, "if")) return LUMI_TOK_KW_IF;
    if (text_eq(p, n, "true")) return LUMI_TOK_KW_TRUE;
    if (text_eq(p, n, "false")) return LUMI_TOK_KW_FALSE;
    if (text_eq(p, n, "null")) return LUMI_TOK_KW_NULL;
    if (text_eq(p, n, "else")) return LUMI_TOK_KW_ELSE;
    if (text_eq(p, n, "then")) return LUMI_TOK_KW_THEN;
    if (text_eq(p, n, "go")) return LUMI_TOK_KW_GO;
    if (text_eq(p, n, "function")) return LUMI_TOK_KW_FUNCTION;
    if (text_eq(p, n, "speed")) return LUMI_TOK_KW_SPEED;
    if (text_eq(p, n, "behavior")) return LUMI_TOK_KW_BEHAVIOR;
    if (text_eq(p, n, "input")) return LUMI_TOK_KW_INPUT;
    if (text_eq(p, n, "button")) return LUMI_TOK_KW_BUTTON;
    if (text_eq(p, n, "note")) return LUMI_TOK_KW_NOTE;
    if (text_eq(p, n, "repeat")) return LUMI_TOK_KW_REPEAT;
    if (text_eq(p, n, "times")) return LUMI_TOK_KW_TIMES;
    if (text_eq(p, n, "forever")) return LUMI_TOK_KW_FOREVER;
    if (text_eq(p, n, "every")) return LUMI_TOK_KW_EVERY;
    if (text_eq(p, n, "wait")) return LUMI_TOK_KW_WAIT;
    if (text_eq(p, n, "restart")) return LUMI_TOK_KW_RESTART;
    if (text_eq(p, n, "scene")) return LUMI_TOK_KW_SCENE;
    if (text_eq(p, n, "screen")) return LUMI_TOK_KW_SCREEN;
    if (text_eq(p, n, "task")) return LUMI_TOK_KW_TASK;
    if (text_eq(p, n, "app")) return LUMI_TOK_KW_APP;
    if (text_eq(p, n, "flow")) return LUMI_TOK_KW_FLOW;
    if (text_eq(p, n, "let")) return LUMI_TOK_KW_LET;
    if (text_eq(p, n, "set")) return LUMI_TOK_KW_SET;
    if (text_eq(p, n, "emit")) return LUMI_TOK_KW_EMIT;
    if (text_eq(p, n, "call")) return LUMI_TOK_KW_CALL;
    if (text_eq(p, n, "return")) return LUMI_TOK_KW_RETURN;
    if (text_eq(p, n, "and")) return LUMI_TOK_KW_AND;
    if (text_eq(p, n, "or")) return LUMI_TOK_KW_OR;
    if (text_eq(p, n, "not")) return LUMI_TOK_KW_NOT;
    return LUMI_TOK_IDENT;
}

void lumi_lexer_init(lumi_lexer* lx, const char* src, lumi_u32 len)
{
    lx->src = src;
    lx->len = len;
    lx->pos = 0u;
    lx->line = 1u;
    lx->col = 1u;
}

static void skip_ws_and_comments(lumi_lexer* lx)
{
    for (;;) {
        char c;
        c = peek(lx, 0u);
        if (is_space(c)) {
            adv(lx);
            continue;
        }
        if (c == '#') {
            while (peek(lx, 0u) != '\0' && !is_newline(peek(lx, 0u))) adv(lx);
            continue;
        }
        if (c == '/' && peek(lx, 1u) == '/') {
            while (peek(lx, 0u) != '\0' && !is_newline(peek(lx, 0u))) adv(lx);
            continue;
        }
        if (c == '/' && peek(lx, 1u) == '*') {
            adv(lx);
            adv(lx);
            while (peek(lx, 0u) != '\0') {
                if (peek(lx, 0u) == '*' && peek(lx, 1u) == '/') {
                    adv(lx);
                    adv(lx);
                    break;
                }
                adv(lx);
            }
            continue;
        }
        break;
    }
}

static void set_token(lumi_token* out, lumi_token_kind kind, const char* start, lumi_u16 len, lumi_u32 line, lumi_u32 col)
{
    out->kind = kind;
    out->start = start;
    out->len = len;
    out->line = line;
    out->col = col;
}

int lumi_lexer_next(lumi_lexer* lx, lumi_token* out)
{
    const char* start;
    lumi_u32 line;
    lumi_u32 col;
    char c;

    skip_ws_and_comments(lx);
    start = lx->src + lx->pos;
    line = lx->line;
    col = lx->col;
    c = peek(lx, 0u);

    if (c == '\0') {
        set_token(out, LUMI_TOK_EOF, start, 0u, line, col);
        return 1;
    }
    if (is_newline(c)) {
        adv(lx);
        set_token(out, LUMI_TOK_NEWLINE, start, 1u, line, col);
        return 1;
    }

    if (c == '-' && peek(lx, 1u) == '>') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_ARROW, start, 2u, line, col);
        return 1;
    }
    if (c == '=' && peek(lx, 1u) == '>') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_FATARROW, start, 2u, line, col);
        return 1;
    }
    if (c == '+' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_PLUSEQ, start, 2u, line, col);
        return 1;
    }
    if (c == '-' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_MINUSEQ, start, 2u, line, col);
        return 1;
    }
    if (c == '=' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_EQEQ, start, 2u, line, col);
        return 1;
    }
    if (c == '!' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_NEQ, start, 2u, line, col);
        return 1;
    }
    if (c == '<' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_LTE, start, 2u, line, col);
        return 1;
    }
    if (c == '>' && peek(lx, 1u) == '=') {
        adv(lx);
        adv(lx);
        set_token(out, LUMI_TOK_GTE, start, 2u, line, col);
        return 1;
    }

    if (c == '=') { adv(lx); set_token(out, LUMI_TOK_EQ, start, 1u, line, col); return 1; }
    if (c == '<') { adv(lx); set_token(out, LUMI_TOK_LT, start, 1u, line, col); return 1; }
    if (c == '>') { adv(lx); set_token(out, LUMI_TOK_GT, start, 1u, line, col); return 1; }
    if (c == ':') { adv(lx); set_token(out, LUMI_TOK_COLON, start, 1u, line, col); return 1; }
    if (c == ',') { adv(lx); set_token(out, LUMI_TOK_COMMA, start, 1u, line, col); return 1; }
    if (c == '.') { adv(lx); set_token(out, LUMI_TOK_DOT, start, 1u, line, col); return 1; }
    if (c == '(') { adv(lx); set_token(out, LUMI_TOK_LPAREN, start, 1u, line, col); return 1; }
    if (c == ')') { adv(lx); set_token(out, LUMI_TOK_RPAREN, start, 1u, line, col); return 1; }
    if (c == '{') { adv(lx); set_token(out, LUMI_TOK_LBRACE, start, 1u, line, col); return 1; }
    if (c == '}') { adv(lx); set_token(out, LUMI_TOK_RBRACE, start, 1u, line, col); return 1; }
    if (c == '[') { adv(lx); set_token(out, LUMI_TOK_LBRACKET, start, 1u, line, col); return 1; }
    if (c == ']') { adv(lx); set_token(out, LUMI_TOK_RBRACKET, start, 1u, line, col); return 1; }

    if (c == '"') {
        lumi_u32 n32;
        lumi_u16 n;
        n32 = 0u;
        adv(lx);
        n32 = n32 + 1u;
        while (peek(lx, 0u) != '\0') {
            if (peek(lx, 0u) == '\\') {
                adv(lx);
                n32 = n32 + 1u;
                if (peek(lx, 0u) != '\0') {
                    adv(lx);
                    n32 = n32 + 1u;
                }
                continue;
            }
            if (peek(lx, 0u) == '"') {
                adv(lx);
                n32 = n32 + 1u;
                break;
            }
            adv(lx);
            n32 = n32 + 1u;
        }
        if (n32 > 0xFFFFu) n32 = 0xFFFFu;
        n = (lumi_u16)n32;
        set_token(out, LUMI_TOK_STRING, start, n, line, col);
        return 1;
    }

    if (is_digit(c)) {
        lumi_u32 n32;
        lumi_token_kind kind;
        kind = LUMI_TOK_INT;
        n32 = 0u;
        while (is_digit(peek(lx, 0u))) {
            adv(lx);
            n32 = n32 + 1u;
        }
        if (peek(lx, 0u) == '.' && is_digit(peek(lx, 1u))) {
            kind = LUMI_TOK_FIXED;
            adv(lx);
            n32 = n32 + 1u;
            while (is_digit(peek(lx, 0u))) {
                adv(lx);
                n32 = n32 + 1u;
            }
        }
        if (n32 > 0xFFFFu) n32 = 0xFFFFu;
        set_token(out, kind, start, (lumi_u16)n32, line, col);
        return 1;
    }

    if (is_alpha(c)) {
        lumi_u32 n32;
        lumi_u16 n;
        n32 = 0u;
        while (is_ident_continue(peek(lx, 0u))) {
            adv(lx);
            n32 = n32 + 1u;
        }
        if (n32 > 0xFFFFu) n32 = 0xFFFFu;
        n = (lumi_u16)n32;
        set_token(out, keyword_kind(start, n), start, n, line, col);
        return 1;
    }

    adv(lx);
    set_token(out, LUMI_TOK_IDENT, start, 1u, line, col);
    return 1;
}

int lumi_lex_all(const char* src,
                 lumi_u32 len,
                 lumi_token* out_tokens,
                 lumi_u16 out_cap,
                 lumi_u16* out_count)
{
    lumi_lexer lx;
    lumi_token t;
    lumi_u16 n;
    if (src == 0 || out_tokens == 0 || out_count == 0) return LUMI_ERR_BAD_ARG;
    lumi_lexer_init(&lx, src, len);
    n = 0u;
    for (;;) {
        if (n >= out_cap) return LUMI_ERR_OOM;
        lumi_lexer_next(&lx, &t);
        out_tokens[n] = t;
        n = (lumi_u16)(n + 1u);
        if (t.kind == LUMI_TOK_EOF) break;
    }
    *out_count = n;
    return LUMI_OK;
}
