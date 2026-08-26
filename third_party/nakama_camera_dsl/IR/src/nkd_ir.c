#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_ir_append(nkd_ir_inst *dst, int *count, int cap, const nkd_ir_inst *inst)
{
    if (dst == 0 || count == 0 || inst == 0) {
        return 0;
    }
    if (*count >= cap) {
        return 0;
    }
    dst[*count] = *inst;
    *count += 1;
    return 1;
}

static int nkd_ir_emit_node(nkd_program *p, int node_index, nkd_ir_inst *dst, int *count, int cap)
{
    const nkd_ast_node *n;
    nkd_ir_inst ir;
    int child;
    int i;
    int rep;

    if (node_index < 0) {
        return 1;
    }
    n = &p->ast[node_index];

    if (n->type == NKD_AST_BLOCK) {
        child = n->first_child;
        while (child >= 0) {
            if (!nkd_ir_emit_node(p, child, dst, count, cap)) {
                return 0;
            }
            child = p->ast[child].next_sibling;
        }
        return 1;
    }

    if (n->type == NKD_AST_REPEAT) {
        for (rep = 0; rep < n->iv[0]; ++rep) {
            child = n->first_child;
            while (child >= 0) {
                if (!nkd_ir_emit_node(p, child, dst, count, cap)) {
                    return 0;
                }
                child = p->ast[child].next_sibling;
            }
        }
        return 1;
    }

    memset(&ir, 0, sizeof(ir));
    ir.op = n->type;
    for (i = 0; i < 8; ++i) {
        ir.iv[i] = n->iv[i];
        ir.fx[i] = n->fx[i];
    }
    nkd_text_copy(ir.name, NKD_MAX_IDENT + 1, n->name);
    nkd_text_copy(ir.text, NKD_MAX_IDENT + 1, n->text);

    if (!nkd_ir_append(dst, count, cap, &ir)) {
        nkd_set_error(p, "ir overflow near line %d", 0, n->line);
        return 0;
    }
    return 1;
}

int nkd_build_ir(nkd_program *p)
{
    if (p == 0) {
        return 0;
    }
    p->ir_init_count = 0;
    p->ir_tick_count = 0;
    p->error[0] = '\0';
    if (p->root_scene >= 0) {
        if (!nkd_ir_emit_node(p, p->root_scene, p->ir_init, &p->ir_init_count, NKD_MAX_IR)) {
            return 0;
        }
    }
    if (p->root_tick >= 0) {
        if (!nkd_ir_emit_node(p, p->root_tick, p->ir_tick, &p->ir_tick_count, NKD_MAX_IR)) {
            return 0;
        }
    }
    return 1;
}

static void nkd_dump_ir_array(const nkd_ir_inst *ir, int count, char *out_text, int out_cap, const char *title)
{
    int i;
    char line[220];
    char fx0[48];
    nkd_text_append_line(out_text, out_cap, title);
    for (i = 0; i < count; ++i) {
        nkd_fx_to_text(ir[i].fx[0], fx0, (int) sizeof(fx0));
        sprintf(line, "%04d op=%s name=%s text=%s iv0=%d fx0=%s", i, nkd_ast_name(ir[i].op), ir[i].name, ir[i].text, ir[i].iv[0], fx0);
        nkd_text_append_line(out_text, out_cap, line);
    }
}

void nkd_dump_ir(const nkd_program *p, char *out_text, int out_cap)
{
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    nkd_dump_ir_array(p->ir_init, p->ir_init_count, out_text, out_cap, "init ir:");
    nkd_dump_ir_array(p->ir_tick, p->ir_tick_count, out_text, out_cap, "tick ir:");
}
