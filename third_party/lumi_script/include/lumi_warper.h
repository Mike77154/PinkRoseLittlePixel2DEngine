#ifndef LUMI_WARPER_H
#define LUMI_WARPER_H

#include "lumi_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_warper {
    const lumi_program* active;
    lumi_slice         entry;
    lumi_u32           generation;
} lumi_warper;

void lumi_warper_init(lumi_warper* w);
int  lumi_warper_mount(lumi_warper* w, const lumi_program* program, lumi_slice entry);
int  lumi_warper_swap(lumi_warper* w, lumi_runtime* rt, const lumi_program* next_program, lumi_slice next_entry, lumi_bool preserve_state);
int  lumi_warper_run(lumi_warper* w, lumi_runtime* rt);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_WARPER_H */
