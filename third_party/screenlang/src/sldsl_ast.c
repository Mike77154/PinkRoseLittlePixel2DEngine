#include "sldsl_internal.h"

static unsigned int sldsl_hash_mix(unsigned int h, const char *s)
{
    int i;
    if (s == 0) return h;
    for (i = 0; s[i] != '\0'; ++i) {
        h ^= (unsigned int)(unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

static int sldsl_make_stable_node_id(const SlDslAst *ast, int idx)
{
    unsigned int h;
    int parent;
    h = 2166136261u;
    h ^= (unsigned int)ast->nodes[idx].kind;
    h *= 16777619u;
    parent = ast->nodes[idx].parent;
    if (parent >= 0 && parent < idx) {
        h ^= (unsigned int)ast->nodes[parent].stable_id;
        h *= 16777619u;
    }
    h = sldsl_hash_mix(h, ast->nodes[idx].head);
    h = sldsl_hash_mix(h, ast->nodes[idx].tail);
    if ((int)(h & 0x7fffffffu) == 0) return 1;
    return (int)(h & 0x7fffffffu);
}

void sldsl_ast_init(SlDslAst *ast)
{
    if (ast == 0) return;
    sldsl_zero(ast, (int)sizeof(*ast));
    sldsl_ast_add_node(ast, SLDSL_NODE_ROOT, -1, "root", "", 0, 0, 1);
}

int sldsl_ast_add_node(SlDslAst *ast, int kind, int parent, const char *head, const char *tail, int line, int column, int has_block)
{
    int idx;
    if (ast == 0) return SLDSL_ERR;
    if (ast->node_count >= SLDSL_MAX_NODES) return SLDSL_ERR_CAPACITY;
    idx = ast->node_count;
    ++ast->node_count;
    sldsl_zero(&ast->nodes[idx], (int)sizeof(ast->nodes[idx]));
    ast->nodes[idx].kind = kind;
    ast->nodes[idx].parent = parent;
    ast->nodes[idx].first_child = -1;
    ast->nodes[idx].last_child = -1;
    ast->nodes[idx].next_sibling = -1;
    ast->nodes[idx].line = line;
    ast->nodes[idx].column = column;
    ast->nodes[idx].has_block = has_block;
    ast->nodes[idx].spec_index = -1;
    ast->nodes[idx].first_clause = -1;
    ast->nodes[idx].last_clause = -1;
    sldsl_copy(ast->nodes[idx].head, SLDSL_TEXT_SIZE, head != 0 ? head : "");
    sldsl_copy(ast->nodes[idx].tail, SLDSL_TEXT_SIZE, tail != 0 ? tail : "");
    ast->nodes[idx].stable_id = sldsl_make_stable_node_id(ast, idx);
    if (parent >= 0 && parent < idx) {
        ast->nodes[idx].depth = ast->nodes[parent].depth + 1;
        if (ast->nodes[parent].first_child < 0) ast->nodes[parent].first_child = idx;
        else ast->nodes[ast->nodes[parent].last_child].next_sibling = idx;
        ast->nodes[parent].last_child = idx;
    }
    return idx;
}

int sldsl_ast_add_clause(SlDslAst *ast, int node_index, const char *key, const char *value, int line, int column)
{
    int idx;
    if (ast == 0 || node_index < 0 || node_index >= ast->node_count || key == 0) return SLDSL_ERR;
    if (ast->clause_count >= SLDSL_MAX_CLAUSES) return SLDSL_ERR_CAPACITY;
    idx = ast->clause_count;
    ++ast->clause_count;
    sldsl_zero(&ast->clauses[idx], (int)sizeof(ast->clauses[idx]));
    ast->clauses[idx].node_index = node_index;
    ast->clauses[idx].next_clause = -1;
    sldsl_copy(ast->clauses[idx].key, SLDSL_NAME_SIZE, key);
    sldsl_copy(ast->clauses[idx].value, SLDSL_TEXT_SIZE, value != 0 ? value : "");
    ast->clauses[idx].line = line;
    ast->clauses[idx].column = column;
    if (ast->nodes[node_index].first_clause < 0) {
        ast->nodes[node_index].first_clause = idx;
        ast->nodes[node_index].last_clause = idx;
    } else {
        ast->clauses[ast->nodes[node_index].last_clause].next_clause = idx;
        ast->nodes[node_index].last_clause = idx;
    }
    ++ast->nodes[node_index].clause_count;
    return idx;
}
