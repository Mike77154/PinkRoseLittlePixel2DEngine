#include <stdio.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

static void nkd_transpile_array(const nkd_bc_inst *bc, int count, char *out_text, int out_cap, const char *name)
{
    int i;
    char line[260];
    sprintf(line, "static const nkd_bc_inst %s[] = {", name);
    nkd_text_append_line(out_text, out_cap, line);
    for (i = 0; i < count; ++i) {
        sprintf(line, "    { %d, %d, %d, %d, %d, %d, %d, %ldL, %ldL, %ldL, %ldL, %ldL, %ldL },",
            bc[i].op, bc[i].a, bc[i].b, bc[i].c, bc[i].d, bc[i].e, bc[i].f,
            (long) bc[i].x, (long) bc[i].y, (long) bc[i].z, (long) bc[i].w, (long) bc[i].p, (long) bc[i].q);
        nkd_text_append_line(out_text, out_cap, line);
    }
    nkd_text_append_line(out_text, out_cap, "};");
}

void nkd_transpile_bytecode_as_c(const nkd_program *p, char *out_text, int out_cap)
{
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    nkd_text_append_line(out_text, out_cap, "/* generated static bytecode: fixed-point integers */");
    nkd_transpile_array(p->bc_init, p->bc_init_count, out_text, out_cap, "nkd_script_init");
    nkd_transpile_array(p->bc_tick, p->bc_tick_count, out_text, out_cap, "nkd_script_tick");
}

void nkd_transpile_script_notes(const nkd_program *p, char *out_text, int out_cap)
{
    char line[160];
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    sprintf(line, "tokens=%d ast=%d init_ir=%d tick_ir=%d init_bc=%d tick_bc=%d",
        p->token_count, p->ast_count, p->ir_init_count, p->ir_tick_count, p->bc_init_count, p->bc_tick_count);
    nkd_text_append_line(out_text, out_cap, line);
}
