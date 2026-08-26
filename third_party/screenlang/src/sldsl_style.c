#include "sldsl_internal.h"

void sldsl_style_table_init(SlDslStyleTable *table)
{
    if (table == 0) return;
    sldsl_zero(table, (int)sizeof(*table));
}

int sldsl_style_table_find(const SlDslStyleTable *table, const char *name)
{
    int i;
    if (table == 0 || name == 0) return -1;
    for (i = 0; i < table->style_count; ++i) {
        if (sldsl_eq(table->styles[i].name, name)) return i;
    }
    return -1;
}

static void style_diag_capacity(SlDslDiagList *diags, int line, int col, const char *what)
{
    char msg[SLDSL_TEXT_SIZE];
    sldsl_msg2(msg, SLDSL_TEXT_SIZE, "style table capacity exceeded for ", what);
    sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line, col, msg);
}

static int style_add_entry(SlDslStyleTable *table, const SlDslAst *ast, int node_index, SlDslDiagList *diags)
{
    int idx;
    int ci;
    const SlDslNode *n;
    const SlDslClause *cl;
    if (table == 0 || ast == 0 || node_index < 0 || node_index >= ast->node_count) return SLDSL_ERR;
    n = &ast->nodes[node_index];
    idx = sldsl_style_table_find(table, n->head);
    if (idx >= 0) return idx;
    if (table->style_count >= SLDSL_MAX_STYLES) {
        style_diag_capacity(diags, n->line, n->column, "styles");
        return SLDSL_ERR_CAPACITY;
    }
    idx = table->style_count;
    ++table->style_count;
    sldsl_zero(&table->styles[idx], (int)sizeof(table->styles[idx]));
    table->styles[idx].node_index = node_index;
    table->styles[idx].first_property = -1;
    sldsl_copy(table->styles[idx].name, SLDSL_NAME_SIZE, n->head);
    ci = n->first_clause;
    while (ci >= 0) {
        cl = &ast->clauses[ci];
        if (sldsl_eq(cl->key, "is") || sldsl_eq(cl->key, "take")) {
            sldsl_copy(table->styles[idx].parent, SLDSL_NAME_SIZE, cl->value);
            break;
        }
        ci = cl->next_clause;
    }
    return idx;
}

static int style_prop_skip(const char *key)
{
    if (key == 0) return 1;
    if (sldsl_eq(key, "tail")) return 1;
    if (sldsl_eq(key, "is")) return 1;
    if (sldsl_eq(key, "take")) return 1;
    if (sldsl_eq(key, "clear")) return 1;
    if (sldsl_eq(key, "del")) return 1;
    return 0;
}

static int style_add_property(SlDslStyleTable *table, const SlDslAst *ast, int style_index, int node_index, const char *key, const char *value, SlDslDiagList *diags)
{
    int idx;
    const SlDslNode *n;
    if (table == 0 || ast == 0 || style_index < 0 || style_index >= table->style_count) return SLDSL_ERR;
    if (style_prop_skip(key)) return SLDSL_OK;
    if (table->property_count >= SLDSL_MAX_STYLE_PROPERTIES) {
        n = &ast->nodes[node_index];
        style_diag_capacity(diags, n->line, n->column, "style properties");
        return SLDSL_ERR_CAPACITY;
    }
    idx = table->property_count;
    ++table->property_count;
    sldsl_zero(&table->properties[idx], (int)sizeof(table->properties[idx]));
    table->properties[idx].style_index = style_index;
    sldsl_copy(table->properties[idx].key, SLDSL_NAME_SIZE, key);
    sldsl_copy(table->properties[idx].value, SLDSL_TEXT_SIZE, value != 0 ? value : "");
    if (table->styles[style_index].first_property < 0) table->styles[style_index].first_property = idx;
    ++table->styles[style_index].property_count;
    return SLDSL_OK;
}

