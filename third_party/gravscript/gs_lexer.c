#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "gs_cfg.h"
#include "gs_lexer.h"

static const struct
{
    const char *name;
    gs_u8 kind;
} gs_keywords[] =
{
    { "world",    GS_TOK_K_WORLD },
    { "material", GS_TOK_K_MATERIAL },
    { "body",     GS_TOK_K_BODY },
    { "zone",     GS_TOK_K_ZONE },
    { "rule",     GS_TOK_K_RULE },
    { "when",     GS_TOK_K_WHEN },
    { "and",      GS_TOK_K_AND },
    { "call",     GS_TOK_K_CALL },
    { "enters",   GS_TOK_K_ENTERS },
    { "exits",    GS_TOK_K_EXITS },
    { "yes",      GS_TOK_K_YES },
    { "no",       GS_TOK_K_NO },
    { "on",       GS_TOK_K_ON },
    { "off",      GS_TOK_K_OFF },
    { "auto",     GS_TOK_K_AUTO }
};

const char *gs_tok_name(gs_u8 kind)
{
    switch (kind)
    {
    case GS_TOK_EOF: return "EOF";
    case GS_TOK_NL: return "NL";
    case GS_TOK_INDENT: return "INDENT";
    case GS_TOK_DEDENT: return "DEDENT";
    case GS_TOK_ID: return "ID";
    case GS_TOK_NUMBER: return "NUMBER";
    case GS_TOK_STRING: return "STRING";
    case GS_TOK_UNIT: return "UNIT";
    case GS_TOK_COLON: return ":";
    case GS_TOK_COMMA: return ",";
    case GS_TOK_DOT: return ".";
    case GS_TOK_DOTDOT: return "..";
    case GS_TOK_AT: return "@";
    case GS_TOK_HASH: return "#";
    case GS_TOK_ARROW: return "->";
    case GS_TOK_LPAREN: return "(";
    case GS_TOK_RPAREN: return ")";
    case GS_TOK_EQ: return "=";
    case GS_TOK_EQEQ: return "==";
    case GS_TOK_NEQ: return "!=";
    case GS_TOK_LT: return "<";
    case GS_TOK_LE: return "<=";
    case GS_TOK_GT: return ">";
    case GS_TOK_GE: return ">=";
    case GS_TOK_MOD_ADD: return "+n";
    case GS_TOK_MOD_SUB: return "-n";
    case GS_TOK_MOD_MUL: return "xn";
    case GS_TOK_MOD_DIV: return "/n";
    case GS_TOK_MOD_NOISE: return "~n";
    case GS_TOK_K_WORLD: return "world";
    case GS_TOK_K_MATERIAL: return "material";
    case GS_TOK_K_BODY: return "body";
    case GS_TOK_K_ZONE: return "zone";
    case GS_TOK_K_RULE: return "rule";
    case GS_TOK_K_WHEN: return "when";
    case GS_TOK_K_AND: return "and";
    case GS_TOK_K_CALL: return "call";
    case GS_TOK_K_ENTERS: return "enters";
    case GS_TOK_K_EXITS: return "exits";
    case GS_TOK_K_YES: return "yes";
    case GS_TOK_K_NO: return "no";
    case GS_TOK_K_ON: return "on";
    case GS_TOK_K_OFF: return "off";
    case GS_TOK_K_AUTO: return "auto";
    default: return "?";
    }
}

static int gs_is_ident_start(int ch)
{
    return isalpha(ch) || ch == '_';
}

static int gs_is_ident_char(int ch)
{
    return isalnum(ch) || ch == '_';
}

static int gs_is_unit_char(int ch)
{
    return isalnum(ch) || ch == '_' || ch == '/' || ch == '^';
}

