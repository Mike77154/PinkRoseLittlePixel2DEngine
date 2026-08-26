#include "vngn_parser.h"

static int vngn_intern_lower_n(VngnSymtab *symtab, VngnArena *arena, const char *text, int len)
{
    char *buf;
    int i;

    buf = (char *)vngn_arena_alloc(arena, (long)len + 1L);
    if (buf == NULL) {
        return VNGN_ERR;
    }

    for (i = 0; i < len; ++i) {
        buf[i] = (char)tolower((unsigned char)text[i]);
    }
    buf[len] = '\0';
    return vngn_symtab_intern_n(symtab, buf, len);
}

static int vngn_intern_trimmed(VngnSymtab *symtab, const char *begin, const char *end)
{
    while (begin < end && (*begin == ' ' || *begin == '\t' || *begin == '\r')) {
        ++begin;
    }
    while (end > begin && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) {
        --end;
    }
    while (end > begin && end[-1] == ':') {
        --end;
        while (end > begin && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) {
            --end;
        }
    }
    return vngn_symtab_intern_n(symtab, begin, (int)(end - begin));
}

static int vngn_eq_ci_n(const char *a, int len, const char *b)
{
    int i;
    if ((int)strlen(b) != len) {
        return 0;
    }
    for (i = 0; i < len; ++i) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
    }
    return 1;
}

static int vngn_is_reserved_block_name(const char *text, int len)
{
    static const char *reserved[] = {
        "menu", "select", "choice",
        "if", "elif", "else",
        "switch", "case",
        "while", "loop",
        "macro"
    };
    int i;

    for (i = 0; i < (int)(sizeof(reserved) / sizeof(reserved[0])); ++i) {
        if (vngn_eq_ci_n(text, len, reserved[i])) {
            return 1;
        }
    }
    return 0;
}

int vngn_parse(const char *source,
               const VngnToken *tokens,
               int token_count,
               VngnSymtab *symtab,
               VngnArena *arena,
               VngnAst *ast)
{
    int i;
    int line_start;
    int line_end;
    int first;
    int name_sym;
    int raw_sym;
    int empty_sym;
    int closing;
    int line_token_count;
    VngnAstKind kind;
    const char *raw_begin;
    const char *raw_end;

    VNGN_UNUSED(source);

    vngn_ast_init(ast);
    empty_sym = vngn_symtab_intern(symtab, "");
    if (empty_sym < 0) {
        return VNGN_ERR;
    }

    i = 0;
    while (i < token_count) {
        while (i < token_count && tokens[i].type == VNGN_TOK_NEWLINE) {
            ++i;
        }
        if (i >= token_count || tokens[i].type == VNGN_TOK_EOF) {
            break;
        }

        line_start = i;
        while (i < token_count &&
               tokens[i].type != VNGN_TOK_NEWLINE &&
               tokens[i].type != VNGN_TOK_EOF) {
            ++i;
        }
        line_end = i;
        if (line_end <= line_start) {
            continue;
        }

        first = line_start;
        line_token_count = line_end - line_start;
        name_sym = VNGN_ERR;
        raw_sym = empty_sym;
        kind = VNGN_AST_STMT;

        if (tokens[first].type == VNGN_TOK_LBRACK) {
            closing = line_end - 1;
            while (closing > first && tokens[closing].type != VNGN_TOK_RBRACK) {
                --closing;
            }
            if (first + 1 < line_end &&
                (tokens[first + 1].type == VNGN_TOK_IDENT || tokens[first + 1].type == VNGN_TOK_STRING)) {
                name_sym = vngn_intern_lower_n(symtab, arena,
                                               tokens[first + 1].begin,
                                               tokens[first + 1].length);
                if (name_sym < 0) {
                    return VNGN_ERR;
                }
                if (first + 2 < closing) {
                    raw_begin = tokens[first + 2].begin;
                    raw_end = tokens[closing].begin;
                    raw_sym = vngn_intern_trimmed(symtab, raw_begin, raw_end);
                    if (raw_sym < 0) {
                        return VNGN_ERR;
                    }
                }
            }
        } else if (line_token_count == 2 &&
                   tokens[first].type == VNGN_TOK_IDENT &&
                   tokens[first + 1].type == VNGN_TOK_COLON &&
                   !vngn_is_reserved_block_name(tokens[first].begin, tokens[first].length)) {
            name_sym = vngn_symtab_intern(symtab, "label");
            if (name_sym < 0) {
                return VNGN_ERR;
            }
            raw_sym = vngn_symtab_intern_n(symtab, tokens[first].begin, tokens[first].length);
            if (raw_sym < 0) {
                return VNGN_ERR;
            }
        } else if (tokens[first].type == VNGN_TOK_IDENT) {
            name_sym = vngn_intern_lower_n(symtab, arena, tokens[first].begin, tokens[first].length);
            if (name_sym < 0) {
                return VNGN_ERR;
            }
            if (first + 1 < line_end) {
                raw_begin = tokens[first + 1].begin;
                raw_end = tokens[line_end - 1].begin + tokens[line_end - 1].length;
                raw_sym = vngn_intern_trimmed(symtab, raw_begin, raw_end);
                if (raw_sym < 0) {
                    return VNGN_ERR;
                }
            }
        }

        if (name_sym < 0) {
            continue;
        }

        if (vngn_stricmp(vngn_symtab_text(symtab, name_sym), "bind") == 0) {
            kind = VNGN_AST_BIND_STMT;
        }

        if (vngn_ast_push(ast, kind, name_sym, raw_sym, tokens[first].line) < 0) {
            return VNGN_ERR;
        }
    }

    return VNGN_OK;
}
