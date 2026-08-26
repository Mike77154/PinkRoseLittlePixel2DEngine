#include "vngn_transpiler.h"

static int vngn_intern_lower_text(VngnSymtab *symtab, VngnArena *arena, const char *text)
{
    int len;
    char *buf;
    int i;

    if (text == NULL) {
        return VNGN_ERR;
    }

    len = (int)strlen(text);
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

static int vngn_intern_first_atom(VngnSymtab *symtab, VngnArena *arena, const char *raw, int lower)
{
    const char *p;
    const char *start;
    int len;
    char *buf;
    int i;

    if (raw == NULL) {
        return VNGN_ERR;
    }

    p = raw;
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }

    if (*p == '\0') {
        return vngn_symtab_intern(symtab, "");
    }

    if (*p == '"' || *p == '\'') {
        int quote;
        quote = (int)(unsigned char)*p;
        ++p;
        start = p;
        while (*p && *p != (char)quote) {
            if (*p == '\\' && p[1] != '\0') {
                p += 2;
            } else {
                ++p;
            }
        }
        len = (int)(p - start);
    } else {
        start = p;
        while (*p &&
               *p != ' ' &&
               *p != '\t' &&
               *p != '\r' &&
               *p != ':' &&
               *p != '=' &&
               *p != '-' &&
               *p != ',') {
            ++p;
        }
        len = (int)(p - start);
    }

    if (!lower) {
        return vngn_symtab_intern_n(symtab, start, len);
    }

    buf = (char *)vngn_arena_alloc(arena, (long)len + 1L);
    if (buf == NULL) {
        return VNGN_ERR;
    }
    for (i = 0; i < len; ++i) {
        buf[i] = (char)tolower((unsigned char)start[i]);
    }
    buf[len] = '\0';
    return vngn_symtab_intern_n(symtab, buf, len);
}

static const char *vngn_skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r') {
        ++p;
    }
    return p;
}

static const char *vngn_read_word(const char *p, char *buf, int cap)
{
    int i;
    int quote;

    i = 0;
    p = vngn_skip_ws(p);

    if (*p == '"' || *p == '\'') {
        quote = (int)(unsigned char)*p;
        ++p;
        while (*p && *p != (char)quote && i + 1 < cap) {
            if (*p == '\\' && p[1] != '\0') {
                ++p;
            }
            buf[i++] = *p++;
        }
        if (*p == (char)quote) {
            ++p;
        }
    } else {
        while (*p &&
               *p != ' ' &&
               *p != '\t' &&
               *p != '\r' &&
               !(p[0] == '=' && p[1] == '>') &&
               i + 1 < cap) {
            buf[i++] = *p++;
        }
    }

    buf[i] = '\0';
    return p;
}

