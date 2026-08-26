#include "lumi_warper.h"

void lumi_warper_init(lumi_warper* w)
{
    if (w == 0) return;
    w->active = 0;
    w->entry = lumi_slice_from_parts(0, 0u);
    w->generation = 0u;
}

int lumi_warper_mount(lumi_warper* w, const lumi_program* program, lumi_slice entry)
{
    if (w == 0 || program == 0) return LUMI_ERR_BAD_ARG;
    w->active = program;
    w->entry = entry;
    w->generation = w->generation + 1u;
    return LUMI_OK;
}

int lumi_warper_swap(lumi_warper* w, lumi_runtime* rt, const lumi_program* next_program, lumi_slice next_entry, lumi_bool preserve_state)
{
    if (w == 0 || rt == 0 || next_program == 0) return LUMI_ERR_BAD_ARG;
    if (!preserve_state) lumi_rt_reset_state(rt);
    w->active = next_program;
    w->entry = next_entry;
    w->generation = w->generation + 1u;
    lumi_rt_mount(rt, next_program);
    return LUMI_OK;
}

int lumi_warper_run(lumi_warper* w, lumi_runtime* rt)
{
    if (w == 0 || rt == 0 || w->active == 0) return LUMI_ERR_BAD_ARG;
    lumi_rt_mount(rt, w->active);
    return lumi_rt_run(rt, w->entry);
}