static int style_add_node_clauses(const SlDslAst *ast, SlDslStyleTable *table, int style_index, int node_index, SlDslDiagList *diags)
{
    int ci;
    int rc;
    const SlDslClause *cl;
    if (ast == 0 || table == 0 || node_index < 0 || node_index >= ast->node_count) return SLDSL_ERR;
    ci = ast->nodes[node_index].first_clause;
    while (ci >= 0) {
        cl = &ast->clauses[ci];
        rc = style_add_property(table, ast, style_index, node_index, cl->key, cl->value, diags);
        if (rc < 0) return rc;
        ci = cl->next_clause;
    }
    return SLDSL_OK;
}

int sldsl_style_table_build(const SlDslAst *ast, SlDslStyleTable *table, SlDslDiagList *diags)
{
    int i;
    int ch;
    int idx;
    int rc;
    if (ast == 0 || table == 0) return SLDSL_ERR;
    sldsl_style_table_init(table);
    for (i = 0; i < ast->node_count; ++i) {
        if (ast->nodes[i].kind == SLDSL_NODE_STYLE) {
            idx = style_add_entry(table, ast, i, diags);
            if (idx < 0) return idx;
            rc = style_add_node_clauses(ast, table, idx, i, diags);
            if (rc < 0) return rc;
            ch = ast->nodes[i].first_child;
            while (ch >= 0) {
                if (ast->nodes[ch].kind == SLDSL_NODE_PROP || ast->nodes[ch].kind == SLDSL_NODE_RAW) {
                    rc = style_add_node_clauses(ast, table, idx, ch, diags);
                    if (rc < 0) return rc;
                }
                ch = ast->nodes[ch].next_sibling;
            }
        }
    }
    return diags != 0 && diags->error_count ? SLDSL_ERR_PARSE : SLDSL_OK;
}

static const char *style_table_get_depth(const SlDslStyleTable *table, int style_index, const char *key, const char *fallback, int depth)
{
    const SlDslStyleEntry *entry;
    int i;
    int start;
    int end;
    int parent;
    if (table == 0 || key == 0 || style_index < 0 || style_index >= table->style_count) return fallback;
    if (depth > SLDSL_MAX_STYLES) return fallback;
    entry = &table->styles[style_index];
    start = entry->first_property;
    if (start >= 0) {
        end = start + entry->property_count;
        if (end > table->property_count) end = table->property_count;
        for (i = end - 1; i >= start; --i) {
            if (table->properties[i].style_index == style_index && sldsl_eq(table->properties[i].key, key)) return table->properties[i].value;
        }
    }
    if (entry->parent[0] == '\0') return fallback;
    parent = sldsl_style_table_find(table, entry->parent);
    if (parent < 0) return fallback;
    return style_table_get_depth(table, parent, key, fallback, depth + 1);
}

const char *sldsl_style_table_get(const SlDslStyleTable *table, const char *style_name, const char *key, const char *fallback)
{
    int idx;
    if (table == 0 || style_name == 0 || key == 0) return fallback;
    idx = sldsl_style_table_find(table, style_name);
    if (idx < 0) return fallback;
    return style_table_get_depth(table, idx, key, fallback, 0);
}

void sldsl_dump_style_table(const SlDslStyleTable *table, SlDslEmitFn emit, void *user)
{
    int i;
    int p;
    int end;
    const SlDslStyleEntry *entry;
    const SlDslStyleProperty *prop;
    if (table == 0) return;
    for (i = 0; i < table->style_count; ++i) {
        entry = &table->styles[i];
        sldsl_emit(emit, user, "style ");
        sldsl_emit(emit, user, entry->name);
        if (entry->parent[0] != '\0') {
            sldsl_emit(emit, user, " parent=");
            sldsl_emit(emit, user, entry->parent);
        }
        sldsl_emit(emit, user, " props=");
        sldsl_emit_int(emit, user, entry->property_count);
        sldsl_emit(emit, user, "\n");
        if (entry->first_property >= 0) {
            end = entry->first_property + entry->property_count;
            if (end > table->property_count) end = table->property_count;
            for (p = entry->first_property; p < end; ++p) {
                prop = &table->properties[p];
                if (prop->style_index != i) continue;
                sldsl_emit(emit, user, "  style.prop ");
                sldsl_emit(emit, user, prop->key);
                sldsl_emit(emit, user, "=");
                sldsl_emit(emit, user, prop->value);
                sldsl_emit(emit, user, "\n");
            }
        }
    }
}
