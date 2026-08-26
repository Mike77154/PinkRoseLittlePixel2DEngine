#include "vngn_lexer.h"

static int vngn_push_token(VngnToken *tokens, int max_tokens, int *count,
                           VngnTokenType type, const char *begin, int length,
                           int line, int column)
{
    VngnToken *tok;

    if (*count >= max_tokens) {
        return VNGN_ERR;
    }

    tok = &tokens[*count];
    tok->type = type;
    tok->begin = begin;
    tok->length = length;
    tok->line = line;
    tok->column = column;
    *count += 1;
    return VNGN_OK;
}

static int vngn_is_ident_start(int c)
{
    return isalpha(c) || c == '_' || c == '$' || c == '@';
}

static int vngn_is_ident_part(int c)
{
    return isalnum(c) || c == '_' || c == '$' || c == '@' || c == '.';
}

int vngn_lex(const char *source, VngnToken *tokens, int max_tokens, int *out_count)
{
    const char *p;
    const char *start;
    int line;
    int col;
    int count;
    int ok;

    p = source;
    line = 1;
    col = 1;
    count = 0;

    while (*p) {
        if (*p == ' ' || *p == '\t' || *p == '\r') {
            ++p;
            ++col;
            continue;
        }

        if (*p == '\n') {
            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_NEWLINE, p, 1, line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            ++p;
            ++line;
            col = 1;
            continue;
        }

        if (*p == '#' || *p == ';') {
            while (*p && *p != '\n') {
                ++p;
                ++col;
            }
            continue;
        }

        if (*p == '"' || *p == '\'') {
            int quote;
            start = p;
            quote = (int)(unsigned char)*p;
            ++p;
            ++col;

            while (*p && *p != (char)quote) {
                if (*p == '\\' && p[1] != '\0') {
                    p += 2;
                    col += 2;
                } else {
                    ++p;
                    ++col;
                }
            }

            if (*p == (char)quote) {
                ++p;
                ++col;
            }

            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_STRING,
                                 start, (int)(p - start), line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            continue;
        }

        if (isdigit((unsigned char)*p)) {
            start = p;
            while (isdigit((unsigned char)*p) || *p == '.') {
                ++p;
                ++col;
            }
            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_NUMBER,
                                 start, (int)(p - start), line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            continue;
        }

        if (vngn_is_ident_start((unsigned char)*p)) {
            start = p;
            while (vngn_is_ident_part((unsigned char)*p)) {
                ++p;
                ++col;
            }
            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_IDENT,
                                 start, (int)(p - start), line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            continue;
        }

        if (*p == '-' && p[1] == '>') {
            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_ARROW, p, 2, line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            p += 2;
            col += 2;
            continue;
        }

        if (*p == '=' && p[1] == '>') {
            ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_FATARROW, p, 2, line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            p += 2;
            col += 2;
            continue;
        }

        {
            VngnTokenType type;
            type = VNGN_TOK_OTHER;
            switch (*p) {
                case ':': type = VNGN_TOK_COLON; break;
                case '=': type = VNGN_TOK_EQUALS; break;
                case '(': type = VNGN_TOK_LPAREN; break;
                case ')': type = VNGN_TOK_RPAREN; break;
                case '[': type = VNGN_TOK_LBRACK; break;
                case ']': type = VNGN_TOK_RBRACK; break;
                case ',': type = VNGN_TOK_COMMA; break;
                case '.': type = VNGN_TOK_DOT; break;
                default: type = VNGN_TOK_OTHER; break;
            }
            ok = vngn_push_token(tokens, max_tokens, &count, type, p, 1, line, col);
            if (ok != VNGN_OK) {
                return ok;
            }
            ++p;
            ++col;
        }
    }

    ok = vngn_push_token(tokens, max_tokens, &count, VNGN_TOK_EOF, p, 0, line, col);
    if (ok != VNGN_OK) {
        return ok;
    }

    *out_count = count;
    return VNGN_OK;
}

void vngn_dump_tokens(FILE *out, const VngnToken *tokens, int count)
{
    int i;
    int j;

    for (i = 0; i < count; ++i) {
        fprintf(out, "%4d  %-10s  line=%d col=%d  ", i,
                vngn_token_type_name(tokens[i].type),
                tokens[i].line, tokens[i].column);
        for (j = 0; j < tokens[i].length; ++j) {
            fputc(tokens[i].begin[j], out);
        }
        fputc('\n', out);
    }
}
