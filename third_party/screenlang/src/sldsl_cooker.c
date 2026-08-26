#include "sldsl_internal.h"

static SlDslAst sldsl_cooker_ast;
static SlDslProgram sldsl_cooker_program;

static void cook_put_u32(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)(v & 255u);
    p[1] = (unsigned char)((v >> 8) & 255u);
    p[2] = (unsigned char)((v >> 16) & 255u);
    p[3] = (unsigned char)((v >> 24) & 255u);
}

static unsigned int cook_get_u32(const unsigned char *p)
{
    unsigned int v;
    v = (unsigned int)p[0];
    v |= ((unsigned int)p[1]) << 8;
    v |= ((unsigned int)p[2]) << 16;
    v |= ((unsigned int)p[3]) << 24;
    return v;
}

static int cook_write_u32(unsigned char *buffer, int capacity, int *pos, unsigned int v)
{
    if (pos == 0) return SLDSL_ERR;
    if (buffer != 0) {
        if (*pos < 0 || capacity < 0 || *pos > capacity - 4) return SLDSL_ERR_CAPACITY;
        cook_put_u32(buffer + *pos, v);
    }
    *pos += 4;
    return SLDSL_OK;
}

static int cook_write_i32(unsigned char *buffer, int capacity, int *pos, int v)
{
    return cook_write_u32(buffer, capacity, pos, (unsigned int)v);
}

static int cook_write_bytes(unsigned char *buffer, int capacity, int *pos, const char *text, int len)
{
    int i;
    if (pos == 0 || len < 0) return SLDSL_ERR;
    if (buffer != 0) {
        if (*pos < 0 || capacity < 0 || *pos > capacity - len) return SLDSL_ERR_CAPACITY;
        for (i = 0; i < len; ++i) buffer[*pos + i] = (unsigned char)text[i];
    }
    *pos += len;
    return SLDSL_OK;
}

static int cook_write_string(unsigned char *buffer, int capacity, int *pos, const char *text)
{
    int len;
    int rc;
    len = sldsl_len(text);
    rc = cook_write_u32(buffer, capacity, pos, (unsigned int)len);
    if (rc != SLDSL_OK) return rc;
    return cook_write_bytes(buffer, capacity, pos, text != 0 ? text : "", len);
}

static int cook_read_u32(const unsigned char *buffer, int size, int *pos, unsigned int *out)
{
    if (out != 0) *out = 0u;
    if (buffer == 0 || pos == 0 || *pos < 0 || size < 0 || *pos > size - 4) return SLDSL_ERR_PARSE;
    if (out != 0) *out = cook_get_u32(buffer + *pos);
    *pos += 4;
    return SLDSL_OK;
}

static int cook_read_i32(const unsigned char *buffer, int size, int *pos, int *out)
{
    unsigned int v;
    int rc;
    rc = cook_read_u32(buffer, size, pos, &v);
    if (out != 0) *out = (int)v;
    return rc;
}

static int cook_read_string(const unsigned char *buffer, int size, int *pos, char *dst, int dst_size)
{
    unsigned int len_u;
    int len;
    int i;
    int copy_len;
    if (dst != 0 && dst_size > 0) dst[0] = '\0';
    if (cook_read_u32(buffer, size, pos, &len_u) != SLDSL_OK) return SLDSL_ERR_PARSE;
    if (len_u > 2147483647u) return SLDSL_ERR_PARSE;
    len = (int)len_u;
    if (buffer == 0 || pos == 0 || *pos < 0 || size < 0 || *pos > size - len) return SLDSL_ERR_PARSE;
    copy_len = len;
    if (dst_size <= 0 || dst == 0) copy_len = 0;
    else if (copy_len > dst_size - 1) copy_len = dst_size - 1;
    for (i = 0; i < copy_len; ++i) dst[i] = (char)buffer[*pos + i];
    if (dst != 0 && dst_size > 0) dst[copy_len] = '\0';
    *pos += len;
    return SLDSL_OK;
}

