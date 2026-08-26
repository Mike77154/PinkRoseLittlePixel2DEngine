#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>

#include "gm_room_yy_order_patcher.h"

#define GM_FIX_SHIFT 16L
#define GM_FIX_ONE   ((gm_fix)(1L << GM_FIX_SHIFT))
#define GM_FIX_HALF  ((gm_fix)(1L << (GM_FIX_SHIFT - 1)))

enum gm_scope_kind {
    GM_SCOPE_OTHER = 0,
    GM_SCOPE_ROOM,
    GM_SCOPE_ROOM_SETTINGS,
    GM_SCOPE_LAYER,
    GM_SCOPE_INSTANCE,
    GM_SCOPE_INSTANCE_OBJECTREF
};

enum gm_layer_kind {
    GM_LAYER_KIND_UNKNOWN = 0,
    GM_LAYER_KIND_INSTANCE,
    GM_LAYER_KIND_GROUP
};

typedef struct gm_plan_layer {
    int exists;
    int original_index;
    int original_parent_index;
    int parent_index;
    int order_prev;
    int order_next;
    int kind;
    char type[GMYY_TYPE_CAP];
    char name[GMYY_NAME_CAP];
    long depth;
    int visible;
} gm_plan_layer;

typedef struct gm_plan_instance {
    int exists;
    int original_index;
    int original_layer_index;
    int layer_index;
    int order_prev;
    int order_next;
    char name[GMYY_NAME_CAP];
    gm_resource_ref object_ref;
    gm_fix x;
    gm_fix y;
} gm_plan_instance;

typedef struct gm_patch_plan {
    int room_style;
    char room_name[GMYY_NAME_CAP];
    long width;
    long height;
    int persistent;
    int layer_count;
    int instance_count;
    int layer_head[GMYY_MAX_LAYERS + 1];
    int layer_tail[GMYY_MAX_LAYERS + 1];
    int instance_head[GMYY_MAX_LAYERS];
    int instance_tail[GMYY_MAX_LAYERS];
    gm_plan_layer layers[GMYY_MAX_LAYERS];
    gm_plan_instance instances[GMYY_MAX_INSTANCES];
} gm_patch_plan;

typedef struct gm_transplant_bank {
    FILE *instance_fp[GMYY_MAX_INSTANCES];
    FILE *layer_fp[GMYY_MAX_LAYERS];
    int layer_start_instance[GMYY_MAX_LAYERS];
} gm_transplant_bank;

typedef struct gm_transform_ctx {
    gm_room_parser *p;
    FILE *out;
    const gm_patch_plan *plan;
    gm_transplant_bank *bank;
    int indent;
    int next_layer_index;
    int next_instance_index;
    unsigned char emitted_layers[GMYY_MAX_LAYERS];
    unsigned char emitted_instances[GMYY_MAX_INSTANCES];
} gm_transform_ctx;

void gm_room_zero(gm_room *room)
{
    memset(room, 0, sizeof(*room));
}

void gm_parser_zero(gm_room_parser *p)
{
    memset(p, 0, sizeof(*p));
    p->line = 1;
    p->col = 1;
}

void gm_patch_set_zero(gm_patch_set *ps)
{
    memset(ps, 0, sizeof(*ps));
}

static void gm_transplant_bank_zero(gm_transplant_bank *bank)
{
    memset(bank, 0, sizeof(*bank));
}

static void gm_transplant_bank_close(gm_transplant_bank *bank)
{
    int i;
    for (i = 0; i < GMYY_MAX_INSTANCES; ++i) {
        if (bank->instance_fp[i] != NULL) {
            fclose(bank->instance_fp[i]);
            bank->instance_fp[i] = NULL;
        }
    }
    for (i = 0; i < GMYY_MAX_LAYERS; ++i) {
        if (bank->layer_fp[i] != NULL) {
            fclose(bank->layer_fp[i]);
            bank->layer_fp[i] = NULL;
        }
        bank->layer_start_instance[i] = 0;
    }
}

static void gm_copy_str(char *dst, int cap, const char *src)
{
    int i;
    if (cap <= 0) return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (i = 0; i < cap - 1 && src[i] != '\0'; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

static int gm_streq(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

static int gm_keyeq2(const char *a, const char *b, const char *c)
{
    return gm_streq(a, b) || gm_streq(a, c);
}

static int gm_is_zero_number_text(const char *s)
{
    int saw_digit;
    int frac_nonzero;

    if (*s == '+' || *s == '-') ++s;
    saw_digit = 0;
    while (*s >= '0' && *s <= '9') {
        saw_digit = 1;
        if (*s != '0') return 0;
        ++s;
    }
    frac_nonzero = 0;
    if (*s == '.') {
        ++s;
        while (*s >= '0' && *s <= '9') {
            saw_digit = 1;
            if (*s != '0') frac_nonzero = 1;
            ++s;
        }
        if (frac_nonzero) return 0;
    }
    if (!saw_digit) return 0;
    if (*s == 'e' || *s == 'E') {
        ++s;
        if (*s == '+' || *s == '-') ++s;
        while (*s >= '0' && *s <= '9') ++s;
    }
    return *s == '\0';
}

static long gm_fix_to_int(gm_fix v)
{
    if (v >= 0) return (long)((v + GM_FIX_HALF) >> GM_FIX_SHIFT);
    return (long)(-(((-v) + GM_FIX_HALF) >> GM_FIX_SHIFT));
}

static void gm_fix_to_cstr(gm_fix v, char *dst, int cap, int frac_digits)
{
    long whole;
    long frac;
    long scale;
    int i;
    char buf[64];
    char tmp[64];
    int pos;
    gm_fix av;

    if (cap <= 0) return;
    if (frac_digits < 0) frac_digits = 0;
    if (frac_digits > 5) frac_digits = 5;

    av = v;
    if (av < 0) av = -av;

    whole = (long)(av >> GM_FIX_SHIFT);
    frac = (long)(av & 0xFFFFL);

    scale = 1;
    for (i = 0; i < frac_digits; ++i) scale *= 10L;

    if (frac_digits > 0) {
        frac = (long)(((unsigned long)frac * (unsigned long)scale + 32768UL) >> 16);
        if (frac >= scale) {
            frac -= scale;
            whole += 1;
        }
    }

    pos = 0;
    if (v < 0 && pos < (int)sizeof(tmp) - 1) tmp[pos++] = '-';
    sprintf(buf, "%ld", whole);
    for (i = 0; buf[i] != '\0' && pos < (int)sizeof(tmp) - 1; ++i) tmp[pos++] = buf[i];

    if (frac_digits > 0 && pos < (int)sizeof(tmp) - 1) {
        tmp[pos++] = '.';
        sprintf(buf, "%0*ld", frac_digits, frac);
        for (i = 0; buf[i] != '\0' && pos < (int)sizeof(tmp) - 1; ++i) tmp[pos++] = buf[i];
    }
    tmp[pos] = '\0';
    gm_copy_str(dst, cap, tmp);
}

static void gm_set_error(gm_room_parser *p, const char *msg)
{
    if (p->error[0] != '\0') return;
    sprintf(p->error, "line %ld, col %ld: %s", p->line, p->col, msg);
    p->tok = GM_TOK_ERROR;
}

static void gm_src_init_memory(gm_room_parser *p, const void *data, long size)
{
    p->src.kind = GM_SRC_MEMORY;
    p->src.fp = NULL;
    p->src.cur = (const unsigned char *)data;
    p->src.end = (const unsigned char *)data + size;
    p->src.look_count = 0;
}

static void gm_src_init_file(gm_room_parser *p, FILE *fp)
{
    p->src.kind = GM_SRC_FILE;
    p->src.fp = fp;
    p->src.cur = NULL;
    p->src.end = NULL;
    p->src.look_count = 0;
}

static int gm_src_pull_one(gm_room_parser *p)
{
    int ch;

    if (p->src.kind == GM_SRC_MEMORY) {
        if (p->src.cur >= p->src.end) return EOF;
        ch = (int)(*p->src.cur);
        p->src.cur += 1;
        return ch;
    }

    if (p->src.kind == GM_SRC_FILE) {
        ch = fgetc(p->src.fp);
        if (ch == EOF) {
            if (ferror(p->src.fp)) gm_set_error(p, "file read error");
            return EOF;
        }
        return ch & 0xFF;
    }

    return EOF;
}

static void gm_fill_lookahead(gm_room_parser *p, int need)
{
    int ch;

    if (need < 0) need = 0;
    if (need > GMYY_LOOKAHEAD_CAP) need = GMYY_LOOKAHEAD_CAP;

    while (p->src.look_count < need && p->error[0] == '\0') {
        ch = gm_src_pull_one(p);
        if (ch == EOF) break;
        p->src.look[p->src.look_count++] = ch;
    }
}

static int gm_peek_n(gm_room_parser *p, int n)
{
    if (n <= 0 || n > GMYY_LOOKAHEAD_CAP) return EOF;
    gm_fill_lookahead(p, n);
    if (p->src.look_count < n) return EOF;
    return p->src.look[n - 1];
}

static int gm_peek(gm_room_parser *p)
{
    return gm_peek_n(p, 1);
}

static int gm_peek2(gm_room_parser *p)
{
    return gm_peek_n(p, 2);
}

static int gm_advance(gm_room_parser *p)
{
    int ch;
    int i;

    ch = gm_peek(p);
    if (ch == EOF) return EOF;

    for (i = 1; i < p->src.look_count; ++i) p->src.look[i - 1] = p->src.look[i];
    p->src.look_count -= 1;

    if (ch == '\n') {
        p->line += 1;
        p->col = 1;
    } else {
        p->col += 1;
    }
    return ch;
}

static void gm_skip_bom(gm_room_parser *p)
{
    if (gm_peek_n(p, 1) == 0xEF && gm_peek_n(p, 2) == 0xBB && gm_peek_n(p, 3) == 0xBF) {
        gm_advance(p);
        gm_advance(p);
        gm_advance(p);
    }
}

static int gm_hex_value(int ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
    return -1;
}

static void gm_skip_ws_and_comments(gm_room_parser *p)
{
    int ch;
    int ch2;

    for (;;) {
        ch = gm_peek(p);
        while (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\f') {
            gm_advance(p);
            ch = gm_peek(p);
        }

        ch2 = gm_peek2(p);
        if (ch == '/' && ch2 == '/') {
            gm_advance(p);
            gm_advance(p);
            while ((ch = gm_peek(p)) != EOF && ch != '\n') gm_advance(p);
            continue;
        }
        if (ch == '/' && ch2 == '*') {
            gm_advance(p);
            gm_advance(p);
            for (;;) {
                ch = gm_peek(p);
                if (ch == EOF) {
                    gm_set_error(p, "unterminated comment");
                    return;
                }
                if (ch == '*' && gm_peek2(p) == '/') {
                    gm_advance(p);
                    gm_advance(p);
                    break;
                }
                gm_advance(p);
            }
            continue;
        }
        break;
    }
}

static int gm_read_string(gm_room_parser *p)
{
    int ch;
    int out;
    int hv;
    long code;
    int i;

    out = 0;
    gm_advance(p);

    for (;;) {
        ch = gm_peek(p);
        if (ch == EOF) {
            gm_set_error(p, "unterminated string");
            return 0;
        }
        gm_advance(p);
        if (ch == '"') break;
        if (ch == '\\') {
            ch = gm_peek(p);
            if (ch == EOF) {
                gm_set_error(p, "unterminated escape");
                return 0;
            }
            gm_advance(p);
            switch (ch) {
                case '"': ch = '"'; break;
                case '\\': ch = '\\'; break;
                case '/': ch = '/'; break;
                case 'b': ch = '\b'; break;
                case 'f': ch = '\f'; break;
                case 'n': ch = '\n'; break;
                case 'r': ch = '\r'; break;
                case 't': ch = '\t'; break;
                case 'u':
                    code = 0;
                    for (i = 0; i < 4; ++i) {
                        ch = gm_peek(p);
                        hv = gm_hex_value(ch);
                        if (hv < 0) {
                            gm_set_error(p, "bad unicode escape");
                            return 0;
                        }
                        gm_advance(p);
                        code = (code << 4) | (long)hv;
                    }
                    ch = (code >= 0 && code <= 0x7F) ? (int)code : '?';
                    break;
                default:
                    gm_set_error(p, "unknown escape sequence");
                    return 0;
            }
        }

        if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
    }
    p->text[out] = '\0';
    return 1;
}

static int gm_parse_fix_cstr(const char *s, gm_fix *out)
{
    int sign;
    unsigned long ipart;
    unsigned long fpart;
    unsigned long fdiv;
    int have_digits;
    int exp_sign;
    int exp_value;
    gm_fix value;
    int ch;

    sign = 1;
    ipart = 0UL;
    fpart = 0UL;
    fdiv = 1UL;
    have_digits = 0;
    exp_sign = 1;
    exp_value = 0;

    if (*s == '-') {
        sign = -1;
        ++s;
    } else if (*s == '+') {
        ++s;
    }

    ch = (unsigned char)*s;
    if (!isdigit(ch)) return 0;

    if (ch == '0') {
        have_digits = 1;
        ++s;
    } else {
        while ((ch = (unsigned char)*s) != 0 && isdigit(ch)) {
            have_digits = 1;
            if (ipart > (unsigned long)LONG_MAX / 10UL) return 0;
            ipart = ipart * 10UL + (unsigned long)(ch - '0');
            ++s;
        }
    }

    if (*s == '.') {
        ++s;
        while ((ch = (unsigned char)*s) != 0 && isdigit(ch)) {
            if (fdiv < 1000000000UL) {
                fpart = fpart * 10UL + (unsigned long)(ch - '0');
                fdiv *= 10UL;
            }
            have_digits = 1;
            ++s;
        }
    }

    if (!have_digits) return 0;

    value = (gm_fix)ipart;
    if (value > (LONG_MAX >> GM_FIX_SHIFT)) return 0;
    value <<= GM_FIX_SHIFT;

    if (fdiv > 1UL) value += (gm_fix)(((unsigned long)fpart << GM_FIX_SHIFT) / fdiv);

    if (*s == 'e' || *s == 'E') {
        ++s;
        if (*s == '+' || *s == '-') {
            exp_sign = (*s == '-') ? -1 : 1;
            ++s;
        }
        if (!isdigit((unsigned char)*s)) return 0;
        while ((ch = (unsigned char)*s) != 0 && isdigit(ch)) {
            if (exp_value < 1000) exp_value = exp_value * 10 + (ch - '0');
            ++s;
        }
    }

    if (*s != '\0') return 0;

    if (exp_sign > 0) {
        while (exp_value-- > 0) {
            if (value > LONG_MAX / 10L || value < LONG_MIN / 10L) return 0;
            value *= 10L;
        }
    } else {
        while (exp_value-- > 0) value /= 10L;
    }

    if (sign < 0) value = -value;
    *out = value;
    return 1;
}

static int gm_read_number_lexeme(gm_room_parser *p)
{
    int ch;
    int out;
    int have_digits;

    out = 0;
    have_digits = 0;

    ch = gm_peek(p);
    if (ch == '-' || ch == '+') {
        if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
        gm_advance(p);
        ch = gm_peek(p);
    }

    if (!isdigit(ch)) {
        gm_set_error(p, "bad number");
        return 0;
    }

    if (ch == '0') {
        have_digits = 1;
        if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
        gm_advance(p);
        ch = gm_peek(p);
    } else {
        while (isdigit(ch)) {
            have_digits = 1;
            if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
            gm_advance(p);
            ch = gm_peek(p);
        }
    }

    if (ch == '.') {
        if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
        gm_advance(p);
        ch = gm_peek(p);
        while (isdigit(ch)) {
            have_digits = 1;
            if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
            gm_advance(p);
            ch = gm_peek(p);
        }
    }

    if (!have_digits) {
        gm_set_error(p, "bad number digits");
        return 0;
    }

    if (ch == 'e' || ch == 'E') {
        if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
        gm_advance(p);
        ch = gm_peek(p);
        if (ch == '+' || ch == '-') {
            if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
            gm_advance(p);
            ch = gm_peek(p);
        }
        if (!isdigit(ch)) {
            gm_set_error(p, "bad exponent");
            return 0;
        }
        while (isdigit(ch)) {
            if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
            gm_advance(p);
            ch = gm_peek(p);
        }
    }

    p->text[out] = '\0';
    p->number_valid = gm_parse_fix_cstr(p->text, &p->number);
    if (!p->number_valid) p->number = 0;
    return 1;
}

static void gm_next(gm_room_parser *p)
{
    int ch;
    int out;

    p->number_valid = 0;
    gm_skip_ws_and_comments(p);
    if (p->error[0] != '\0') return;

    ch = gm_peek(p);
    if (ch == EOF) {
        p->tok = GM_TOK_EOF;
        return;
    }

    switch (ch) {
        case '{': gm_advance(p); p->tok = GM_TOK_LBRACE; return;
        case '}': gm_advance(p); p->tok = GM_TOK_RBRACE; return;
        case '[': gm_advance(p); p->tok = GM_TOK_LBRACKET; return;
        case ']': gm_advance(p); p->tok = GM_TOK_RBRACKET; return;
        case ':': gm_advance(p); p->tok = GM_TOK_COLON; return;
        case ',': gm_advance(p); p->tok = GM_TOK_COMMA; return;
        case '"':
            if (gm_read_string(p)) p->tok = GM_TOK_STRING;
            return;
        case '-': case '+':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            if (gm_read_number_lexeme(p)) p->tok = GM_TOK_NUMBER;
            return;
        default:
            if (isalpha(ch) || ch == '_') {
                out = 0;
                while ((ch = gm_peek(p)) != EOF && (isalnum(ch) || ch == '_')) {
                    if (out < GMYY_TEXT_CAP - 1) p->text[out++] = (char)ch;
                    gm_advance(p);
                }
                p->text[out] = '\0';
                if (gm_streq(p->text, "true")) p->tok = GM_TOK_TRUE;
                else if (gm_streq(p->text, "false")) p->tok = GM_TOK_FALSE;
                else if (gm_streq(p->text, "null")) p->tok = GM_TOK_NULL;
                else gm_set_error(p, "unexpected identifier");
                return;
            }
            gm_set_error(p, "unexpected character");
            return;
    }
}

static int gm_expect(gm_room_parser *p, int tok, const char *msg)
{
    if (p->tok != tok) {
        gm_set_error(p, msg);
        return 0;
    }
    return 1;
}

static int gm_take_stringish(gm_room_parser *p, char *dst, int cap)
{
    if (p->tok == GM_TOK_STRING) {
        gm_copy_str(dst, cap, p->text);
        gm_next(p);
        return 1;
    }
    if (p->tok == GM_TOK_NULL) {
        if (cap > 0) dst[0] = '\0';
        gm_next(p);
        return 1;
    }
    gm_set_error(p, "expected string or null");
    return 0;
}

static int gm_take_fix(gm_room_parser *p, gm_fix *dst)
{
    if (p->tok == GM_TOK_NUMBER) {
        if (!gm_parse_fix_cstr(p->text, dst)) {
            gm_set_error(p, "number out of fixed-point range");
            return 0;
        }
        gm_next(p);
        return 1;
    }
    gm_set_error(p, "expected number");
    return 0;
}

static int gm_take_intlike(gm_room_parser *p, long *dst)
{
    gm_fix v;
    if (p->tok == GM_TOK_NUMBER) {
        if (!gm_parse_fix_cstr(p->text, &v)) {
            gm_set_error(p, "number out of fixed-point range");
            return 0;
        }
        *dst = gm_fix_to_int(v);
        gm_next(p);
        return 1;
    }
    gm_set_error(p, "expected numeric value");
    return 0;
}

static int gm_take_boollike(gm_room_parser *p, int *dst)
{
    gm_fix v;
    if (p->tok == GM_TOK_TRUE) {
        *dst = 1;
        gm_next(p);
        return 1;
    }
    if (p->tok == GM_TOK_FALSE) {
        *dst = 0;
        gm_next(p);
        return 1;
    }
    if (p->tok == GM_TOK_NUMBER) {
        if (gm_parse_fix_cstr(p->text, &v)) {
            *dst = (v != 0) ? 1 : 0;
            gm_next(p);
            return 1;
        }
        if (gm_is_zero_number_text(p->text)) {
            *dst = 0;
            gm_next(p);
            return 1;
        }
        gm_set_error(p, "numeric boolean out of supported range");
        return 0;
    }
    gm_set_error(p, "expected boolean-like value");
    return 0;
}

static int gm_skip_value(gm_room_parser *p);

static int gm_skip_object(gm_room_parser *p)
{
    if (!gm_expect(p, GM_TOK_LBRACE, "expected object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "object recursion too deep");
        return 0;
    }
    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected object key")) return 0;
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':'")) return 0;
        gm_next(p);
        if (!gm_skip_value(p)) return 0;
        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}'");
        return 0;
    }
    p->recursion -= 1;
    return 1;
}

static int gm_skip_array(gm_room_parser *p)
{
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected array")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "array recursion too deep");
        return 0;
    }
    gm_next(p);
    if (p->tok == GM_TOK_RBRACKET) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_skip_value(p)) return 0;
        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACKET) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or ']'");
        return 0;
    }
    p->recursion -= 1;
    return 1;
}

