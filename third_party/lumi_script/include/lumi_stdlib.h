#ifndef LUMI_STDLIB_H
#define LUMI_STDLIB_H

#include "lumi_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_stdlib_options {
    lumi_u8 button_immediate;
    lumi_u8 log_show;
} lumi_stdlib_options;

void lumi_stdlib_options_default(lumi_stdlib_options* opt);
int  lumi_stdlib_install(lumi_runtime* rt, const lumi_stdlib_options* opt);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_STDLIB_H */