static int vngn_apply_bind(const VngnAstNode *node,
                           VngnSymtab *symtab,
                           VngnArena *arena,
                           VngnBindings *bindings)
{
    const char *raw;
    char first[128];
    char second[128];
    char third[128];
    const char *p;
    int alias_sym;
    VngnOpcode op;

    raw = vngn_symtab_text(symtab, node->raw_args_sym);
    if (raw == NULL) {
        return VNGN_ERR;
    }

    first[0] = '\0';
    second[0] = '\0';
    third[0] = '\0';

    p = raw;
    p = vngn_read_word(p, first, (int)sizeof(first));
    p = vngn_skip_ws(p);

    if (vngn_stricmp(first, "statement") == 0 ||
        vngn_stricmp(first, "stmt") == 0 ||
        vngn_stricmp(first, "opcode") == 0) {
        p = vngn_read_word(p, second, (int)sizeof(second));
        p = vngn_skip_ws(p);
        if (!(p[0] == '=' && p[1] == '>')) {
            return VNGN_ERR;
        }
        p += 2;
        p = vngn_read_word(p, third, (int)sizeof(third));
        alias_sym = vngn_intern_lower_text(symtab, arena, second);
        if (alias_sym < 0) {
            return VNGN_ERR;
        }
        op = vngn_opcode_from_canonical(third);
        if (op == VNGN_OP_INVALID) {
            return VNGN_ERR;
        }
        return vngn_bind_statement(bindings, alias_sym, op);
    }

    if (vngn_stricmp(first, "native") == 0) {
        p = vngn_read_word(p, second, (int)sizeof(second));
        alias_sym = vngn_intern_lower_text(symtab, arena, second);
        if (alias_sym < 0) {
            return VNGN_ERR;
        }
        return vngn_bind_statement(bindings, alias_sym, VNGN_OP_NATIVE);
    }

    p = vngn_skip_ws(p);
    if (!(p[0] == '=' && p[1] == '>')) {
        return VNGN_ERR;
    }
    p += 2;
    p = vngn_read_word(p, second, (int)sizeof(second));
    alias_sym = vngn_intern_lower_text(symtab, arena, first);
    if (alias_sym < 0) {
        return VNGN_ERR;
    }
    op = vngn_opcode_from_canonical(second);
    if (op == VNGN_OP_INVALID) {
        return VNGN_ERR;
    }
    return vngn_bind_statement(bindings, alias_sym, op);
}

int vngn_transpile(const VngnAst *ast,
                   VngnSymtab *symtab,
                   VngnArena *arena,
                   VngnBindings *bindings,
                   VngnProgram *program)
{
    int i;
    int empty_sym;
    VngnOpcode op;
    const char *name_text;
    const char *raw_text;
    int arg0;
    int arg1;
    int ip;

    vngn_program_init(program);

    empty_sym = vngn_symtab_intern(symtab, "");
    if (empty_sym < 0) {
        return VNGN_ERR;
    }

    for (i = 0; i < ast->count; ++i) {
        name_text = vngn_symtab_text(symtab, ast->nodes[i].name_sym);
        raw_text = vngn_symtab_text(symtab, ast->nodes[i].raw_args_sym);
        arg0 = ast->nodes[i].raw_args_sym;
        arg1 = empty_sym;

        if (ast->nodes[i].kind == VNGN_AST_BIND_STMT ||
            vngn_stricmp(name_text, "alias") == 0) {
            if (vngn_apply_bind(&ast->nodes[i], symtab, arena, bindings) != VNGN_OK) {
                return VNGN_ERR;
            }
            continue;
        }

        op = vngn_resolve_statement(bindings, ast->nodes[i].name_sym);
        if (op == VNGN_OP_INVALID) {
            op = vngn_opcode_from_canonical(name_text);
        }
        if (op == VNGN_OP_INVALID) {
            op = VNGN_OP_NATIVE;
            arg1 = ast->nodes[i].name_sym;
        }

        if (op == VNGN_OP_LABEL || op == VNGN_OP_ENTRY) {
            arg0 = vngn_intern_first_atom(symtab, arena, raw_text, 1);
            if (arg0 < 0) {
                return VNGN_ERR;
            }
        } else if (op == VNGN_OP_JUMP || op == VNGN_OP_CALL) {
            arg0 = vngn_intern_first_atom(symtab, arena, raw_text, 1);
            if (arg0 < 0) {
                return VNGN_ERR;
            }
        } else if (op == VNGN_OP_NATIVE || op == VNGN_OP_HOSTCALL) {
            arg1 = vngn_intern_first_atom(symtab, arena, raw_text, 1);
            if (arg1 < 0) {
                return VNGN_ERR;
            }
        }

        ip = vngn_program_emit(program, op, arg0, arg1, 0L, ast->nodes[i].line);
        if (ip < 0) {
            return VNGN_ERR;
        }

        if ((op == VNGN_OP_LABEL || op == VNGN_OP_ENTRY) &&
            vngn_program_add_label(program, arg0, ip) < 0) {
            return VNGN_ERR;
        }
    }

    return VNGN_OK;
}
