#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_warper_run_source(nkd_runtime *rt, const char *source, int viewport_w, int viewport_h)
{
    if (rt == 0 || source == 0) {
        return 0;
    }
    nkd_runtime_init(rt, viewport_w, viewport_h);
    if (!nkd_runtime_build(rt, source)) {
        return 0;
    }
    if (!nkd_runtime_start(rt)) {
        return 0;
    }
    return nkd_runtime_tick(rt);
}

int nkd_warper_compile_only(nkd_program *p, const char *source)
{
    return nkd_build_from_source(p, source);
}