static int gm_skip_value(gm_room_parser *p)
{
    switch (p->tok) {
        case GM_TOK_LBRACE: return gm_skip_object(p);
        case GM_TOK_LBRACKET: return gm_skip_array(p);
        case GM_TOK_STRING:
        case GM_TOK_NUMBER:
        case GM_TOK_TRUE:
        case GM_TOK_FALSE:
        case GM_TOK_NULL:
            gm_next(p);
            return 1;
        default:
            gm_set_error(p, "bad value while skipping");
            return 0;
    }
}

static int gm_room_add_layer(gm_room_parser *p, gm_room *room, int parent_index)
{
    int idx;
    if (room->layer_count >= GMYY_MAX_LAYERS) {
        gm_set_error(p, "too many layers for fixed arrays");
        return -1;
    }
    idx = room->layer_count++;
    memset(&room->layers[idx], 0, sizeof(room->layers[idx]));
    room->layers[idx].visible = 1;
    room->layers[idx].first_instance = -1;
    room->layers[idx].parent_index = parent_index;
    return idx;
}

static int gm_room_add_instance(gm_room_parser *p, gm_room *room)
{
    int idx;
    if (room->instance_count >= GMYY_MAX_INSTANCES) {
        gm_set_error(p, "too many instances for fixed arrays");
        return -1;
    }
    idx = room->instance_count++;
    memset(&room->instances[idx], 0, sizeof(room->instances[idx]));
    room->instances[idx].layer_index = -1;
    return idx;
}

