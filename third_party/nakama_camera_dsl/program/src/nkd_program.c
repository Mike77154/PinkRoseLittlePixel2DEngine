#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_program_init(nkd_program *p)
{
    if (p == 0) {
        return;
    }
    memset(p, 0, sizeof(*p));
    p->root_scene = -1;
    p->root_tick = -1;
    nkd_arena_init(&p->arena);
}

const char *nkd_program_error(const nkd_program *p)
{
    if (p == 0 || p->error[0] == '\0') {
        return "";
    }
    return p->error;
}

void nkd_dump_tokens(const nkd_program *p, char *out_text, int out_cap)
{
    int i;
    char line[160];
    char value[48];
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    for (i = 0; i < p->token_count; ++i) {
        nkd_fx_to_text(p->tokens[i].value, value, (int) sizeof(value));
        sprintf(line, "%04d %-14s %-16s line=%d value=%s", i, nkd_token_name(p->tokens[i].type), p->tokens[i].text, p->tokens[i].line, value);
        nkd_text_append_line(out_text, out_cap, line);
    }
}
