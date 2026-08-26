#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_runtime_init(nkd_runtime *rt, int viewport_w, int viewport_h)
{
    if (rt == 0) {
        return;
    }
    nkd_program_init(&rt->program);
    nkd_vm_init(&rt->vm, viewport_w, viewport_h);
}

int nkd_runtime_build(nkd_runtime *rt, const char *source)
{
    if (rt == 0) {
        return 0;
    }
    return nkd_build_from_source(&rt->program, source);
}

int nkd_runtime_start(nkd_runtime *rt)
{
    if (rt == 0) {
        return 0;
    }
    return nkd_vm_exec_init(&rt->vm, &rt->program);
}

int nkd_runtime_tick(nkd_runtime *rt)
{
    if (rt == 0) {
        return 0;
    }
    return nkd_vm_exec_tick(&rt->vm, &rt->program);
}