static int gm_parse_resource_ref(gm_room_parser *p, gm_resource_ref *ref)
{
    char key[GMYY_TEXT_CAP];

    memset(ref, 0, sizeof(*ref));

    if (p->tok == GM_TOK_NULL) {
        gm_next(p);
        return 1;
    }
    if (p->tok == GM_TOK_STRING) {
        gm_copy_str(ref->name, GMYY_NAME_CAP, p->text);
        gm_next(p);
        return 1;
    }
    if (!gm_expect(p, GM_TOK_LBRACE, "expected resource ref object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "resource ref recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected resource ref key")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' after resource ref key")) return 0;
        gm_next(p);

        if (gm_keyeq2(key, "name", "%Name")) {
            if (!gm_take_stringish(p, ref->name, GMYY_NAME_CAP)) return 0;
        } else if (gm_streq(key, "path")) {
            if (!gm_take_stringish(p, ref->path, GMYY_PATH_CAP)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}' in resource ref");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_instance_object(gm_room_parser *p, gm_room *room, int layer_index)
{
    int idx;
    gm_room_instance *inst;
    char key[GMYY_TEXT_CAP];

    idx = gm_room_add_instance(p, room);
    if (idx < 0) return 0;
    inst = &room->instances[idx];
    inst->layer_index = layer_index;

    if (layer_index >= 0 && room->layers[layer_index].first_instance < 0) {
        room->layers[layer_index].first_instance = idx;
    }
    if (layer_index >= 0) room->layers[layer_index].instance_count += 1;

    if (!gm_expect(p, GM_TOK_LBRACE, "expected instance object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "instance recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected instance key")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' after instance key")) return 0;
        gm_next(p);

        if (gm_keyeq2(key, "name", "%Name")) {
            if (!gm_take_stringish(p, inst->name, GMYY_NAME_CAP)) return 0;
        } else if (gm_streq(key, "objectId")) {
            if (!gm_parse_resource_ref(p, &inst->object_ref)) return 0;
        } else if (gm_streq(key, "x")) {
            if (!gm_take_fix(p, &inst->x)) return 0;
        } else if (gm_streq(key, "y")) {
            if (!gm_take_fix(p, &inst->y)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}' in instance");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_instances_array(gm_room_parser *p, gm_room *room, int layer_index)
{
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected instances array")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "instances recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACKET) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (p->tok == GM_TOK_LBRACE) {
            if (!gm_parse_instance_object(p, room, layer_index)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACKET) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or ']' in instances array");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_layers_array(gm_room_parser *p, gm_room *room, int parent_index);

static int gm_parse_layer_object(gm_room_parser *p, gm_room *room, int parent_index)
{
    int layer_index;
    gm_room_layer *layer;
    char key[GMYY_TEXT_CAP];

    layer_index = gm_room_add_layer(p, room, parent_index);
    if (layer_index < 0) return 0;
    layer = &room->layers[layer_index];

    if (!gm_expect(p, GM_TOK_LBRACE, "expected layer object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "layer recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected layer key")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' after layer key")) return 0;
        gm_next(p);

        if (gm_keyeq2(key, "name", "%Name")) {
            if (!gm_take_stringish(p, layer->name, GMYY_NAME_CAP)) return 0;
        } else if (gm_streq(key, "resourceType")) {
            if (!gm_take_stringish(p, layer->type, GMYY_TYPE_CAP)) return 0;
        } else if (key[0] == '$' && layer->type[0] == '\0') {
            gm_copy_str(layer->type, GMYY_TYPE_CAP, key + 1);
            if (!gm_skip_value(p)) return 0;
        } else if (gm_streq(key, "depth")) {
            if (!gm_take_intlike(p, &layer->depth)) return 0;
        } else if (gm_streq(key, "visible")) {
            if (!gm_take_boollike(p, &layer->visible)) return 0;
        } else if (gm_streq(key, "instances")) {
            if (!gm_parse_instances_array(p, room, layer_index)) return 0;
        } else if (gm_streq(key, "layers")) {
            if (!gm_parse_layers_array(p, room, layer_index)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}' in layer");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_layers_array(gm_room_parser *p, gm_room *room, int parent_index)
{
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected layers array")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "layers recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACKET) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (p->tok == GM_TOK_LBRACE) {
            if (!gm_parse_layer_object(p, room, parent_index)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACKET) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or ']' in layers array");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_room_settings(gm_room_parser *p, gm_room *room)
{
    char key[GMYY_TEXT_CAP];

    if (!gm_expect(p, GM_TOK_LBRACE, "expected roomSettings object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "roomSettings recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected roomSettings key")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' after roomSettings key")) return 0;
        gm_next(p);

        if (gm_keyeq2(key, "Width", "width")) {
            if (!gm_take_intlike(p, &room->width)) return 0;
        } else if (gm_keyeq2(key, "Height", "height")) {
            if (!gm_take_intlike(p, &room->height)) return 0;
        } else if (gm_streq(key, "persistent")) {
            if (!gm_take_boollike(p, &room->persistent)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}' in roomSettings");
        return 0;
    }

    p->recursion -= 1;
    return 1;
}

static int gm_parse_room_object(gm_room_parser *p, gm_room *room)
{
    char key[GMYY_TEXT_CAP];
    char tmp[GMYY_TEXT_CAP];

    if (!gm_expect(p, GM_TOK_LBRACE, "expected room object")) return 0;
    if (++p->recursion > GMYY_MAX_RECURSION) {
        gm_set_error(p, "room recursion too deep");
        return 0;
    }

    gm_next(p);
    if (p->tok == GM_TOK_RBRACE) {
        gm_next(p);
        p->recursion -= 1;
        return 1;
    }

    for (;;) {
        if (!gm_expect(p, GM_TOK_STRING, "expected room key")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' after room key")) return 0;
        gm_next(p);

        if (gm_keyeq2(key, "name", "%Name")) {
            if (!gm_take_stringish(p, room->name, GMYY_NAME_CAP)) return 0;
        } else if (gm_streq(key, "resourceType")) {
            if (!gm_take_stringish(p, tmp, (int)sizeof(tmp))) return 0;
            if (gm_streq(tmp, "GMRoom")) room->source_style = GM_YY_STYLE_OLD;
        } else if (gm_streq(key, "$GMRoom")) {
            room->source_style = GM_YY_STYLE_NEW;
            if (!gm_skip_value(p)) return 0;
        } else if (gm_streq(key, "roomSettings")) {
            if (!gm_parse_room_settings(p, room)) return 0;
        } else if (gm_streq(key, "layers")) {
            if (!gm_parse_layers_array(p, room, -1)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) {
                gm_next(p);
                break;
            }
            continue;
        }
        if (p->tok == GM_TOK_RBRACE) {
            gm_next(p);
            break;
        }
        gm_set_error(p, "expected ',' or '}' in room");
        return 0;
    }

    if (room->source_style == GM_YY_STYLE_UNKNOWN) room->source_style = GM_YY_STYLE_OLD;
    p->recursion -= 1;
    return 1;
}

static void gm_prepare_parse(gm_room_parser *p, gm_room *out_room)
{
    gm_room_zero(out_room);
    p->line = 1;
    p->col = 1;
    p->recursion = 0;
    p->tok = 0;
    p->text[0] = '\0';
    p->number = 0;
    p->number_valid = 0;
    p->error[0] = '\0';
}

int gm_room_parse_memory(gm_room_parser *p, const void *data, long size, gm_room *out_room)
{
    if (p == NULL || out_room == NULL || size < 0) return 0;
    if (size > 0 && data == NULL) return 0;

    gm_prepare_parse(p, out_room);
    gm_src_init_memory(p, data, size);
    gm_skip_bom(p);
    gm_next(p);
    if (p->tok == GM_TOK_ERROR) return 0;
    if (!gm_parse_room_object(p, out_room)) return 0;
    if (p->tok != GM_TOK_EOF) {
        gm_set_error(p, "extra data after room object");
        return 0;
    }
    return 1;
}

int gm_room_parse_fp(gm_room_parser *p, FILE *fp, gm_room *out_room)
{
    if (p == NULL || fp == NULL || out_room == NULL) return 0;

    gm_prepare_parse(p, out_room);
    gm_src_init_file(p, fp);
    gm_skip_bom(p);
    gm_next(p);
    if (p->tok == GM_TOK_ERROR) return 0;
    if (!gm_parse_room_object(p, out_room)) return 0;
    if (p->tok != GM_TOK_EOF) {
        gm_set_error(p, "extra data after room object");
        return 0;
    }
    return 1;
}

int gm_room_load_file(gm_room_parser *p, const char *filename, gm_room *out_room)
{
    FILE *fp;
    int ok;

    if (p == NULL || filename == NULL || out_room == NULL) return 0;
    p->error[0] = '\0';
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        gm_copy_str(p->error, GMYY_ERR_CAP, "could not open file");
        return 0;
    }
    ok = gm_room_parse_fp(p, fp, out_room);
    fclose(fp);
    return ok;
}

int gm_room_find_layer_index(const gm_room *room, const char *name)
{
    int i;
    if (room == NULL || name == NULL) return -1;
    for (i = 0; i < room->layer_count; ++i) {
        if (gm_streq(room->layers[i].name, name)) return i;
    }
    return -1;
}

int gm_room_find_instance_index(const gm_room *room, const char *name)
{
    int i;
    if (room == NULL || name == NULL) return -1;
    for (i = 0; i < room->instance_count; ++i) {
        if (gm_streq(room->instances[i].name, name)) return i;
    }
    return -1;
}

const gm_room_layer *gm_room_find_layer(const gm_room *room, const char *name)
{
    int idx = gm_room_find_layer_index(room, name);
    if (idx < 0) return NULL;
    return &room->layers[idx];
}

const gm_room_instance *gm_room_find_instance(const gm_room *room, const char *name)
{
    int idx = gm_room_find_instance_index(room, name);
    if (idx < 0) return NULL;
    return &room->instances[idx];
}

static void gm_dsl_indent(FILE *out, int level)
{
    int i;
    for (i = 0; i < level; ++i) fputs("  ", out);
}

static void gm_room_dump_layer_dsl(FILE *out, const gm_room *room, int layer_index, int indent)
{
    const gm_room_layer *layer;
    const gm_room_instance *inst;
    char xs[32];
    char ys[32];
    int i;

    layer = &room->layers[layer_index];
    gm_dsl_indent(out, indent);
    fprintf(out, "layer \"%s\" type \"%s\" depth %ld visible %s {\n",
        layer->name, layer->type, layer->depth, layer->visible ? "true" : "false");

    for (i = 0; i < room->instance_count; ++i) {
        inst = &room->instances[i];
        if (inst->layer_index != layer_index) continue;
        gm_fix_to_cstr(inst->x, xs, (int)sizeof(xs), 3);
        gm_fix_to_cstr(inst->y, ys, (int)sizeof(ys), 3);
        gm_dsl_indent(out, indent + 1);
        fprintf(out, "instance \"%s\" object \"%s\" at %s %s;\n",
            inst->name, inst->object_ref.name, xs, ys);
    }

    for (i = 0; i < room->layer_count; ++i) {
        if (room->layers[i].parent_index == layer_index) gm_room_dump_layer_dsl(out, room, i, indent + 1);
    }

    gm_dsl_indent(out, indent);
    fprintf(out, "}\n");
}

void gm_room_dump_dsl(FILE *out, const gm_room *room)
{
    int i;
    if (out == NULL || room == NULL) return;

    fprintf(out, "room \"%s\" {\n", room->name);
    fprintf(out, "  size %ld %ld;\n", room->width, room->height);
    fprintf(out, "  persistent %s;\n\n", room->persistent ? "true" : "false");
    for (i = 0; i < room->layer_count; ++i) {
        if (room->layers[i].parent_index < 0) {
            gm_room_dump_layer_dsl(out, room, i, 1);
            fprintf(out, "\n");
        }
    }
    fprintf(out, "}\n");
}

void gm_room_dump_stats(FILE *out, const gm_room *room)
{
    int i;
    if (out == NULL || room == NULL) return;

    fprintf(out, "room=%s width=%ld height=%ld persistent=%d style=%d layers=%d instances=%d\n",
        room->name, room->width, room->height, room->persistent, room->source_style,
        room->layer_count, room->instance_count);

    for (i = 0; i < room->layer_count; ++i) {
        fprintf(out, "  [%d] parent=%d depth=%ld visible=%d instances=%d type=%s name=%s\n",
            i,
            room->layers[i].parent_index,
            room->layers[i].depth,
            room->layers[i].visible,
            room->layers[i].instance_count,
            room->layers[i].type,
            room->layers[i].name);
    }
}

const char *gm_room_last_error(const gm_room_parser *p)
{
    if (p == NULL) return "parser is NULL";
    if (p->error[0] == '\0') return "";
    return p->error;
}

const char *gm_patch_last_error(const gm_patch_set *ps)
{
    if (ps == NULL) return "patch set is NULL";
    return ps->error;
}

static void gm_patch_set_error(gm_patch_set *ps, long line_no, const char *msg)
{
    if (ps->error[0] != '\0') return;
    if (line_no > 0) sprintf(ps->error, "line %ld: %s", line_no, msg);
    else gm_copy_str(ps->error, GMYY_ERR_CAP, msg);
}

static int gm_patch_add(gm_patch_set *ps, const gm_patch_op *op, long line_no)
{
    if (ps->count >= GMYY_MAX_PATCHES) {
        gm_patch_set_error(ps, line_no, "too many patch operations for fixed array");
        return 0;
    }
    ps->ops[ps->count++] = *op;
    return 1;
}

static char *gm_patch_skip_ws(char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
    return s;
}

static int gm_patch_next_token(char **ps, char *dst, int cap)
{
    char *s;
    int out;
    int ch;

    s = gm_patch_skip_ws(*ps);
    if (*s == '\0' || *s == '#') {
        *ps = s;
        return 0;
    }
    if (s[0] == '/' && s[1] == '/') {
        *ps = s;
        return 0;
    }

    out = 0;
    if (*s == '"') {
        ++s;
        while (*s != '\0' && *s != '"') {
            ch = (unsigned char)*s++;
            if (ch == '\\') {
                ch = (unsigned char)*s++;
                switch (ch) {
                    case 'n': ch = '\n'; break;
                    case 'r': ch = '\r'; break;
                    case 't': ch = '\t'; break;
                    case '"': ch = '"'; break;
                    case '\\': ch = '\\'; break;
                    case '0': ch = '\0'; break;
                    default: break;
                }
            }
            if (out < cap - 1) dst[out++] = (char)ch;
        }
        if (*s == '"') ++s;
        dst[out] = '\0';
        *ps = s;
        return 1;
    }

    while (*s != '\0' && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') {
        if (*s == '#') break;
        if (s[0] == '/' && s[1] == '/') break;
        if (out < cap - 1) dst[out++] = *s;
        ++s;
    }
    dst[out] = '\0';
    *ps = s;
    return out > 0;
}


static int gm_patch_require_no_extra(gm_patch_set *ps, long line_no, char *rest)
{
    char tmp[GMYY_TEXT_CAP];
    if (gm_patch_next_token(&rest, tmp, (int)sizeof(tmp))) {
        gm_patch_set_error(ps, line_no, "unexpected extra token");
        return 0;
    }
    return 1;
}

static int gm_parse_bool_token(const char *s, int *out)
{
    if (gm_streq(s, "true") || gm_streq(s, "1")) { *out = 1; return 1; }
    if (gm_streq(s, "false") || gm_streq(s, "0")) { *out = 0; return 1; }
    return 0;
}

static int gm_parse_long_token(const char *s, long *out)
{
    gm_fix v;
    if (!gm_parse_fix_cstr(s, &v)) return 0;
    *out = gm_fix_to_int(v);
    return 1;
}

static int gm_parse_layer_type_token(const char *s, char *dst_type, int cap, int *out_kind)
{
    if (gm_streq(s, "instance") || gm_streq(s, "inst") || gm_streq(s, "instance_layer") || gm_streq(s, "GMRInstanceLayer")) {
        gm_copy_str(dst_type, cap, "GMRInstanceLayer");
        if (out_kind) *out_kind = GM_LAYER_KIND_INSTANCE;
        return 1;
    }
    if (gm_streq(s, "group") || gm_streq(s, "folder") || gm_streq(s, "layer_group") || gm_streq(s, "GMRLayerGroup")) {
        gm_copy_str(dst_type, cap, "GMRLayerGroup");
        if (out_kind) *out_kind = GM_LAYER_KIND_GROUP;
        return 1;
    }
    return 0;
}

int gm_patch_script_parse_file(gm_patch_set *ps, const char *filename)
{
    FILE *fp;
    char line[GMYY_SCRIPT_LINE_CAP];
    long line_no;

    char cmd[GMYY_TEXT_CAP];
    char a[GMYY_TEXT_CAP];
    char b[GMYY_TEXT_CAP];
    char c[GMYY_TEXT_CAP];
    char d[GMYY_TEXT_CAP];
    char e[GMYY_TEXT_CAP];
    char f[GMYY_TEXT_CAP];
    char *cur;
    gm_patch_op op;

    if (ps == NULL || filename == NULL) return 0;
    gm_patch_set_zero(ps);

    fp = fopen(filename, "rb");
    if (fp == NULL) {
        gm_patch_set_error(ps, 0, "could not open patch script");
        return 0;
    }

    line_no = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        ++line_no;
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            int ch;
            while ((ch = fgetc(fp)) != EOF && ch != '\n') {}
            gm_patch_set_error(ps, line_no, "patch line too long for fixed buffer");
            fclose(fp);
            return 0;
        }

        cur = line;
        if (!gm_patch_next_token(&cur, cmd, (int)sizeof(cmd))) continue;
        memset(&op, 0, sizeof(op));
        op.target_index = -1;

        if (gm_streq(cmd, "room.name")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) { gm_patch_set_error(ps, line_no, "room.name needs 1 argument"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_ROOM_NAME;
            gm_copy_str(op.s1, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "room.size")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "room.size needs width and height");
                break;
            }
            if (!gm_parse_long_token(a, &op.a) || !gm_parse_long_token(b, &op.b)) {
                gm_patch_set_error(ps, line_no, "room.size expects numeric width and height");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_ROOM_SIZE;
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "room.persistent")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) { gm_patch_set_error(ps, line_no, "room.persistent needs 1 argument"); break; }
            if (!gm_parse_bool_token(a, &op.flag)) { gm_patch_set_error(ps, line_no, "room.persistent expects true/false/1/0"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_ROOM_PERSISTENT;
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.rename")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.rename needs old and new names");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_RENAME;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.depth")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.depth needs name and depth");
                break;
            }
            if (!gm_parse_long_token(b, &op.a)) { gm_patch_set_error(ps, line_no, "layer.depth expects numeric depth"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_DEPTH;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.visible")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.visible needs name and bool");
                break;
            }
            if (!gm_parse_bool_token(b, &op.flag)) { gm_patch_set_error(ps, line_no, "layer.visible expects true/false/1/0"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_VISIBLE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.delete")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) { gm_patch_set_error(ps, line_no, "layer.delete needs 1 argument"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_DELETE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.add_root")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b)) || !gm_patch_next_token(&cur, c, (int)sizeof(c)) || !gm_patch_next_token(&cur, d, (int)sizeof(d))) {
                gm_patch_set_error(ps, line_no, "layer.add_root needs name type depth visible");
                break;
            }
            if (!gm_parse_layer_type_token(b, op.s2, GMYY_TYPE_CAP, NULL)) { gm_patch_set_error(ps, line_no, "layer.add_root type must be instance or group"); break; }
            if (!gm_parse_long_token(c, &op.a)) { gm_patch_set_error(ps, line_no, "layer.add_root depth expects a number"); break; }
            if (!gm_parse_bool_token(d, &op.flag)) { gm_patch_set_error(ps, line_no, "layer.add_root visible expects true/false/1/0"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_ADD_ROOT;
            gm_copy_str(op.s1, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.add_child")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b)) || !gm_patch_next_token(&cur, c, (int)sizeof(c)) || !gm_patch_next_token(&cur, d, (int)sizeof(d)) || !gm_patch_next_token(&cur, e, (int)sizeof(e))) {
                gm_patch_set_error(ps, line_no, "layer.add_child needs parent name type depth visible");
                break;
            }
            if (!gm_parse_layer_type_token(c, op.s2, GMYY_TYPE_CAP, NULL)) { gm_patch_set_error(ps, line_no, "layer.add_child type must be instance or group"); break; }
            if (!gm_parse_long_token(d, &op.a)) { gm_patch_set_error(ps, line_no, "layer.add_child depth expects a number"); break; }
            if (!gm_parse_bool_token(e, &op.flag)) { gm_patch_set_error(ps, line_no, "layer.add_child visible expects true/false/1/0"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_ADD_CHILD;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.reparent")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.reparent needs layer_name new_parent_layer");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_REPARENT;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.reroot") || gm_streq(cmd, "layer.to_root")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) {
                gm_patch_set_error(ps, line_no, "layer.reroot needs layer_name");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_REROOT;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.before")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.before needs layer_name sibling_ref");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_BEFORE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.after")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "layer.after needs layer_name sibling_ref");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_AFTER;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.first")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) {
                gm_patch_set_error(ps, line_no, "layer.first needs layer_name");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_FIRST;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "layer.last")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) {
                gm_patch_set_error(ps, line_no, "layer.last needs layer_name");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_LAYER_LAST;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.rename")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "instance.rename needs old and new names");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_RENAME;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.move")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b)) || !gm_patch_next_token(&cur, c, (int)sizeof(c))) {
                gm_patch_set_error(ps, line_no, "instance.move needs name x y");
                break;
            }
            if (!gm_parse_fix_cstr(b, &op.x) || !gm_parse_fix_cstr(c, &op.y)) {
                gm_patch_set_error(ps, line_no, "instance.move expects fixed-point numeric x y");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_MOVE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.object")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b)) || !gm_patch_next_token(&cur, c, (int)sizeof(c))) {
                gm_patch_set_error(ps, line_no, "instance.object needs instance_name object_name object_path");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_OBJECT;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            gm_copy_str(op.s2, GMYY_PATH_CAP, c);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.delete")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) { gm_patch_set_error(ps, line_no, "instance.delete needs 1 argument"); break; }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_DELETE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.relayer") || gm_streq(cmd, "instance.reparent")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "instance.relayer needs instance_name target_layer");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_RELAYER;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.before")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "instance.before needs instance_name sibling_ref");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_BEFORE;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.after")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b))) {
                gm_patch_set_error(ps, line_no, "instance.after needs instance_name sibling_ref");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_AFTER;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.first")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) {
                gm_patch_set_error(ps, line_no, "instance.first needs instance_name");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_FIRST;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.last")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a))) {
                gm_patch_set_error(ps, line_no, "instance.last needs instance_name");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_LAST;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else if (gm_streq(cmd, "instance.add")) {
            if (!gm_patch_next_token(&cur, a, (int)sizeof(a)) || !gm_patch_next_token(&cur, b, (int)sizeof(b)) || !gm_patch_next_token(&cur, c, (int)sizeof(c)) || !gm_patch_next_token(&cur, d, (int)sizeof(d)) || !gm_patch_next_token(&cur, e, (int)sizeof(e)) || !gm_patch_next_token(&cur, f, (int)sizeof(f))) {
                gm_patch_set_error(ps, line_no, "instance.add needs layer instance_name object_name object_path x y");
                break;
            }
            if (!gm_parse_fix_cstr(e, &op.x) || !gm_parse_fix_cstr(f, &op.y)) {
                gm_patch_set_error(ps, line_no, "instance.add expects fixed-point numeric x y");
                break;
            }
            if (!gm_patch_require_no_extra(ps, line_no, cur)) break;
            op.kind = GM_PATCH_INSTANCE_ADD;
            gm_copy_str(op.target_name, GMYY_NAME_CAP, a);
            gm_copy_str(op.s1, GMYY_NAME_CAP, b);
            gm_copy_str(op.s2, GMYY_NAME_CAP, c);
            gm_copy_str(op.s3, GMYY_PATH_CAP, d);
            if (!gm_patch_add(ps, &op, line_no)) break;
        } else {
            gm_patch_set_error(ps, line_no, "unknown patch command");
            break;
        }
    }

    fclose(fp);
    return ps->error[0] == '\0';
}