static int cook_write_node(unsigned char *buffer, int capacity, int *pos, const SlDslNode *n)
{
    int rc;
    if (n == 0) return SLDSL_ERR;
    rc = cook_write_i32(buffer, capacity, pos, n->kind); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->parent); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->first_child); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->last_child); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->next_sibling); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->depth); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->line); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->column); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->has_block); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->stable_id); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->spec_index); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->first_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->last_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, n->clause_count); if (rc != SLDSL_OK) return rc;
    rc = cook_write_string(buffer, capacity, pos, n->head); if (rc != SLDSL_OK) return rc;
    return cook_write_string(buffer, capacity, pos, n->tail);
}

static int cook_read_node(const unsigned char *buffer, int size, int *pos, SlDslNode *n)
{
    int rc;
    if (n == 0) return SLDSL_ERR;
    sldsl_zero(n, (int)sizeof(*n));
    rc = cook_read_i32(buffer, size, pos, &n->kind); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->parent); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->first_child); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->last_child); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->next_sibling); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->depth); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->line); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->column); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->has_block); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->stable_id); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->spec_index); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->first_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->last_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &n->clause_count); if (rc != SLDSL_OK) return rc;
    rc = cook_read_string(buffer, size, pos, n->head, SLDSL_TEXT_SIZE); if (rc != SLDSL_OK) return rc;
    return cook_read_string(buffer, size, pos, n->tail, SLDSL_TEXT_SIZE);
}

static int cook_write_clause(unsigned char *buffer, int capacity, int *pos, const SlDslClause *cl)
{
    int rc;
    if (cl == 0) return SLDSL_ERR;
    rc = cook_write_i32(buffer, capacity, pos, cl->node_index); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, cl->next_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, cl->line); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, pos, cl->column); if (rc != SLDSL_OK) return rc;
    rc = cook_write_string(buffer, capacity, pos, cl->key); if (rc != SLDSL_OK) return rc;
    return cook_write_string(buffer, capacity, pos, cl->value);
}

static int cook_read_clause(const unsigned char *buffer, int size, int *pos, SlDslClause *cl)
{
    int rc;
    if (cl == 0) return SLDSL_ERR;
    sldsl_zero(cl, (int)sizeof(*cl));
    rc = cook_read_i32(buffer, size, pos, &cl->node_index); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &cl->next_clause); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &cl->line); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, pos, &cl->column); if (rc != SLDSL_OK) return rc;
    rc = cook_read_string(buffer, size, pos, cl->key, SLDSL_NAME_SIZE); if (rc != SLDSL_OK) return rc;
    return cook_read_string(buffer, size, pos, cl->value, SLDSL_TEXT_SIZE);
}

int sldsl_cooked_serialize_binary(const SlDslAst *ast, const SlDslProgram *program, unsigned char *buffer, int capacity, int *out_size)
{
    int pos;
    int i;
    int rc;
    if (out_size != 0) *out_size = 0;
    if (ast == 0 || program == 0) return SLDSL_ERR;
    pos = 0;
    if (buffer != 0 && capacity < 0) return SLDSL_ERR;
    rc = cook_write_bytes(buffer, capacity, &pos, "SLD5", 4); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, SLDSL_VERSION_MAJOR); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, SLDSL_VERSION_MINOR); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, SLDSL_VERSION_PATCH); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, ast->node_count); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, ast->clause_count); if (rc != SLDSL_OK) return rc;
    rc = cook_write_i32(buffer, capacity, &pos, program->code_count); if (rc != SLDSL_OK) return rc;
    for (i = 0; i < ast->node_count; ++i) {
        rc = cook_write_node(buffer, capacity, &pos, &ast->nodes[i]);
        if (rc != SLDSL_OK) return rc;
    }
    for (i = 0; i < ast->clause_count; ++i) {
        rc = cook_write_clause(buffer, capacity, &pos, &ast->clauses[i]);
        if (rc != SLDSL_OK) return rc;
    }
    for (i = 0; i < program->code_count; ++i) {
        rc = cook_write_i32(buffer, capacity, &pos, program->code[i].opcode); if (rc != SLDSL_OK) return rc;
        rc = cook_write_i32(buffer, capacity, &pos, program->code[i].a); if (rc != SLDSL_OK) return rc;
        rc = cook_write_i32(buffer, capacity, &pos, program->code[i].b); if (rc != SLDSL_OK) return rc;
        rc = cook_write_i32(buffer, capacity, &pos, program->code[i].c); if (rc != SLDSL_OK) return rc;
    }
    if (out_size != 0) *out_size = pos;
    return SLDSL_OK;
}

