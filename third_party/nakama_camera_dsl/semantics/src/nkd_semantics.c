#include "nakama_camera_dsl/nkd_semantics.h"
#include "nakama_camera_dsl/nkd_common.h"

static int nkd_semantics_count_block_children(const nkd_program *p, int node_index)
{
    int count;
    int child;
    if (p == 0 || node_index < 0) {
        return 0;
    }
    count = 0;
    child = p->ast[node_index].first_child;
    while (child >= 0) {
        count += 1;
        child = p->ast[child].next_sibling;
    }
    return count;
}

int nkd_semantics_check(nkd_program *p)
{
    if (p == 0) {
        return 0;
    }
    p->error[0] = '\0';
    if (p->root_scene < 0 && p->root_tick < 0) {
        nkd_text_copy(p->error, NKD_ERROR_CHARS, "program needs a scene or tick block");
        return 0;
    }
    if (p->root_scene >= 0 && nkd_semantics_count_block_children(p, p->root_scene) < 1) {
        nkd_text_copy(p->error, NKD_ERROR_CHARS, "scene block is empty");
        return 0;
    }
    return 1;
}