static void gm_patch_plan_zero(gm_patch_plan *plan)
{
    int i;
    memset(plan, 0, sizeof(*plan));
    for (i = 0; i < GMYY_MAX_LAYERS + 1; ++i) {
        plan->layer_head[i] = -1;
        plan->layer_tail[i] = -1;
    }
    for (i = 0; i < GMYY_MAX_LAYERS; ++i) {
        plan->instance_head[i] = -1;
        plan->instance_tail[i] = -1;
    }
}

static int gm_layer_type_to_kind(const char *type)
{
    if (gm_streq(type, "GMRInstanceLayer")) return GM_LAYER_KIND_INSTANCE;
    if (gm_streq(type, "GMRLayerGroup")) return GM_LAYER_KIND_GROUP;
    return GM_LAYER_KIND_UNKNOWN;
}

static int gm_layer_can_hold_instances_type(const char *type)
{
    return gm_layer_type_to_kind(type) == GM_LAYER_KIND_INSTANCE;
}

static int gm_plan_layer_parent_slot(int parent_index)
{
    return parent_index + 1;
}

static void gm_plan_clear_order_links(gm_patch_plan *plan)
{
    int i;
    for (i = 0; i < GMYY_MAX_LAYERS + 1; ++i) {
        plan->layer_head[i] = -1;
        plan->layer_tail[i] = -1;
    }
    for (i = 0; i < GMYY_MAX_LAYERS; ++i) {
        plan->instance_head[i] = -1;
        plan->instance_tail[i] = -1;
    }
    for (i = 0; i < plan->layer_count; ++i) {
        plan->layers[i].order_prev = -1;
        plan->layers[i].order_next = -1;
    }
    for (i = 0; i < plan->instance_count; ++i) {
        plan->instances[i].order_prev = -1;
        plan->instances[i].order_next = -1;
    }
}

static void gm_plan_layer_link_tail(gm_patch_plan *plan, int idx, int parent_index)
{
    int slot;
    int tail;
    slot = gm_plan_layer_parent_slot(parent_index);
    tail = plan->layer_tail[slot];
    plan->layers[idx].parent_index = parent_index;
    plan->layers[idx].order_prev = tail;
    plan->layers[idx].order_next = -1;
    if (tail >= 0) plan->layers[tail].order_next = idx;
    else plan->layer_head[slot] = idx;
    plan->layer_tail[slot] = idx;
}

static void gm_plan_layer_link_first(gm_patch_plan *plan, int idx, int parent_index)
{
    int slot;
    int head;
    slot = gm_plan_layer_parent_slot(parent_index);
    head = plan->layer_head[slot];
    plan->layers[idx].parent_index = parent_index;
    plan->layers[idx].order_prev = -1;
    plan->layers[idx].order_next = head;
    if (head >= 0) plan->layers[head].order_prev = idx;
    else plan->layer_tail[slot] = idx;
    plan->layer_head[slot] = idx;
}

static void gm_plan_layer_unlink(gm_patch_plan *plan, int idx)
{
    int slot;
    int prev;
    int next;
    slot = gm_plan_layer_parent_slot(plan->layers[idx].parent_index);
    prev = plan->layers[idx].order_prev;
    next = plan->layers[idx].order_next;
    if (prev >= 0) plan->layers[prev].order_next = next;
    else if (slot >= 0 && slot < GMYY_MAX_LAYERS + 1) plan->layer_head[slot] = next;
    if (next >= 0) plan->layers[next].order_prev = prev;
    else if (slot >= 0 && slot < GMYY_MAX_LAYERS + 1) plan->layer_tail[slot] = prev;
    plan->layers[idx].order_prev = -1;
    plan->layers[idx].order_next = -1;
}

static void gm_plan_layer_link_before(gm_patch_plan *plan, int idx, int ref)
{
    int slot;
    int prev;
    int parent_index;
    parent_index = plan->layers[ref].parent_index;
    slot = gm_plan_layer_parent_slot(parent_index);
    prev = plan->layers[ref].order_prev;
    plan->layers[idx].parent_index = parent_index;
    plan->layers[idx].order_prev = prev;
    plan->layers[idx].order_next = ref;
    if (prev >= 0) plan->layers[prev].order_next = idx;
    else plan->layer_head[slot] = idx;
    plan->layers[ref].order_prev = idx;
}

static void gm_plan_layer_link_after(gm_patch_plan *plan, int idx, int ref)
{
    int slot;
    int next;
    int parent_index;
    parent_index = plan->layers[ref].parent_index;
    slot = gm_plan_layer_parent_slot(parent_index);
    next = plan->layers[ref].order_next;
    plan->layers[idx].parent_index = parent_index;
    plan->layers[idx].order_prev = ref;
    plan->layers[idx].order_next = next;
    plan->layers[ref].order_next = idx;
    if (next >= 0) plan->layers[next].order_prev = idx;
    else plan->layer_tail[slot] = idx;
}

static void gm_plan_layer_move_to_tail(gm_patch_plan *plan, int idx, int parent_index)
{
    gm_plan_layer_unlink(plan, idx);
    gm_plan_layer_link_tail(plan, idx, parent_index);
}

static void gm_plan_layer_move_to_first(gm_patch_plan *plan, int idx)
{
    int parent_index;
    parent_index = plan->layers[idx].parent_index;
    gm_plan_layer_unlink(plan, idx);
    gm_plan_layer_link_first(plan, idx, parent_index);
}

static void gm_plan_layer_move_before(gm_patch_plan *plan, int idx, int ref)
{
    gm_plan_layer_unlink(plan, idx);
    gm_plan_layer_link_before(plan, idx, ref);
}

static void gm_plan_layer_move_after(gm_patch_plan *plan, int idx, int ref)
{
    gm_plan_layer_unlink(plan, idx);
    gm_plan_layer_link_after(plan, idx, ref);
}

static void gm_plan_instance_link_tail(gm_patch_plan *plan, int idx, int layer_index)
{
    int tail;
    tail = plan->instance_tail[layer_index];
    plan->instances[idx].layer_index = layer_index;
    plan->instances[idx].order_prev = tail;
    plan->instances[idx].order_next = -1;
    if (tail >= 0) plan->instances[tail].order_next = idx;
    else plan->instance_head[layer_index] = idx;
    plan->instance_tail[layer_index] = idx;
}

static void gm_plan_instance_link_first(gm_patch_plan *plan, int idx, int layer_index)
{
    int head;
    head = plan->instance_head[layer_index];
    plan->instances[idx].layer_index = layer_index;
    plan->instances[idx].order_prev = -1;
    plan->instances[idx].order_next = head;
    if (head >= 0) plan->instances[head].order_prev = idx;
    else plan->instance_tail[layer_index] = idx;
    plan->instance_head[layer_index] = idx;
}

static void gm_plan_instance_unlink(gm_patch_plan *plan, int idx)
{
    int layer_index;
    int prev;
    int next;
    layer_index = plan->instances[idx].layer_index;
    prev = plan->instances[idx].order_prev;
    next = plan->instances[idx].order_next;
    if (prev >= 0) plan->instances[prev].order_next = next;
    else if (layer_index >= 0 && layer_index < GMYY_MAX_LAYERS) plan->instance_head[layer_index] = next;
    if (next >= 0) plan->instances[next].order_prev = prev;
    else if (layer_index >= 0 && layer_index < GMYY_MAX_LAYERS) plan->instance_tail[layer_index] = prev;
    plan->instances[idx].order_prev = -1;
    plan->instances[idx].order_next = -1;
}

static void gm_plan_instance_link_before(gm_patch_plan *plan, int idx, int ref)
{
    int layer_index;
    int prev;
    layer_index = plan->instances[ref].layer_index;
    prev = plan->instances[ref].order_prev;
    plan->instances[idx].layer_index = layer_index;
    plan->instances[idx].order_prev = prev;
    plan->instances[idx].order_next = ref;
    if (prev >= 0) plan->instances[prev].order_next = idx;
    else plan->instance_head[layer_index] = idx;
    plan->instances[ref].order_prev = idx;
}

static void gm_plan_instance_link_after(gm_patch_plan *plan, int idx, int ref)
{
    int layer_index;
    int next;
    layer_index = plan->instances[ref].layer_index;
    next = plan->instances[ref].order_next;
    plan->instances[idx].layer_index = layer_index;
    plan->instances[idx].order_prev = ref;
    plan->instances[idx].order_next = next;
    plan->instances[ref].order_next = idx;
    if (next >= 0) plan->instances[next].order_prev = idx;
    else plan->instance_tail[layer_index] = idx;
}

static void gm_plan_instance_move_to_tail(gm_patch_plan *plan, int idx, int layer_index)
{
    gm_plan_instance_unlink(plan, idx);
    gm_plan_instance_link_tail(plan, idx, layer_index);
}

static void gm_plan_instance_move_to_first(gm_patch_plan *plan, int idx)
{
    int layer_index;
    layer_index = plan->instances[idx].layer_index;
    gm_plan_instance_unlink(plan, idx);
    gm_plan_instance_link_first(plan, idx, layer_index);
}

