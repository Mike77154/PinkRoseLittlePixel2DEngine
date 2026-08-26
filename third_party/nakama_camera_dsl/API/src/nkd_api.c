#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_api_build(nkd_program *p, const char *source)
{
    return nkd_build_from_source(p, source);
}

int nkd_api_run_once(nkd_runtime *rt, const char *source, int viewport_w, int viewport_h)
{
    return nkd_warper_run_source(rt, source, viewport_w, viewport_h);
}

const char *nkd_api_version(void)
{
    return "nakama_camera_dsl 1.2.0-multimodule";
}