static void gs_push_token(GsToken *out, gs_u16 *count, gs_u16 cap, gs_u8 kind, gs_u16 line, gs_u16 col)
{
    GsToken *tk;
    if (*count >= cap)
        return;
    tk = &out[*count];
    tk->kind = kind;
    tk->line = line;
    tk->col = col;
    tk->sym = GS_INVALID_U16;
    tk->off = 0;
    tk->len = 0;
    tk->f32 = 0.0f;
    *count = (gs_u16)(*count + 1u);
}

static int gs_emit_indent_tokens(GsLexer *lx, GsToken *out, gs_u16 cap, gs_u16 *count, GsDiag *diag)
{
    gs_u16 spaces;
    gs_u16 curr;

    spaces = 0;
    while (lx->pos < lx->len && lx->src[lx->pos] == ' ')
    {
        ++spaces;
        ++lx->pos;
        ++lx->col;
    }

    if (lx->pos < lx->len && lx->src[lx->pos] == '\t')
    {
        gs_diag_set(diag, lx->line, lx->col, 101, "tabs are not allowed");
        return 0;
    }

    if (lx->pos < lx->len && (lx->src[lx->pos] == '\n' || lx->src[lx->pos] == '\r'))
        return 1;

    curr = lx->indent[lx->indent_top];
    if (spaces > curr)
    {
        if (lx->indent_top + 1u >= GS_MAX_INDENT)
        {
            gs_diag_set(diag, lx->line, lx->col, 102, "indent stack overflow");
            return 0;
        }
        lx->indent_top = (gs_u8)(lx->indent_top + 1u);
        lx->indent[lx->indent_top] = spaces;
        gs_push_token(out, count, cap, GS_TOK_INDENT, lx->line, 1);
    }
    else if (spaces < curr)
    {
        while (lx->indent_top > 0u && spaces < lx->indent[lx->indent_top])
        {
            lx->indent_top = (gs_u8)(lx->indent_top - 1u);
            gs_push_token(out, count, cap, GS_TOK_DEDENT, lx->line, 1);
        }
        if (spaces != lx->indent[lx->indent_top])
        {
            gs_diag_set(diag, lx->line, lx->col, 103, "inconsistent indentation");
            return 0;
        }
    }

    return 1;
}

static int gs_lex_number(const char *src, gs_u32 len, gs_u32 pos, gs_u32 *end_pos, gs_f32 *out)
{
    char buf[64];
    gs_u32 at;
    gs_u32 n;

    at = pos;
    n = 0;

    while (at < len && isdigit((unsigned char)src[at]))
    {
        if (n + 1u < sizeof(buf))
            buf[n++] = src[at];
        ++at;
    }

    if (at < len && src[at] == '.' && (at + 1u >= len || src[at + 1u] != '.'))
    {
        if (n + 1u < sizeof(buf))
            buf[n++] = src[at];
        ++at;
        while (at < len && isdigit((unsigned char)src[at]))
        {
            if (n + 1u < sizeof(buf))
                buf[n++] = src[at];
            ++at;
        }
    }

    buf[n] = '\0';
    *out = (gs_f32)atof(buf);
    *end_pos = at;
    return (n > 0u) ? 1 : 0;
}

static gs_u8 gs_keyword_kind(const char *s, gs_u16 len)
{
    gs_u16 i;
    for (i = 0; i < GS_COUNTOF(gs_keywords); ++i)
    {
        if (strlen(gs_keywords[i].name) == (size_t)len &&
            memcmp(gs_keywords[i].name, s, (size_t)len) == 0)
            return gs_keywords[i].kind;
    }
    return GS_TOK_ID;
}

void gs_lexer_init(GsLexer *lx, const char *src, gs_u32 len, GsSymtab *st)
{
    lx->src = src;
    lx->len = len;
    lx->pos = 0;
    lx->line = 1;
    lx->col = 1;
    lx->bol = GS_TRUE;
    lx->indent_top = 0;
    lx->indent[0] = 0;
    lx->symtab = st;
}