static void gm_plan_instance_move_before(gm_patch_plan *plan, int idx, int ref)
{
    gm_plan_instance_unlink(plan, idx);
    gm_plan_instance_link_before(plan, idx, ref);
}

static void gm_plan_instance_move_after(gm_patch_plan *plan, int idx, int ref)
{
    gm_plan_instance_unlink(plan, idx);
    gm_plan_instance_link_after(plan, idx, ref);
}

static void gm_plan_build_default_orders(gm_patch_plan *plan)
{
    int i;
    gm_plan_clear_order_links(plan);
    for (i = 0; i < plan->layer_count; ++i) {
        if (!plan->layers[i].exists) continue;
        gm_plan_layer_link_tail(plan, i, plan->layers[i].parent_index);
    }
    for (i = 0; i < plan->instance_count; ++i) {
        if (!plan->instances[i].exists) continue;
        if (plan->instances[i].layer_index < 0 || plan->instances[i].layer_index >= GMYY_MAX_LAYERS) continue;
        gm_plan_instance_link_tail(plan, i, plan->instances[i].layer_index);
    }
}

static int gm_plan_find_layer_active(const gm_patch_plan *plan, const char *name)
{
    int i;
    for (i = 0; i < plan->layer_count; ++i) {
        if (!plan->layers[i].exists) continue;
        if (gm_streq(plan->layers[i].name, name)) return i;
    }
    return -1;
}

static int gm_plan_find_instance_active(const gm_patch_plan *plan, const char *name)
{
    int i;
    for (i = 0; i < plan->instance_count; ++i) {
        if (!plan->instances[i].exists) continue;
        if (gm_streq(plan->instances[i].name, name)) return i;
    }
    return -1;
}

static int gm_plan_layer_name_conflict(const gm_patch_plan *plan, const char *name, int except_index)
{
    int i;
    for (i = 0; i < plan->layer_count; ++i) {
        if (i == except_index) continue;
        if (!plan->layers[i].exists) continue;
        if (gm_streq(plan->layers[i].name, name)) return 1;
    }
    return 0;
}

static int gm_plan_instance_name_conflict(const gm_patch_plan *plan, const char *name, int except_index)
{
    int i;
    for (i = 0; i < plan->instance_count; ++i) {
        if (i == except_index) continue;
        if (!plan->instances[i].exists) continue;
        if (gm_streq(plan->instances[i].name, name)) return 1;
    }
    return 0;
}

static int gm_plan_layer_is_descendant(const gm_patch_plan *plan, int idx, int ancestor)
{
    while (idx >= 0) {
        if (idx == ancestor) return 1;
        idx = plan->layers[idx].parent_index;
    }
    return 0;
}

static void gm_plan_delete_layer_recursive(gm_patch_plan *plan, int idx)
{
    int i;
    for (i = 0; i < plan->instance_count; ++i) {
        if (!plan->instances[i].exists) continue;
        if (gm_plan_layer_is_descendant(plan, plan->instances[i].layer_index, idx)) {
            gm_plan_instance_unlink(plan, i);
            plan->instances[i].exists = 0;
        }
    }
    for (i = 0; i < plan->layer_count; ++i) {
        if (!plan->layers[i].exists) continue;
        if (gm_plan_layer_is_descendant(plan, i, idx)) {
            gm_plan_layer_unlink(plan, i);
            plan->layers[i].exists = 0;
        }
    }
}

