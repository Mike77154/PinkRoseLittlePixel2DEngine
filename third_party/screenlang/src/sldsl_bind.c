#include "sldsl_internal.h"

void sldsl_bind_table_init(SlDslBindTable *table)
{
    if (table == 0) return;
    sldsl_zero(table, (int)sizeof(*table));
    sldsl_symtab_init(&table->symtab);
}

static int bind_add(SlDslBindTable *table, int node_index, int symbol_index, int kind)
{
    int idx;
    if (table == 0) return SLDSL_ERR;
    if (table->binding_count >= SLDSL_MAX_BINDINGS) return SLDSL_ERR_CAPACITY;
    idx = table->binding_count;
    ++table->binding_count;
    table->bindings[idx].node_index = node_index;
    table->bindings[idx].symbol_index = symbol_index;
    table->bindings[idx].kind = kind;
    return idx;
}

static int bind_symbol(SlDslBindTable *table, SlDslDiagList *diags, int node_index, int line, int column, const char *name, int kind)
{
    int sym;
    if (name == 0 || name[0] == '\0') return SLDSL_OK;
    sym = sldsl_symtab_add(&table->symtab, name, kind, node_index);
    if (sym < 0) {
        sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line, column, "symbol table capacity exceeded");
        return sym;
    }
    if (bind_add(table, node_index, sym, kind) < 0) {
        sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line, column, "binding table capacity exceeded");
        return SLDSL_ERR_CAPACITY;
    }
    return SLDSL_OK;
}

static void trim_param_name(char *dst, int dst_size, const char *src)
{
    int eq;
    int colon;
    int end;
    char tmp[SLDSL_TEXT_SIZE];
    if (dst == 0 || dst_size <= 0) return;
    dst[0] = '\0';
    if (src == 0) return;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, src, sldsl_len(src));
    eq = sldsl_find_char_top(tmp, '=');
    colon = sldsl_find_char_top(tmp, ':');
    end = sldsl_len(tmp);
    if (eq >= 0 && eq < end) end = eq;
    if (colon >= 0 && colon < end) end = colon;
    sldsl_trim_copy(dst, dst_size, tmp, end);
}

static int bind_screen_params(SlDslBindTable *table, SlDslDiagList *diags, const SlDslNode *n, int node_index)
{
    int i;
    int start;
    int depth;
    int quote;
    int esc;
    char c;
    char param[SLDSL_TEXT_SIZE];
    char name[SLDSL_NAME_SIZE];
    int rc;
    if (n->tail[0] == '\0') return SLDSL_OK;
    i = 0;
    start = 0;
    depth = 0;
    quote = 0;
    esc = 0;
    while (1) {
        c = n->tail[i];
        if (quote) {
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == quote) quote = 0;
        } else {
            if (c == '\'' || c == '"') quote = c;
            else if (c == '(' || c == '[' || c == '{') ++depth;
            else if (c == ')' || c == ']' || c == '}') { if (depth > 0) --depth; }
            else if ((c == ',' && depth == 0) || c == '\0') {
                sldsl_copy_len(param, SLDSL_TEXT_SIZE, n->tail + start, i - start);
                trim_param_name(name, SLDSL_NAME_SIZE, param);
                rc = bind_symbol(table, diags, node_index, n->line, n->column, name, SLDSL_SYMBOL_PARAM);
                if (rc != SLDSL_OK) return rc;
                start = i + 1;
            }
        }
        if (c == '\0') break;
        ++i;
    }
    return SLDSL_OK;
}

static void parse_default_name(const char *tail, char *name, int name_size)
{
    int eq;
    int fw;
    if (name == 0 || name_size <= 0) return;
    name[0] = '\0';
    if (tail == 0) return;
    eq = sldsl_find_char_top(tail, '=');
    if (eq >= 0) sldsl_trim_copy(name, name_size, tail, eq);
    else {
        fw = sldsl_first_word_len(tail);
        sldsl_copy_len(name, name_size, tail, fw);
    }
}

static void parse_for_name(const char *tail, char *name, int name_size)
{
    int fw;
    if (name == 0 || name_size <= 0) return;
    name[0] = '\0';
    if (tail == 0) return;
    fw = sldsl_first_word_len(tail);
    sldsl_copy_len(name, name_size, tail, fw);
}

int sldsl_bind_ast(const SlDslRegistry *registry, const SlDslAst *ast, SlDslBindTable *table, SlDslDiagList *diags)
{
    int i;
    int kind;
    int rc;
    int ci;
    const SlDslNode *n;
    const SlDslClause *cl;
    char name[SLDSL_NAME_SIZE];
    (void)registry;
    if (ast == 0 || table == 0) return SLDSL_ERR;
    sldsl_bind_table_init(table);
    for (i = 1; i < ast->node_count; ++i) {
        n = &ast->nodes[i];
        kind = SLDSL_SYMBOL_NONE;
        if (n->kind == SLDSL_NODE_SCREEN) kind = SLDSL_SYMBOL_SCREEN;
        else if (n->kind == SLDSL_NODE_STYLE) kind = SLDSL_SYMBOL_STYLE;
        else if (n->kind == SLDSL_NODE_STMT) kind = SLDSL_SYMBOL_STMT;
        else if (n->kind == SLDSL_NODE_PROP) kind = SLDSL_SYMBOL_PROP;
        if (kind != SLDSL_SYMBOL_NONE) {
            rc = bind_symbol(table, diags, i, n->line, n->column, n->head, kind);
            if (rc != SLDSL_OK) return rc;
        }
        if (n->kind == SLDSL_NODE_SCREEN) {
            rc = bind_screen_params(table, diags, n, i);
            if (rc != SLDSL_OK) return rc;
        }
        if (n->kind == SLDSL_NODE_DEFAULT) {
            parse_default_name(n->tail, name, SLDSL_NAME_SIZE);
            rc = bind_symbol(table, diags, i, n->line, n->column, name, SLDSL_SYMBOL_VARIABLE);
            if (rc != SLDSL_OK) return rc;
        }
        if (n->kind == SLDSL_NODE_FOR) {
            parse_for_name(n->tail, name, SLDSL_NAME_SIZE);
            rc = bind_symbol(table, diags, i, n->line, n->column, name, SLDSL_SYMBOL_VARIABLE);
            if (rc != SLDSL_OK) return rc;
        }
        ci = n->first_clause;
        while (ci >= 0) {
            cl = &ast->clauses[ci];
            if (sldsl_is_action_property(cl->key)) {
                rc = bind_symbol(table, diags, i, cl->line, cl->column, cl->value, SLDSL_SYMBOL_ACTION);
                if (rc != SLDSL_OK) return rc;
            }
            ci = cl->next_clause;
        }
    }
    return SLDSL_OK;
}