int gs_lex_all(GsLexer *lx, GsToken *out, gs_u16 cap, gs_u16 *count, GsDiag *diag)
{
    *count = 0;
    gs_diag_clear(diag);

    while (lx->pos < lx->len)
    {
        char ch;
        if (lx->bol)
        {
            if (!gs_emit_indent_tokens(lx, out, cap, count, diag))
                return 0;
            lx->bol = GS_FALSE;
            if (lx->pos >= lx->len)
                break;
        }

        ch = lx->src[lx->pos];

        if (ch == ' ' || ch == '\r')
        {
            ++lx->pos;
            ++lx->col;
            continue;
        }

        if (ch == '\n')
        {
            gs_push_token(out, count, cap, GS_TOK_NL, lx->line, lx->col);
            ++lx->pos;
            lx->line = (gs_u16)(lx->line + 1u);
            lx->col = 1;
            lx->bol = GS_TRUE;
            continue;
        }

        if (ch == ';')
        {
            while (lx->pos < lx->len && lx->src[lx->pos] != '\n')
            {
                ++lx->pos;
                ++lx->col;
            }
            continue;
        }

        if ((ch == '+' || ch == '-' || ch == '~' || ch == '/' ||
             (ch == 'x' && lx->pos + 1u < lx->len && (isdigit((unsigned char)lx->src[lx->pos + 1u]) || lx->src[lx->pos + 1u] == '.')))
            && lx->pos + 1u < lx->len && (isdigit((unsigned char)lx->src[lx->pos + 1u]) || lx->src[lx->pos + 1u] == '.'))
        {
            gs_u32 end_pos;
            gs_f32 v;
            gs_u8 kind;
            gs_u16 line;
            gs_u16 col;

            line = lx->line;
            col = lx->col;
            kind = GS_TOK_MOD_ADD;
            if (ch == '-') kind = GS_TOK_MOD_SUB;
            else if (ch == 'x') kind = GS_TOK_MOD_MUL;
            else if (ch == '/') kind = GS_TOK_MOD_DIV;
            else if (ch == '~') kind = GS_TOK_MOD_NOISE;

            ++lx->pos;
            ++lx->col;
            if (!gs_lex_number(lx->src, lx->len, lx->pos, &end_pos, &v))
            {
                gs_diag_set(diag, line, col, 104, "expected number after modifier");
                return 0;
            }

            gs_push_token(out, count, cap, kind, line, col);
            out[*count - 1u].f32 = v;

            lx->col = (gs_u16)(lx->col + (end_pos - lx->pos));
            lx->pos = end_pos;
            continue;
        }

        if (isdigit((unsigned char)ch))
        {
            gs_u32 end_pos;
            gs_f32 v;
            gs_u16 line;
            gs_u16 col;

            line = lx->line;
            col = lx->col;
            if (!gs_lex_number(lx->src, lx->len, lx->pos, &end_pos, &v))
            {
                gs_diag_set(diag, line, col, 105, "bad number");
                return 0;
            }

            gs_push_token(out, count, cap, GS_TOK_NUMBER, line, col);
            out[*count - 1u].f32 = v;
            out[*count - 1u].off = (gs_u16)lx->pos;
            out[*count - 1u].len = (gs_u16)(end_pos - lx->pos);

            lx->col = (gs_u16)(lx->col + (end_pos - lx->pos));
            lx->pos = end_pos;
            continue;
        }

        if (gs_is_ident_start((unsigned char)ch))
        {
            gs_u32 start;
            gs_u32 at;
            gs_u16 len;
            gs_u16 sym;
            gs_u8 kind;

            start = lx->pos;
            at = start + 1u;
            while (at < lx->len && gs_is_ident_char((unsigned char)lx->src[at]))
                ++at;

            if (at < lx->len && (lx->src[at] == '/' || lx->src[at] == '^'))
            {
                while (at < lx->len && gs_is_unit_char((unsigned char)lx->src[at]))
                    ++at;
                len = (gs_u16)(at - start);
                sym = gs_sym_intern(lx->symtab, lx->src + start, len, GS_SYM_UNIT);
                gs_push_token(out, count, cap, GS_TOK_UNIT, lx->line, lx->col);
                out[*count - 1u].sym = sym;
                out[*count - 1u].off = (gs_u16)start;
                out[*count - 1u].len = len;
                lx->col = (gs_u16)(lx->col + len);
                lx->pos = at;
                continue;
            }

            len = (gs_u16)(at - start);
            kind = gs_keyword_kind(lx->src + start, len);

            if (kind == GS_TOK_ID)
                sym = gs_sym_intern(lx->symtab, lx->src + start, len, GS_SYM_USER);
            else
                sym = gs_sym_intern(lx->symtab, lx->src + start, len, GS_SYM_KEYWORD);

            gs_push_token(out, count, cap, kind, lx->line, lx->col);
            out[*count - 1u].sym = sym;
            out[*count - 1u].off = (gs_u16)start;
            out[*count - 1u].len = len;

            lx->col = (gs_u16)(lx->col + len);
            lx->pos = at;
            continue;
        }

        switch (ch)
        {
        case ':':
            gs_push_token(out, count, cap, GS_TOK_COLON, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case ',':
            gs_push_token(out, count, cap, GS_TOK_COMMA, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case '.':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '.')
            {
                gs_push_token(out, count, cap, GS_TOK_DOTDOT, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_push_token(out, count, cap, GS_TOK_DOT, lx->line, lx->col);
                ++lx->pos;
                ++lx->col;
            }
            break;
        case '@':
            gs_push_token(out, count, cap, GS_TOK_AT, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case '#':
            gs_push_token(out, count, cap, GS_TOK_HASH, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case '(':
            gs_push_token(out, count, cap, GS_TOK_LPAREN, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case ')':
            gs_push_token(out, count, cap, GS_TOK_RPAREN, lx->line, lx->col);
            ++lx->pos;
            ++lx->col;
            break;
        case '-':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '>')
            {
                gs_push_token(out, count, cap, GS_TOK_ARROW, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_diag_set(diag, lx->line, lx->col, 106, "unexpected '-'");
                return 0;
            }
            break;
        case '=':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '=')
            {
                gs_push_token(out, count, cap, GS_TOK_EQEQ, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_push_token(out, count, cap, GS_TOK_EQ, lx->line, lx->col);
                ++lx->pos;
                ++lx->col;
            }
            break;
        case '!':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '=')
            {
                gs_push_token(out, count, cap, GS_TOK_NEQ, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_diag_set(diag, lx->line, lx->col, 107, "unexpected '!'");
                return 0;
            }
            break;
        case '<':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '=')
            {
                gs_push_token(out, count, cap, GS_TOK_LE, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_push_token(out, count, cap, GS_TOK_LT, lx->line, lx->col);
                ++lx->pos;
                ++lx->col;
            }
            break;
        case '>':
            if (lx->pos + 1u < lx->len && lx->src[lx->pos + 1u] == '=')
            {
                gs_push_token(out, count, cap, GS_TOK_GE, lx->line, lx->col);
                lx->pos += 2u;
                lx->col += 2u;
            }
            else
            {
                gs_push_token(out, count, cap, GS_TOK_GT, lx->line, lx->col);
                ++lx->pos;
                ++lx->col;
            }
            break;
        default:
            gs_diag_set(diag, lx->line, lx->col, 108, "unexpected character");
            return 0;
        }
    }

    while (lx->indent_top > 0u)
    {
        lx->indent_top = (gs_u8)(lx->indent_top - 1u);
        gs_push_token(out, count, cap, GS_TOK_DEDENT, lx->line, 1);
    }
    gs_push_token(out, count, cap, GS_TOK_EOF, lx->line, lx->col);

    return 1;
}