static int gm_patch_plan_build_internal(gm_patch_plan *plan, gm_patch_set *ps, const gm_room *room)
{
    int i;
    int idx;
    int parent_idx;

    if (plan == NULL || ps == NULL || room == NULL) return 0;
    gm_patch_plan_zero(plan);
    ps->error[0] = '\0';

    plan->room_style = room->source_style;
    gm_copy_str(plan->room_name, GMYY_NAME_CAP, room->name);
    plan->width = room->width;
    plan->height = room->height;
    plan->persistent = room->persistent;

    plan->layer_count = room->layer_count;
    for (i = 0; i < room->layer_count; ++i) {
        plan->layers[i].exists = 1;
        plan->layers[i].original_index = i;
        plan->layers[i].original_parent_index = room->layers[i].parent_index;
        plan->layers[i].parent_index = room->layers[i].parent_index;
        plan->layers[i].kind = gm_layer_type_to_kind(room->layers[i].type);
        gm_copy_str(plan->layers[i].type, GMYY_TYPE_CAP, room->layers[i].type);
        gm_copy_str(plan->layers[i].name, GMYY_NAME_CAP, room->layers[i].name);
        plan->layers[i].depth = room->layers[i].depth;
        plan->layers[i].visible = room->layers[i].visible;
    }

    plan->instance_count = room->instance_count;
    for (i = 0; i < room->instance_count; ++i) {
        plan->instances[i].exists = 1;
        plan->instances[i].original_index = i;
        plan->instances[i].original_layer_index = room->instances[i].layer_index;
        plan->instances[i].layer_index = room->instances[i].layer_index;
        gm_copy_str(plan->instances[i].name, GMYY_NAME_CAP, room->instances[i].name);
        gm_copy_str(plan->instances[i].object_ref.name, GMYY_NAME_CAP, room->instances[i].object_ref.name);
        gm_copy_str(plan->instances[i].object_ref.path, GMYY_PATH_CAP, room->instances[i].object_ref.path);
        plan->instances[i].x = room->instances[i].x;
        plan->instances[i].y = room->instances[i].y;
    }

    gm_plan_build_default_orders(plan);

    for (i = 0; i < ps->count; ++i) {
        gm_patch_op *op;
        op = &ps->ops[i];
        op->target_index = -1;

        switch (op->kind) {
            case GM_PATCH_ROOM_NAME:
                gm_copy_str(plan->room_name, GMYY_NAME_CAP, op->s1);
                break;

            case GM_PATCH_ROOM_SIZE:
                plan->width = op->a;
                plan->height = op->b;
                break;

            case GM_PATCH_ROOM_PERSISTENT:
                plan->persistent = op->flag;
                break;

            case GM_PATCH_LAYER_RENAME:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                if (gm_plan_layer_name_conflict(plan, op->s1, idx)) { sprintf(ps->error, "layer name already exists: '%s'", op->s1); return 0; }
                gm_copy_str(plan->layers[idx].name, GMYY_NAME_CAP, op->s1);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_DEPTH:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                plan->layers[idx].depth = op->a;
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_VISIBLE:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                plan->layers[idx].visible = op->flag;
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_DELETE:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                gm_plan_delete_layer_recursive(plan, idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_ADD_ROOT:
                if (plan->layer_count >= GMYY_MAX_LAYERS) { gm_copy_str(ps->error, GMYY_ERR_CAP, "too many layers after layer.add_root"); return 0; }
                if (gm_plan_layer_name_conflict(plan, op->s1, -1)) { sprintf(ps->error, "layer name already exists: '%s'", op->s1); return 0; }
                idx = plan->layer_count++;
                memset(&plan->layers[idx], 0, sizeof(plan->layers[idx]));
                plan->layers[idx].exists = 1;
                plan->layers[idx].original_index = -1;
                plan->layers[idx].original_parent_index = -1;
                plan->layers[idx].parent_index = -1;
                plan->layers[idx].kind = gm_layer_type_to_kind(op->s2);
                gm_copy_str(plan->layers[idx].type, GMYY_TYPE_CAP, op->s2);
                gm_copy_str(plan->layers[idx].name, GMYY_NAME_CAP, op->s1);
                plan->layers[idx].depth = op->a;
                plan->layers[idx].visible = op->flag;
                gm_plan_layer_link_tail(plan, idx, -1);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_ADD_CHILD:
                parent_idx = gm_plan_find_layer_active(plan, op->target_name);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve parent layer '%s'", op->target_name); return 0; }
                if (plan->layer_count >= GMYY_MAX_LAYERS) { gm_copy_str(ps->error, GMYY_ERR_CAP, "too many layers after layer.add_child"); return 0; }
                if (gm_plan_layer_name_conflict(plan, op->s1, -1)) { sprintf(ps->error, "layer name already exists: '%s'", op->s1); return 0; }
                idx = plan->layer_count++;
                memset(&plan->layers[idx], 0, sizeof(plan->layers[idx]));
                plan->layers[idx].exists = 1;
                plan->layers[idx].original_index = -1;
                plan->layers[idx].original_parent_index = -1;
                plan->layers[idx].parent_index = parent_idx;
                plan->layers[idx].kind = gm_layer_type_to_kind(op->s2);
                gm_copy_str(plan->layers[idx].type, GMYY_TYPE_CAP, op->s2);
                gm_copy_str(plan->layers[idx].name, GMYY_NAME_CAP, op->s1);
                plan->layers[idx].depth = op->a;
                plan->layers[idx].visible = op->flag;
                gm_plan_layer_link_tail(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_REPARENT:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_layer_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve new parent layer '%s'", op->s1); return 0; }
                if (idx == parent_idx) { sprintf(ps->error, "layer '%s' cannot be parented to itself", op->target_name); return 0; }
                if (gm_plan_layer_is_descendant(plan, parent_idx, idx)) { sprintf(ps->error, "layer '%s' cannot be parented under its own descendant '%s'", op->target_name, op->s1); return 0; }
                gm_plan_layer_move_to_tail(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_REROOT:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                gm_plan_layer_move_to_tail(plan, idx, -1);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_BEFORE:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_layer_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve sibling layer '%s'", op->s1); return 0; }
                if (idx == parent_idx) { sprintf(ps->error, "layer '%s' cannot be moved before itself", op->target_name); return 0; }
                if (plan->layers[idx].parent_index != plan->layers[parent_idx].parent_index) { sprintf(ps->error, "layers '%s' and '%s' are not siblings", op->target_name, op->s1); return 0; }
                gm_plan_layer_move_before(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_AFTER:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_layer_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve sibling layer '%s'", op->s1); return 0; }
                if (idx == parent_idx) { sprintf(ps->error, "layer '%s' cannot be moved after itself", op->target_name); return 0; }
                if (plan->layers[idx].parent_index != plan->layers[parent_idx].parent_index) { sprintf(ps->error, "layers '%s' and '%s' are not siblings", op->target_name, op->s1); return 0; }
                gm_plan_layer_move_after(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_FIRST:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                gm_plan_layer_move_to_first(plan, idx);
                op->target_index = idx;
                break;

            case GM_PATCH_LAYER_LAST:
                idx = gm_plan_find_layer_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve layer '%s'", op->target_name); return 0; }
                gm_plan_layer_move_to_tail(plan, idx, plan->layers[idx].parent_index);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_RENAME:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                if (gm_plan_instance_name_conflict(plan, op->s1, idx)) { sprintf(ps->error, "instance name already exists: '%s'", op->s1); return 0; }
                gm_copy_str(plan->instances[idx].name, GMYY_NAME_CAP, op->s1);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_MOVE:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                plan->instances[idx].x = op->x;
                plan->instances[idx].y = op->y;
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_OBJECT:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                gm_copy_str(plan->instances[idx].object_ref.name, GMYY_NAME_CAP, op->s1);
                gm_copy_str(plan->instances[idx].object_ref.path, GMYY_PATH_CAP, op->s2);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_DELETE:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                gm_plan_instance_unlink(plan, idx);
                plan->instances[idx].exists = 0;
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_RELAYER:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_layer_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve target layer '%s'", op->s1); return 0; }
                if (!gm_layer_can_hold_instances_type(plan->layers[parent_idx].type)) { sprintf(ps->error, "layer '%s' is not an instance layer", op->s1); return 0; }
                gm_plan_instance_move_to_tail(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_BEFORE:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_instance_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve sibling instance '%s'", op->s1); return 0; }
                if (idx == parent_idx) { sprintf(ps->error, "instance '%s' cannot be moved before itself", op->target_name); return 0; }
                if (plan->instances[idx].layer_index != plan->instances[parent_idx].layer_index) { sprintf(ps->error, "instances '%s' and '%s' are not siblings", op->target_name, op->s1); return 0; }
                gm_plan_instance_move_before(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_AFTER:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                parent_idx = gm_plan_find_instance_active(plan, op->s1);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve sibling instance '%s'", op->s1); return 0; }
                if (idx == parent_idx) { sprintf(ps->error, "instance '%s' cannot be moved after itself", op->target_name); return 0; }
                if (plan->instances[idx].layer_index != plan->instances[parent_idx].layer_index) { sprintf(ps->error, "instances '%s' and '%s' are not siblings", op->target_name, op->s1); return 0; }
                gm_plan_instance_move_after(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_FIRST:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                gm_plan_instance_move_to_first(plan, idx);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_LAST:
                idx = gm_plan_find_instance_active(plan, op->target_name);
                if (idx < 0) { sprintf(ps->error, "cannot resolve instance '%s'", op->target_name); return 0; }
                gm_plan_instance_move_to_tail(plan, idx, plan->instances[idx].layer_index);
                op->target_index = idx;
                break;

            case GM_PATCH_INSTANCE_ADD:
                parent_idx = gm_plan_find_layer_active(plan, op->target_name);
                if (parent_idx < 0) { sprintf(ps->error, "cannot resolve target layer '%s'", op->target_name); return 0; }
                if (!gm_layer_can_hold_instances_type(plan->layers[parent_idx].type)) { sprintf(ps->error, "layer '%s' is not an instance layer", op->target_name); return 0; }
                if (plan->instance_count >= GMYY_MAX_INSTANCES) { gm_copy_str(ps->error, GMYY_ERR_CAP, "too many instances after instance.add"); return 0; }
                if (gm_plan_instance_name_conflict(plan, op->s1, -1)) { sprintf(ps->error, "instance name already exists: '%s'", op->s1); return 0; }
                idx = plan->instance_count++;
                memset(&plan->instances[idx], 0, sizeof(plan->instances[idx]));
                plan->instances[idx].exists = 1;
                plan->instances[idx].original_index = -1;
                plan->instances[idx].original_layer_index = -1;
                plan->instances[idx].layer_index = parent_idx;
                gm_copy_str(plan->instances[idx].name, GMYY_NAME_CAP, op->s1);
                gm_copy_str(plan->instances[idx].object_ref.name, GMYY_NAME_CAP, op->s2);
                gm_copy_str(plan->instances[idx].object_ref.path, GMYY_PATH_CAP, op->s3);
                plan->instances[idx].x = op->x;
                plan->instances[idx].y = op->y;
                gm_plan_instance_link_tail(plan, idx, parent_idx);
                op->target_index = idx;
                break;

            default:
                break;
        }
    }

    return 1;
}

int gm_patch_resolve(gm_patch_set *ps, const gm_room *room)
{
    gm_patch_plan plan;
    return gm_patch_plan_build_internal(&plan, ps, room);
}

static void gm_out_indent(FILE *out, int indent)
{
    int i;
    for (i = 0; i < indent; ++i) fputs("  ", out);
}

static void gm_out_json_string(FILE *out, const char *s)
{
    int ch;
    fputc('"', out);
    while ((ch = (unsigned char)*s++) != 0) {
        switch (ch) {
            case '"': fputs("\\\"", out); break;
            case '\\': fputs("\\\\", out); break;
            case '\b': fputs("\\b", out); break;
            case '\f': fputs("\\f", out); break;
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            default:
                if (ch < 32) fprintf(out, "\\u%04X", ch);
                else fputc(ch, out);
                break;
        }
    }
    fputc('"', out);
}

static int gm_tx_write_number(FILE *out, long v)
{
    fprintf(out, "%ld", v);
    return 1;
}

static int gm_tx_write_bool(FILE *out, int v)
{
    fputs(v ? "true" : "false", out);
    return 1;
}

static int gm_tx_write_fix(FILE *out, gm_fix v)
{
    char buf[32];
    int len;
    gm_fix_to_cstr(v, buf, (int)sizeof(buf), 5);
    len = (int)strlen(buf);
    while (len > 0 && buf[len - 1] == '0') buf[--len] = '\0';
    if (len > 0 && buf[len - 1] == '.') buf[--len] = '\0';
    if (strchr(buf, '.') == NULL) strcat(buf, ".0");
    fputs(buf, out);
    return 1;
}

static const char *gm_style_name_key(const gm_patch_plan *plan)
{
    return (plan->room_style == GM_YY_STYLE_NEW) ? "%Name" : "name";
}

static void gm_tx_field_prefix(gm_transform_ctx *t, int *first, const char *key)
{
    if (*first) fputc('\n', t->out);
    else fputs(",\n", t->out);
    gm_out_indent(t->out, t->indent);
    gm_out_json_string(t->out, key);
    fputs(": ", t->out);
    *first = 0;
}

static int gm_plan_layer_needs_external_emit(const gm_patch_plan *plan, int idx, int parent_index)
{
    const gm_plan_layer *layer;
    layer = &plan->layers[idx];
    if (!layer->exists) return 0;
    if (layer->parent_index != parent_index) return 0;
    if (layer->original_index < 0) return 1;
    return layer->original_parent_index != parent_index;
}

static int gm_plan_has_external_layers(const gm_patch_plan *plan, int parent_index)
{
    int i;
    for (i = 0; i < plan->layer_count; ++i) {
        if (gm_plan_layer_needs_external_emit(plan, i, parent_index)) return 1;
    }
    return 0;
}

static int gm_plan_instance_needs_external_emit(const gm_patch_plan *plan, int idx, int layer_index)
{
    const gm_plan_instance *inst;
    inst = &plan->instances[idx];
    if (!inst->exists) return 0;
    if (inst->layer_index != layer_index) return 0;
    if (inst->original_index < 0) return 1;
    return inst->original_layer_index != layer_index;
}

static int gm_plan_has_added_instances(const gm_patch_plan *plan, int layer_index)
{
    int i;
    for (i = 0; i < plan->instance_count; ++i) {
        if (gm_plan_instance_needs_external_emit(plan, i, layer_index)) return 1;
    }
    return 0;
}

static int gm_tx_write_value(gm_transform_ctx *t, int scope_kind, int obj_index);
static int gm_tx_write_object(gm_transform_ctx *t, int scope_kind, int obj_index);
static int gm_tx_write_array_generic(gm_transform_ctx *t);
static int gm_tx_write_layers_array(gm_transform_ctx *t, int parent_index);
static int gm_tx_write_instances_array(gm_transform_ctx *t, int layer_index);
static int gm_tx_emit_added_layers_array(gm_transform_ctx *t, int parent_index);
static int gm_tx_emit_added_instances_array(gm_transform_ctx *t, int layer_index);
static int gm_tx_emit_generated_layer(gm_transform_ctx *t, int plan_index);
static int gm_tx_emit_generated_instance(gm_transform_ctx *t, int plan_index);
static int gm_tx_emit_captured_layer(gm_transform_ctx *t, int plan_index);
static int gm_tx_emit_captured_instance(gm_transform_ctx *t, int plan_index);
static int gm_tx_emit_object_ref(FILE *out, const gm_patch_plan *plan, const gm_resource_ref *ref, int indent);
static int gm_tx_emit_room_settings(FILE *out, const gm_patch_plan *plan, int indent);
static int gm_capture_moved_instances_file(const char *input_room_filename, gm_room_parser *parser, const gm_patch_plan *plan, gm_transplant_bank *bank);

static int gm_tx_emit_object_ref(FILE *out, const gm_patch_plan *plan, const gm_resource_ref *ref, int indent)
{
    const char *name_key;
    int first;

    name_key = gm_style_name_key(plan);
    first = 1;
    fputs("{", out);
    indent += 1;
    if (first) fputc('\n', out); else fputs(",\n", out);
    gm_out_indent(out, indent);
    gm_out_json_string(out, name_key);
    fputs(": ", out);
    gm_out_json_string(out, ref->name);
    first = 0;
    fputs(",\n", out);
    gm_out_indent(out, indent);
    gm_out_json_string(out, "path");
    fputs(": ", out);
    gm_out_json_string(out, ref->path);
    indent -= 1;
    fputc('\n', out);
    gm_out_indent(out, indent);
    fputc('}', out);
    return 1;
}

static int gm_tx_emit_captured_layer(gm_transform_ctx *t, int plan_index)
{
    FILE *fp;
    gm_room_parser subp;
    gm_room_parser *saved_p;
    int saved_next_layer;
    int saved_next_instance;
    int ok;

    if (t->bank == NULL) {
        gm_set_error(t->p, "internal error: missing transplant bank");
        return 0;
    }
    fp = t->bank->layer_fp[plan_index];
    if (fp == NULL) {
        gm_set_error(t->p, "internal error: missing captured layer node");
        return 0;
    }

    gm_parser_zero(&subp);
    rewind(fp);
    gm_src_init_file(&subp, fp);
    gm_skip_bom(&subp);
    gm_next(&subp);
    if (subp.tok == GM_TOK_ERROR) {
        gm_copy_str(t->p->error, GMYY_ERR_CAP, subp.error);
        return 0;
    }

    saved_p = t->p;
    saved_next_layer = t->next_layer_index;
    saved_next_instance = t->next_instance_index;

    t->p = &subp;
    t->next_layer_index = plan_index + 1;
    t->next_instance_index = t->bank->layer_start_instance[plan_index];

    ok = gm_tx_write_object(t, GM_SCOPE_LAYER, plan_index);
    if (ok && subp.tok != GM_TOK_EOF) {
        gm_set_error(&subp, "extra data after captured layer node");
        ok = 0;
    }
    if (!ok) gm_copy_str(saved_p->error, GMYY_ERR_CAP, subp.error);

    t->p = saved_p;
    t->next_layer_index = saved_next_layer;
    t->next_instance_index = saved_next_instance;
    return ok;
}

static int gm_tx_emit_captured_instance(gm_transform_ctx *t, int plan_index)
{
    FILE *fp;
    int ch;
    int need_outer_indent;

    if (t->bank == NULL) {
        gm_set_error(t->p, "internal error: missing transplant bank");
        return 0;
    }
    fp = t->bank->instance_fp[plan_index];
    if (fp == NULL) {
        gm_set_error(t->p, "internal error: missing captured instance node");
        return 0;
    }
    rewind(fp);
    need_outer_indent = 0;
    while ((ch = fgetc(fp)) != EOF) {
        if (need_outer_indent) {
            gm_out_indent(t->out, t->indent);
            need_outer_indent = 0;
        }
        fputc(ch, t->out);
        if (ch == '\n') need_outer_indent = 1;
    }
    if (ferror(fp)) {
        gm_set_error(t->p, "error reading captured instance node");
        return 0;
    }
    return 1;
}

static int gm_tx_emit_added_instances_array(gm_transform_ctx *t, int layer_index)
{
    int idx;
    int first;

    fputs("[", t->out);
    first = 1;
    if (layer_index >= 0 && layer_index < GMYY_MAX_LAYERS) {
        idx = t->plan->instance_head[layer_index];
        while (idx >= 0) {
            const gm_plan_instance *inst;
            inst = &t->plan->instances[idx];
            if (inst->exists && !t->emitted_instances[idx]) {
                if (first) {
                    fputc('\n', t->out);
                    t->indent += 1;
                } else {
                    fputs(",\n", t->out);
                }
                gm_out_indent(t->out, t->indent);
                if (inst->original_index >= 0) {
                    if (!gm_tx_emit_captured_instance(t, idx)) return 0;
                } else {
                    if (!gm_tx_emit_generated_instance(t, idx)) return 0;
                }
                t->emitted_instances[idx] = 1;
                first = 0;
            }
            idx = inst->order_next;
        }
    }
    if (!first) {
        t->indent -= 1;
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc(']', t->out);
    return 1;
}

static int gm_tx_emit_added_layers_array(gm_transform_ctx *t, int parent_index)
{
    int idx;
    int first;
    int slot;

    fputs("[", t->out);
    first = 1;
    slot = gm_plan_layer_parent_slot(parent_index);
    idx = t->plan->layer_head[slot];
    while (idx >= 0) {
        const gm_plan_layer *layer;
        layer = &t->plan->layers[idx];
        if (layer->exists && !t->emitted_layers[idx]) {
            if (first) {
                fputc('\n', t->out);
                t->indent += 1;
            } else {
                fputs(",\n", t->out);
            }
            gm_out_indent(t->out, t->indent);
            if (layer->original_index >= 0) {
                if (!gm_tx_emit_captured_layer(t, idx)) return 0;
            } else {
                if (!gm_tx_emit_generated_layer(t, idx)) return 0;
            }
            t->emitted_layers[idx] = 1;
            first = 0;
        }
        idx = layer->order_next;
    }
    if (!first) {
        t->indent -= 1;
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc(']', t->out);
    return 1;
}

static int gm_tx_emit_generated_instance(gm_transform_ctx *t, int plan_index)
{
    const gm_plan_instance *inst;
    int first;
    const char *name_key;

    inst = &t->plan->instances[plan_index];
    name_key = gm_style_name_key(t->plan);
    first = 1;
    fputs("{", t->out);
    t->indent += 1;

    if (t->plan->room_style == GM_YY_STYLE_NEW) {
        gm_tx_field_prefix(t, &first, "$GMRInstance");
        gm_out_json_string(t->out, "v1");
    } else {
        gm_tx_field_prefix(t, &first, "resourceType");
        gm_out_json_string(t->out, "GMRInstance");
        gm_tx_field_prefix(t, &first, "resourceVersion");
        gm_out_json_string(t->out, "1.0");
    }
    gm_tx_field_prefix(t, &first, name_key);
    gm_out_json_string(t->out, inst->name);
    gm_tx_field_prefix(t, &first, "objectId");
    gm_tx_emit_object_ref(t->out, t->plan, &inst->object_ref, t->indent);
    gm_tx_field_prefix(t, &first, "x");
    gm_tx_write_fix(t->out, inst->x);
    gm_tx_field_prefix(t, &first, "y");
    gm_tx_write_fix(t->out, inst->y);

    t->indent -= 1;
    if (!first) {
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc('}', t->out);
    return 1;
}

static int gm_tx_emit_generated_layer(gm_transform_ctx *t, int plan_index)
{
    const gm_plan_layer *layer;
    int first;
    const char *name_key;
    char marker[GMYY_TYPE_CAP + 2];

    layer = &t->plan->layers[plan_index];
    name_key = gm_style_name_key(t->plan);
    first = 1;
    fputs("{", t->out);
    t->indent += 1;

    if (t->plan->room_style == GM_YY_STYLE_NEW) {
        marker[0] = '$';
        marker[1] = '\0';
        strncat(marker, layer->type, GMYY_TYPE_CAP - 1);
        marker[GMYY_TYPE_CAP] = '\0';
        gm_tx_field_prefix(t, &first, marker);
        gm_out_json_string(t->out, "v1");
    } else {
        gm_tx_field_prefix(t, &first, "resourceType");
        gm_out_json_string(t->out, layer->type);
    }
    gm_tx_field_prefix(t, &first, name_key);
    gm_out_json_string(t->out, layer->name);
    gm_tx_field_prefix(t, &first, "depth");
    gm_tx_write_number(t->out, layer->depth);
    gm_tx_field_prefix(t, &first, "visible");
    gm_tx_write_bool(t->out, layer->visible);

    if (gm_layer_can_hold_instances_type(layer->type)) {
        gm_tx_field_prefix(t, &first, "instances");
        gm_tx_emit_added_instances_array(t, plan_index);
    }

    gm_tx_field_prefix(t, &first, "layers");
    gm_tx_emit_added_layers_array(t, plan_index);

    t->indent -= 1;
    if (!first) {
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc('}', t->out);
    return 1;
}

static int gm_tx_emit_room_settings(FILE *out, const gm_patch_plan *plan, int indent)
{
    fputs("{\n", out);
    indent += 1;
    gm_out_indent(out, indent);
    gm_out_json_string(out, "Width");
    fputs(": ", out);
    fprintf(out, "%ld", plan->width);
    fputs(",\n", out);
    gm_out_indent(out, indent);
    gm_out_json_string(out, "Height");
    fputs(": ", out);
    fprintf(out, "%ld", plan->height);
    fputs(",\n", out);
    gm_out_indent(out, indent);
    gm_out_json_string(out, "persistent");
    fputs(": ", out);
    fputs(plan->persistent ? "true" : "false", out);
    indent -= 1;
    fputc('\n', out);
    gm_out_indent(out, indent);
    fputc('}', out);
    return 1;
}

static int gm_tx_write_array_generic(gm_transform_ctx *t)
{
    gm_room_parser *p;
    int first;

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected array during transform")) return 0;

    fputs("[", t->out);
    gm_next(p);
    first = 1;

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside array"); return 0; }
        if (first) {
            fputc('\n', t->out);
            t->indent += 1;
        } else {
            fputs(",\n", t->out);
        }
        gm_out_indent(t->out, t->indent);
        if (!gm_tx_write_value(t, GM_SCOPE_OTHER, -1)) return 0;
        first = 0;
        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' during transform");
            return 0;
        }
    }

    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    if (!first) {
        t->indent -= 1;
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc(']', t->out);
    return 1;
}

static int gm_tx_consume_layers_array(gm_transform_ctx *t);

static int gm_tx_consume_instances_array(gm_transform_ctx *t)
{
    gm_room_parser *p;
    int idx;

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected instances array during consume")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside instances array during consume"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            idx = t->next_instance_index++;
            if (idx < 0 || idx >= t->plan->instance_count) {
                gm_set_error(p, "instance index overflow during consume");
                return 0;
            }
            if (!gm_skip_value(p)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in instances array during consume");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_tx_consume_layer_object(gm_transform_ctx *t)
{
    gm_room_parser *p;
    char key[GMYY_TEXT_CAP];

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected layer object during consume")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layer object during consume"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected layer key during consume")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during consume")) return 0;
        gm_next(p);

        if (gm_streq(key, "instances")) {
            if (!gm_tx_consume_instances_array(t)) return 0;
        } else if (gm_streq(key, "layers")) {
            if (!gm_tx_consume_layers_array(t)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' in layer object during consume");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);
    return 1;
}

static int gm_tx_consume_layers_array(gm_transform_ctx *t)
{
    gm_room_parser *p;
    int idx;

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected layers array during consume")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layers array during consume"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            idx = t->next_layer_index++;
            if (idx < 0 || idx >= t->plan->layer_count) {
                gm_set_error(p, "layer index overflow during consume");
                return 0;
            }
            if (!gm_tx_consume_layer_object(t)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in layers array during consume");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_tx_write_layers_array(gm_transform_ctx *t, int parent_index)
{
    if (!gm_tx_consume_layers_array(t)) return 0;
    return gm_tx_emit_added_layers_array(t, parent_index);
}

static int gm_tx_write_instances_array(gm_transform_ctx *t, int layer_index)
{
    if (!gm_tx_consume_instances_array(t)) return 0;
    return gm_tx_emit_added_instances_array(t, layer_index);
}

static int gm_tx_write_object(gm_transform_ctx *t, int scope_kind, int obj_index)
{
    gm_room_parser *p;
    int first;
    char key[GMYY_TEXT_CAP];
    int child_scope;
    int saw_name;
    int saw_layers;
    int saw_instances;
    int saw_depth;
    int saw_visible;
    int saw_x;
    int saw_y;
    int saw_object_id;
    int saw_objref_name;
    int saw_objref_path;
    int saw_width;
    int saw_height;
    int saw_persistent;
    int saw_room_settings;

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected object during transform")) return 0;

    fputs("{", t->out);
    gm_next(p);

    first = 1;
    saw_name = 0;
    saw_layers = 0;
    saw_instances = 0;
    saw_depth = 0;
    saw_visible = 0;
    saw_x = 0;
    saw_y = 0;
    saw_object_id = 0;
    saw_objref_name = 0;
    saw_objref_path = 0;
    saw_width = 0;
    saw_height = 0;
    saw_persistent = 0;
    saw_room_settings = 0;
    t->indent += 1;

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside object"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected object key during transform")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during transform")) return 0;
        gm_next(p);

        gm_tx_field_prefix(t, &first, key);

        if (scope_kind == GM_SCOPE_ROOM && gm_keyeq2(key, "name", "%Name")) saw_name = 1;
        if (scope_kind == GM_SCOPE_ROOM && gm_streq(key, "layers")) saw_layers = 1;
        if (scope_kind == GM_SCOPE_ROOM && gm_streq(key, "roomSettings")) saw_room_settings = 1;
        if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_keyeq2(key, "Width", "width")) saw_width = 1;
        if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_keyeq2(key, "Height", "height")) saw_height = 1;
        if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_streq(key, "persistent")) saw_persistent = 1;
        if (scope_kind == GM_SCOPE_LAYER && gm_keyeq2(key, "name", "%Name")) saw_name = 1;
        if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "layers")) saw_layers = 1;
        if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "instances")) saw_instances = 1;
        if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "depth")) saw_depth = 1;
        if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "visible")) saw_visible = 1;
        if (scope_kind == GM_SCOPE_INSTANCE && gm_keyeq2(key, "name", "%Name")) saw_name = 1;
        if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "x")) saw_x = 1;
        if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "y")) saw_y = 1;
        if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "objectId")) saw_object_id = 1;
        if (scope_kind == GM_SCOPE_INSTANCE_OBJECTREF && gm_keyeq2(key, "name", "%Name")) saw_objref_name = 1;
        if (scope_kind == GM_SCOPE_INSTANCE_OBJECTREF && gm_streq(key, "path")) saw_objref_path = 1;

        if (scope_kind == GM_SCOPE_ROOM && gm_streq(key, "roomSettings")) {
            child_scope = GM_SCOPE_ROOM_SETTINGS;
        } else if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "objectId")) {
            child_scope = GM_SCOPE_INSTANCE_OBJECTREF;
        } else {
            child_scope = GM_SCOPE_OTHER;
        }

        if (scope_kind == GM_SCOPE_ROOM && gm_keyeq2(key, "name", "%Name")) {
            if (!gm_skip_value(p)) return 0;
            gm_out_json_string(t->out, t->plan->room_name);
        } else if (scope_kind == GM_SCOPE_ROOM && gm_streq(key, "layers")) {
            if (!gm_tx_write_layers_array(t, -1)) return 0;
        } else if (scope_kind == GM_SCOPE_ROOM && gm_streq(key, "roomSettings")) {
            if (!gm_tx_write_object(t, GM_SCOPE_ROOM_SETTINGS, -1)) return 0;
        } else if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_keyeq2(key, "Width", "width")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_number(t->out, t->plan->width);
        } else if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_keyeq2(key, "Height", "height")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_number(t->out, t->plan->height);
        } else if (scope_kind == GM_SCOPE_ROOM_SETTINGS && gm_streq(key, "persistent")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_bool(t->out, t->plan->persistent);
        } else if (scope_kind == GM_SCOPE_LAYER && gm_keyeq2(key, "name", "%Name")) {
            if (!gm_skip_value(p)) return 0;
            gm_out_json_string(t->out, t->plan->layers[obj_index].name);
        } else if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "depth")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_number(t->out, t->plan->layers[obj_index].depth);
        } else if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "visible")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_bool(t->out, t->plan->layers[obj_index].visible);
        } else if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "layers")) {
            if (!gm_tx_write_layers_array(t, obj_index)) return 0;
        } else if (scope_kind == GM_SCOPE_LAYER && gm_streq(key, "instances")) {
            if (!gm_tx_write_instances_array(t, obj_index)) return 0;
        } else if (scope_kind == GM_SCOPE_INSTANCE && gm_keyeq2(key, "name", "%Name")) {
            if (!gm_skip_value(p)) return 0;
            gm_out_json_string(t->out, t->plan->instances[obj_index].name);
        } else if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "x")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_fix(t->out, t->plan->instances[obj_index].x);
        } else if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "y")) {
            if (!gm_skip_value(p)) return 0;
            gm_tx_write_fix(t->out, t->plan->instances[obj_index].y);
        } else if (scope_kind == GM_SCOPE_INSTANCE && gm_streq(key, "objectId")) {
            if (p->tok == GM_TOK_LBRACE) {
                if (!gm_tx_write_object(t, GM_SCOPE_INSTANCE_OBJECTREF, obj_index)) return 0;
            } else {
                if (!gm_skip_value(p)) return 0;
                gm_tx_emit_object_ref(t->out, t->plan, &t->plan->instances[obj_index].object_ref, t->indent);
            }
        } else if (scope_kind == GM_SCOPE_INSTANCE_OBJECTREF && gm_keyeq2(key, "name", "%Name")) {
            if (!gm_skip_value(p)) return 0;
            gm_out_json_string(t->out, t->plan->instances[obj_index].object_ref.name);
        } else if (scope_kind == GM_SCOPE_INSTANCE_OBJECTREF && gm_streq(key, "path")) {
            if (!gm_skip_value(p)) return 0;
            gm_out_json_string(t->out, t->plan->instances[obj_index].object_ref.path);
        } else {
            if (!gm_tx_write_value(t, child_scope, obj_index)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' during transform");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);

    if (scope_kind == GM_SCOPE_ROOM) {
        if (!saw_name) {
            gm_tx_field_prefix(t, &first, gm_style_name_key(t->plan));
            gm_out_json_string(t->out, t->plan->room_name);
        }
        if (!saw_room_settings) {
            gm_tx_field_prefix(t, &first, "roomSettings");
            gm_tx_emit_room_settings(t->out, t->plan, t->indent);
        }
        if (!saw_layers && gm_plan_has_external_layers(t->plan, -1)) {
            gm_tx_field_prefix(t, &first, "layers");
            gm_tx_emit_added_layers_array(t, -1);
        }
    } else if (scope_kind == GM_SCOPE_ROOM_SETTINGS) {
        if (!saw_width) {
            gm_tx_field_prefix(t, &first, "Width");
            gm_tx_write_number(t->out, t->plan->width);
        }
        if (!saw_height) {
            gm_tx_field_prefix(t, &first, "Height");
            gm_tx_write_number(t->out, t->plan->height);
        }
        if (!saw_persistent) {
            gm_tx_field_prefix(t, &first, "persistent");
            gm_tx_write_bool(t->out, t->plan->persistent);
        }
    } else if (scope_kind == GM_SCOPE_LAYER) {
        if (!saw_name) {
            gm_tx_field_prefix(t, &first, gm_style_name_key(t->plan));
            gm_out_json_string(t->out, t->plan->layers[obj_index].name);
        }
        if (!saw_depth) {
            gm_tx_field_prefix(t, &first, "depth");
            gm_tx_write_number(t->out, t->plan->layers[obj_index].depth);
        }
        if (!saw_visible) {
            gm_tx_field_prefix(t, &first, "visible");
            gm_tx_write_bool(t->out, t->plan->layers[obj_index].visible);
        }
        if (!saw_instances && gm_plan_has_added_instances(t->plan, obj_index)) {
            gm_tx_field_prefix(t, &first, "instances");
            gm_tx_emit_added_instances_array(t, obj_index);
        }
        if (!saw_layers && gm_plan_has_external_layers(t->plan, obj_index)) {
            gm_tx_field_prefix(t, &first, "layers");
            gm_tx_emit_added_layers_array(t, obj_index);
        }
    } else if (scope_kind == GM_SCOPE_INSTANCE) {
        if (!saw_name) {
            gm_tx_field_prefix(t, &first, gm_style_name_key(t->plan));
            gm_out_json_string(t->out, t->plan->instances[obj_index].name);
        }
        if (!saw_object_id) {
            gm_tx_field_prefix(t, &first, "objectId");
            gm_tx_emit_object_ref(t->out, t->plan, &t->plan->instances[obj_index].object_ref, t->indent);
        }
        if (!saw_x) {
            gm_tx_field_prefix(t, &first, "x");
            gm_tx_write_fix(t->out, t->plan->instances[obj_index].x);
        }
        if (!saw_y) {
            gm_tx_field_prefix(t, &first, "y");
            gm_tx_write_fix(t->out, t->plan->instances[obj_index].y);
        }
    } else if (scope_kind == GM_SCOPE_INSTANCE_OBJECTREF) {
        if (!saw_objref_name) {
            gm_tx_field_prefix(t, &first, gm_style_name_key(t->plan));
            gm_out_json_string(t->out, t->plan->instances[obj_index].object_ref.name);
        }
        if (!saw_objref_path) {
            gm_tx_field_prefix(t, &first, "path");
            gm_out_json_string(t->out, t->plan->instances[obj_index].object_ref.path);
        }
    }

    t->indent -= 1;
    if (!first) {
        fputc('\n', t->out);
        gm_out_indent(t->out, t->indent);
    }
    fputc('}', t->out);
    return 1;
}

static int gm_tx_write_value(gm_transform_ctx *t, int scope_kind, int obj_index)
{
    gm_room_parser *p;
    p = t->p;
    switch (p->tok) {
        case GM_TOK_LBRACE:
            return gm_tx_write_object(t, scope_kind, obj_index);
        case GM_TOK_LBRACKET:
            return gm_tx_write_array_generic(t);
        case GM_TOK_STRING:
            gm_out_json_string(t->out, p->text);
            gm_next(p);
            return 1;
        case GM_TOK_NUMBER:
            fputs(p->text, t->out);
            gm_next(p);
            return 1;
        case GM_TOK_TRUE:
            fputs("true", t->out);
            gm_next(p);
            return 1;
        case GM_TOK_FALSE:
            fputs("false", t->out);
            gm_next(p);
            return 1;
        case GM_TOK_NULL:
            fputs("null", t->out);
            gm_next(p);
            return 1;
        default:
            gm_set_error(p, "bad value during transform");
            return 0;
    }
}


static int gm_cap_scan_layers_array(gm_transform_ctx *t, int parent_index);
static int gm_cap_scan_room_object(gm_transform_ctx *t);
static int gm_cap_scan_layer_object(gm_transform_ctx *t, int parent_index);
static int gm_cap_scan_instances_array(gm_transform_ctx *t, int layer_index);

static int gm_cap_scan_instances_array(gm_transform_ctx *t, int layer_index)
{
    gm_room_parser *p;
    int idx;

    (void)layer_index;
    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected instances array during capture")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside instances array during capture"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            gm_transform_ctx sub;
            idx = t->next_instance_index++;
            if (idx < 0 || idx >= t->plan->instance_count) {
                gm_set_error(p, "instance index overflow during capture");
                return 0;
            }
            if (t->plan->instances[idx].original_index >= 0) {
                FILE *tmp;
                tmp = tmpfile();
                if (tmp == NULL) {
                    gm_set_error(p, "could not create temp transplant file");
                    return 0;
                }
                memset(&sub, 0, sizeof(sub));
                sub.p = p;
                sub.out = tmp;
                sub.plan = t->plan;
                sub.bank = t->bank;
                sub.indent = 0;
                if (!gm_tx_write_object(&sub, GM_SCOPE_INSTANCE, idx)) {
                    fclose(tmp);
                    return 0;
                }
                rewind(tmp);
                t->bank->instance_fp[idx] = tmp;
            } else {
                if (!gm_skip_value(p)) return 0;
            }
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in instances array during capture");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_cap_scan_layer_object(gm_transform_ctx *t, int parent_index)
{
    gm_room_parser *p;
    int idx;
    char key[GMYY_TEXT_CAP];

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected layer object during capture")) return 0;
    idx = t->next_layer_index++;
    if (idx < 0 || idx >= t->plan->layer_count) {
        gm_set_error(p, "layer index overflow during capture");
        return 0;
    }
    (void)parent_index;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layer object during capture"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected layer key during capture")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during layer capture")) return 0;
        gm_next(p);

        if (gm_streq(key, "instances")) {
            if (!gm_cap_scan_instances_array(t, idx)) return 0;
        } else if (gm_streq(key, "layers")) {
            if (!gm_cap_scan_layers_array(t, idx)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' in layer object during capture");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);
    return 1;
}

static int gm_cap_scan_layers_array(gm_transform_ctx *t, int parent_index)
{
    gm_room_parser *p;

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected layers array during capture")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layers array during capture"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            if (!gm_cap_scan_layer_object(t, parent_index)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in layers array during capture");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_cap_scan_room_object(gm_transform_ctx *t)
{
    gm_room_parser *p;
    char key[GMYY_TEXT_CAP];

    p = t->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected room object during capture")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside room object during capture"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected room key during capture")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during room capture")) return 0;
        gm_next(p);

        if (gm_streq(key, "layers")) {
            if (!gm_cap_scan_layers_array(t, -1)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' in room object during capture");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);
    return 1;
}

static int gm_capture_moved_instances_file(const char *input_room_filename, gm_room_parser *parser, const gm_patch_plan *plan, gm_transplant_bank *bank)
{
    FILE *in;
    gm_transform_ctx t;

    gm_transplant_bank_zero(bank);
    in = fopen(input_room_filename, "rb");
    if (in == NULL) {
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not reopen input room for capture");
        return 0;
    }

    gm_parser_zero(parser);
    gm_src_init_file(parser, in);
    gm_skip_bom(parser);
    gm_next(parser);
    if (parser->tok == GM_TOK_ERROR) {
        fclose(in);
        return 0;
    }

    memset(&t, 0, sizeof(t));
    t.p = parser;
    t.plan = plan;
    t.bank = bank;
    t.next_layer_index = 0;
    t.next_instance_index = 0;

    if (!gm_cap_scan_room_object(&t)) {
        fclose(in);
        return 0;
    }
    if (parser->tok != GM_TOK_EOF) {
        gm_set_error(parser, "extra data after captured room object");
        fclose(in);
        return 0;
    }
    fclose(in);
    return 1;
}

typedef struct gm_layer_capture_seek {
    gm_room_parser *p;
    const gm_patch_plan *plan;
    int target_layer_index;
    int next_layer_index;
    int next_instance_index;
    int start_instance_index;
    int found;
    FILE *out;
} gm_layer_capture_seek;

static int gm_copy_raw_value_to_file(gm_room_parser *p, FILE *out, const gm_patch_plan *plan)
{
    gm_transform_ctx t;
    memset(&t, 0, sizeof(t));
    t.p = p;
    t.out = out;
    t.plan = plan;
    t.indent = 0;
    return gm_tx_write_value(&t, GM_SCOPE_OTHER, -1);
}

static int gm_seek_layer_in_layers_array(gm_layer_capture_seek *s);

static int gm_seek_skip_instances_array(gm_layer_capture_seek *s)
{
    gm_room_parser *p;
    p = s->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected instances array during layer seek")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside instances array during layer seek"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            s->next_instance_index += 1;
            if (!gm_skip_value(p)) return 0;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in instances array during layer seek");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_seek_skip_layer_object(gm_layer_capture_seek *s)
{
    gm_room_parser *p;
    char key[GMYY_TEXT_CAP];

    p = s->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected layer object during layer seek")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layer object during layer seek"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected layer key during layer seek")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during layer seek")) return 0;
        gm_next(p);

        if (gm_streq(key, "instances")) {
            if (!gm_seek_skip_instances_array(s)) return 0;
        } else if (gm_streq(key, "layers")) {
            if (!gm_seek_layer_in_layers_array(s)) return 0;
            if (s->found) return 1;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' in layer object during layer seek");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);
    return 1;
}

static int gm_seek_layer_in_layers_array(gm_layer_capture_seek *s)
{
    gm_room_parser *p;
    int idx;

    p = s->p;
    if (!gm_expect(p, GM_TOK_LBRACKET, "expected layers array during layer seek")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACKET) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside layers array during layer seek"); return 0; }
        if (p->tok == GM_TOK_LBRACE) {
            idx = s->next_layer_index++;
            if (idx == s->target_layer_index) {
                s->start_instance_index = s->next_instance_index;
                if (!gm_copy_raw_value_to_file(p, s->out, s->plan)) return 0;
                s->found = 1;
                return 1;
            }
            if (!gm_seek_skip_layer_object(s)) return 0;
            if (s->found) return 1;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACKET) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACKET) {
            gm_set_error(p, "expected ',' or ']' in layers array during layer seek");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACKET) gm_next(p);
    return 1;
}

static int gm_seek_layer_in_room_object(gm_layer_capture_seek *s)
{
    gm_room_parser *p;
    char key[GMYY_TEXT_CAP];

    p = s->p;
    if (!gm_expect(p, GM_TOK_LBRACE, "expected room object during layer seek")) return 0;
    gm_next(p);

    while (p->tok != GM_TOK_RBRACE) {
        if (p->tok == GM_TOK_EOF) { gm_set_error(p, "unexpected EOF inside room object during layer seek"); return 0; }
        if (!gm_expect(p, GM_TOK_STRING, "expected room key during layer seek")) return 0;
        gm_copy_str(key, (int)sizeof(key), p->text);
        gm_next(p);
        if (!gm_expect(p, GM_TOK_COLON, "expected ':' during layer seek")) return 0;
        gm_next(p);

        if (gm_streq(key, "layers")) {
            if (!gm_seek_layer_in_layers_array(s)) return 0;
            if (s->found) return 1;
        } else {
            if (!gm_skip_value(p)) return 0;
        }

        if (p->tok == GM_TOK_COMMA) {
            gm_next(p);
            if (p->tok == GM_TOK_RBRACE) break;
            continue;
        }
        if (p->tok != GM_TOK_RBRACE) {
            gm_set_error(p, "expected ',' or '}' in room object during layer seek");
            return 0;
        }
    }
    if (p->tok == GM_TOK_RBRACE) gm_next(p);
    return 1;
}

static int gm_capture_one_moved_layer_file(const char *input_room_filename, gm_room_parser *parser, const gm_patch_plan *plan, gm_transplant_bank *bank, int layer_index)
{
    FILE *in;
    FILE *tmp;
    gm_layer_capture_seek seek;

    in = fopen(input_room_filename, "rb");
    if (in == NULL) {
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not reopen input room for layer capture");
        return 0;
    }

    tmp = tmpfile();
    if (tmp == NULL) {
        fclose(in);
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not create temp layer transplant file");
        return 0;
    }

    gm_parser_zero(parser);
    gm_src_init_file(parser, in);
    gm_skip_bom(parser);
    gm_next(parser);
    if (parser->tok == GM_TOK_ERROR) {
        fclose(in);
        fclose(tmp);
        return 0;
    }

    memset(&seek, 0, sizeof(seek));
    seek.p = parser;
    seek.plan = plan;
    seek.target_layer_index = layer_index;
    seek.next_layer_index = 0;
    seek.next_instance_index = 0;
    seek.start_instance_index = 0;
    seek.out = tmp;

    if (!gm_seek_layer_in_room_object(&seek)) {
        fclose(in);
        fclose(tmp);
        return 0;
    }
    fclose(in);

    if (!seek.found) {
        fclose(tmp);
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not locate moved layer subtree for capture");
        return 0;
    }

    rewind(tmp);
    bank->layer_fp[layer_index] = tmp;
    bank->layer_start_instance[layer_index] = seek.start_instance_index;
    return 1;
}

static int gm_capture_moved_layers_file(const char *input_room_filename, gm_room_parser *parser, const gm_patch_plan *plan, gm_transplant_bank *bank)
{
    int i;
    for (i = 0; i < plan->layer_count; ++i) {
        if (plan->layers[i].original_index < 0) continue;
        if (!gm_capture_one_moved_layer_file(input_room_filename, parser, plan, bank, i)) return 0;
    }
    return 1;
}

static int gm_room_transform_stream(FILE *in, FILE *out, gm_room_parser *parser, const gm_patch_plan *plan, gm_transplant_bank *bank)
{
    gm_transform_ctx t;

    gm_parser_zero(parser);
    gm_src_init_file(parser, in);
    gm_skip_bom(parser);
    gm_next(parser);
    if (parser->tok == GM_TOK_ERROR) return 0;

    memset(&t, 0, sizeof(t));
    t.p = parser;
    t.out = out;
    t.plan = plan;
    t.bank = bank;
    t.indent = 0;
    t.next_layer_index = 0;
    t.next_instance_index = 0;

    if (!gm_tx_write_object(&t, GM_SCOPE_ROOM, -1)) return 0;
    if (parser->tok != GM_TOK_EOF) {
        gm_set_error(parser, "extra data after transformed room object");
        return 0;
    }
    fputc('\n', out);
    return 1;
}

int gm_room_patch_file(
    const char *input_room_filename,
    const char *script_filename,
    const char *output_room_filename,
    gm_room_parser *parser,
    gm_patch_set *patches,
    gm_room *scratch_room)
{
    FILE *in;
    FILE *out;
    int ok;
    gm_patch_plan plan;
    gm_transplant_bank bank;

    if (input_room_filename == NULL || script_filename == NULL || output_room_filename == NULL || parser == NULL || patches == NULL || scratch_room == NULL) return 0;

    gm_transplant_bank_zero(&bank);
    if (!gm_room_load_file(parser, input_room_filename, scratch_room)) return 0;
    if (!gm_patch_script_parse_file(patches, script_filename)) return 0;
    if (!gm_patch_plan_build_internal(&plan, patches, scratch_room)) return 0;
    if (!gm_capture_moved_instances_file(input_room_filename, parser, &plan, &bank)) {
        gm_transplant_bank_close(&bank);
        return 0;
    }
    if (!gm_capture_moved_layers_file(input_room_filename, parser, &plan, &bank)) {
        gm_transplant_bank_close(&bank);
        return 0;
    }

    in = fopen(input_room_filename, "rb");
    if (in == NULL) {
        gm_transplant_bank_close(&bank);
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not reopen input room for transform");
        return 0;
    }
    out = fopen(output_room_filename, "wb");
    if (out == NULL) {
        fclose(in);
        gm_transplant_bank_close(&bank);
        gm_copy_str(parser->error, GMYY_ERR_CAP, "could not open output room file");
        return 0;
    }

    ok = gm_room_transform_stream(in, out, parser, &plan, &bank);
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    gm_transplant_bank_close(&bank);
    return ok;
}

#ifdef GMYY_DEMO
static void gm_print_usage(const char *argv0)
{
    fprintf(stderr,
        "usage:\n"
        "  %s dump room.yy\n"
        "  %s stats room.yy\n"
        "  %s patch input.yy patch.gmp output.yy\n",
        argv0, argv0, argv0);
}

int main(int argc, char **argv)
{
    gm_room_parser parser;
    gm_room room;
    gm_patch_set patches;

    gm_parser_zero(&parser);
    gm_room_zero(&room);
    gm_patch_set_zero(&patches);

    if (argc < 3) {
        gm_print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "dump") == 0) {
        if (argc != 3) {
            gm_print_usage(argv[0]);
            return 1;
        }
        if (!gm_room_load_file(&parser, argv[2], &room)) {
            fprintf(stderr, "parse error: %s\n", gm_room_last_error(&parser));
            return 2;
        }
        gm_room_dump_dsl(stdout, &room);
        return 0;
    }

    if (strcmp(argv[1], "stats") == 0) {
        if (argc != 3) {
            gm_print_usage(argv[0]);
            return 1;
        }
        if (!gm_room_load_file(&parser, argv[2], &room)) {
            fprintf(stderr, "parse error: %s\n", gm_room_last_error(&parser));
            return 2;
        }
        gm_room_dump_stats(stdout, &room);
        return 0;
    }

    if (strcmp(argv[1], "patch") == 0) {
        if (argc != 5) {
            gm_print_usage(argv[0]);
            return 1;
        }
        if (!gm_room_patch_file(argv[2], argv[3], argv[4], &parser, &patches, &room)) {
            if (gm_patch_last_error(&patches)[0] != '\0') fprintf(stderr, "patch error: %s\n", gm_patch_last_error(&patches));
            else fprintf(stderr, "error: %s\n", gm_room_last_error(&parser));
            return 3;
        }
        return 0;
    }

    gm_print_usage(argv[0]);
    return 1;
}
#endif
