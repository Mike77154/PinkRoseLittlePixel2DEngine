#include "nakama_camera_dsl/nakama_camera_dsl.h"

static int nkd_lex_add(nkd_program *p, int type, const char *text, nkd_fx value, int line)
{
    nkd_token *t;
    if (p->token_count >= NKD_MAX_TOKENS) {
        nkd_set_error(p, "too many tokens near line %d", 0, line);
        return 0;
    }
    t = &p->tokens[p->token_count];
    t->type = type;
    t->line = line;
    t->value = value;
    nkd_text_copy(t->text, NKD_MAX_IDENT + 1, text);
    p->token_count += 1;
    return 1;
}

static int nkd_lex_number(nkd_program *p, const char **io_s, int line)
{
    const char *s;
    char text[NKD_MAX_IDENT + 1];
    int len;
    int sign;
    long whole;
    long frac;
    int frac_digits;
    nkd_fx value;

    s = *io_s;
    len = 0;
    sign = 1;
    whole = 0;
    frac = 0;
    frac_digits = 0;

    if (*s == '-') {
        sign = -1;
        if (len < NKD_MAX_IDENT) {
            text[len] = *s;
            len += 1;
        }
        s += 1;
    }

    if (!nkd_ascii_is_digit(*s)) {
        nkd_set_error(p, "bad number near line %d", 0, line);
        return 0;
    }

    while (nkd_ascii_is_digit(*s)) {
        whole = whole * 10L + (long) (*s - '0');
        if (len < NKD_MAX_IDENT) {
            text[len] = *s;
            len += 1;
        }
        s += 1;
    }

    if (*s == '.') {
        if (len < NKD_MAX_IDENT) {
            text[len] = *s;
            len += 1;
        }
        s += 1;
        while (nkd_ascii_is_digit(*s)) {
            if (frac_digits < 6) {
                frac = frac * 10L + (long) (*s - '0');
                frac_digits += 1;
            }
            if (len < NKD_MAX_IDENT) {
                text[len] = *s;
                len += 1;
            }
            s += 1;
        }
    }

    text[len] = '\0';
    value = nkd_fx_from_parts(sign, whole, frac, frac_digits);
    *io_s = s;
    return nkd_lex_add(p, NKD_T_NUMBER, text, value, line);
}

int nkd_lex(nkd_program *p, const char *source)
{
    const char *s;
    int line;
    int type;
    char text[NKD_MAX_IDENT + 1];
    int len;

    if (p == 0 || source == 0) {
        return 0;
    }
    p->token_count = 0;
    p->error[0] = '\0';
    s = source;
    line = 1;

    while (*s != '\0') {
        if (*s == ' ' || *s == '\t' || *s == '\r') {
            s += 1;
        } else if (*s == '\n' || *s == ';') {
            if (!nkd_lex_add(p, NKD_T_NEWLINE, "\\n", 0, line)) {
                return 0;
            }
            if (*s == '\n') {
                line += 1;
            }
            s += 1;
        } else if (*s == '#') {
            while (*s != '\0' && *s != '\n') {
                s += 1;
            }
        } else if (*s == '/' && s[1] == '/') {
            while (*s != '\0' && *s != '\n') {
                s += 1;
            }
        } else if (*s == '{') {
            if (!nkd_lex_add(p, NKD_T_LBRACE, "{", 0, line)) {
                return 0;
            }
            s += 1;
        } else if (*s == '}') {
            if (!nkd_lex_add(p, NKD_T_RBRACE, "}", 0, line)) {
                return 0;
            }
            s += 1;
        } else if (*s == ':') {
            if (!nkd_lex_add(p, NKD_T_COLON, ":", 0, line)) {
                return 0;
            }
            s += 1;
        } else if (*s == '/') {
            if (!nkd_lex_add(p, NKD_T_SLASH, "/", 0, line)) {
                return 0;
            }
            s += 1;
        } else if (*s == '-' || nkd_ascii_is_digit(*s)) {
            if (!nkd_lex_number(p, &s, line)) {
                return 0;
            }
        } else if (nkd_ascii_is_alpha(*s)) {
            len = 0;
            while (nkd_ascii_is_alnum(*s)) {
                if (len < NKD_MAX_IDENT) {
                    text[len] = *s;
                    len += 1;
                }
                s += 1;
            }
            text[len] = '\0';
            type = nkd_registry_keyword(text);
            if (!nkd_lex_add(p, type, text, 0, line)) {
                return 0;
            }
        } else {
            nkd_set_error(p, "unknown character near line %d", 0, line);
            return 0;
        }
    }

    return nkd_lex_add(p, NKD_T_EOF, "EOF", 0, line);
}
