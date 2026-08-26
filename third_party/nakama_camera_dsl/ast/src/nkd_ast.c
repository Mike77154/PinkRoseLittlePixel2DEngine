#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_ast_reset(nkd_program *p)
{
    if (p == 0) {
        return;
    }
    p->ast_count = 0;
    p->root_scene = -1;
    p->root_tick = -1;
}

int nkd_ast_new(nkd_program *p, int type, int line)
{
    nkd_ast_node *n;
    if (p == 0) {
        return -1;
    }
    if (p->ast_count >= NKD_MAX_AST_NODES) {
        nkd_set_error(p, "too many ast nodes near line %d", 0, line);
        return -1;
    }
    n = &p->ast[p->ast_count];
    memset(n, 0, sizeof(*n));
    n->type = type;
    n->line = line;
    n->first_child = -1;
    n->next_sibling = -1;
    p->ast_count += 1;
    return p->ast_count - 1;
}

void nkd_ast_add_child(nkd_program *p, int parent, int child)
{
    int cur;
    if (p == 0 || parent < 0 || child < 0) {
        return;
    }
    if (p->ast[parent].first_child < 0) {
        p->ast[parent].first_child = child;
        return;
    }
    cur = p->ast[parent].first_child;
    while (p->ast[cur].next_sibling >= 0) {
        cur = p->ast[cur].next_sibling;
    }
    p->ast[cur].next_sibling = child;
}

static void nkd_dump_ast_node(const nkd_program *p, int node_index, int depth, char *out_text, int out_cap)
{
    const nkd_ast_node *n;
    char line[240];
    char indent[64];
    char fx0[48];
    int i;
    int child;

    if (node_index < 0) {
        return;
    }
    n = &p->ast[node_index];
    indent[0] = '\0';
    for (i = 0; i < depth && i < 20; ++i) {
        nkd_text_append(indent, (int) sizeof(indent), "  ");
    }
    nkd_fx_to_text(n->fx[0], fx0, (int) sizeof(fx0));
    sprintf(line, "%s[%d] %s name=%s text=%s iv0=%d fx0=%s", indent, node_index, nkd_ast_name(n->type), n->name, n->text, n->iv[0], fx0);
    nkd_text_append_line(out_text, out_cap, line);
    child = n->first_child;
    while (child >= 0) {
        nkd_dump_ast_node(p, child, depth + 1, out_text, out_cap);
        child = p->ast[child].next_sibling;
    }
}

void nkd_dump_ast(const nkd_program *p, char *out_text, int out_cap)
{
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    if (p->root_scene >= 0) {
        nkd_text_append_line(out_text, out_cap, "scene:");
        nkd_dump_ast_node(p, p->root_scene, 1, out_text, out_cap);
    }
    if (p->root_tick >= 0) {
        nkd_text_append_line(out_text, out_cap, "tick:");
        nkd_dump_ast_node(p, p->root_tick, 1, out_text, out_cap);
    }
}