int sldsl_cooked_deserialize_binary(const unsigned char *buffer, int size, SlDslAst *ast, SlDslProgram *program)
{
    int pos;
    int i;
    int major;
    int minor;
    int patch;
    int node_count;
    int clause_count;
    int code_count;
    int rc;
    if (buffer == 0 || ast == 0 || program == 0 || size < 28) return SLDSL_ERR;
    if (!(buffer[0] == 'S' && buffer[1] == 'L' && buffer[2] == 'D' && buffer[3] == '5')) return SLDSL_ERR_PARSE;
    pos = 4;
    rc = cook_read_i32(buffer, size, &pos, &major); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, &pos, &minor); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, &pos, &patch); if (rc != SLDSL_OK) return rc;
    (void)major;
    (void)minor;
    (void)patch;
    rc = cook_read_i32(buffer, size, &pos, &node_count); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, &pos, &clause_count); if (rc != SLDSL_OK) return rc;
    rc = cook_read_i32(buffer, size, &pos, &code_count); if (rc != SLDSL_OK) return rc;
    if (node_count < 0 || node_count > SLDSL_MAX_NODES) return SLDSL_ERR_CAPACITY;
    if (clause_count < 0 || clause_count > SLDSL_MAX_CLAUSES) return SLDSL_ERR_CAPACITY;
    if (code_count < 0 || code_count > SLDSL_MAX_INSTRUCTIONS) return SLDSL_ERR_CAPACITY;
    sldsl_zero(ast, (int)sizeof(*ast));
    sldsl_program_init(program);
    ast->node_count = node_count;
    ast->clause_count = clause_count;
    for (i = 0; i < node_count; ++i) {
        rc = cook_read_node(buffer, size, &pos, &ast->nodes[i]);
        if (rc != SLDSL_OK) return rc;
    }
    for (i = 0; i < clause_count; ++i) {
        rc = cook_read_clause(buffer, size, &pos, &ast->clauses[i]);
        if (rc != SLDSL_OK) return rc;
    }
    program->code_count = code_count;
    for (i = 0; i < code_count; ++i) {
        rc = cook_read_i32(buffer, size, &pos, &program->code[i].opcode); if (rc != SLDSL_OK) return rc;
        rc = cook_read_i32(buffer, size, &pos, &program->code[i].a); if (rc != SLDSL_OK) return rc;
        rc = cook_read_i32(buffer, size, &pos, &program->code[i].b); if (rc != SLDSL_OK) return rc;
        rc = cook_read_i32(buffer, size, &pos, &program->code[i].c); if (rc != SLDSL_OK) return rc;
    }
    return SLDSL_OK;
}

int sldsl_cook_source_binary(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, unsigned char *buffer, int capacity, int *out_size, SlDslDiagList *diags)
{
    int rc;
    if (registry == 0 || source == 0) return SLDSL_ERR;
    rc = sldsl_build_program(registry, source, options, &sldsl_cooker_ast, &sldsl_cooker_program, diags);
    if (rc != SLDSL_OK) return rc;
    return sldsl_cooked_serialize_binary(&sldsl_cooker_ast, &sldsl_cooker_program, buffer, capacity, out_size);
}
