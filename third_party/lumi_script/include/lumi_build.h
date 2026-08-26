#ifndef LUMI_BUILD_H
#define LUMI_BUILD_H

#include "lumi_config.h"
#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

const char* lumi_build_name(void);
const char* lumi_build_version(void);
const char* lumi_build_standard(void);
int lumi_build_emit_caps(lumi_emit_fn emit, void* user);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_BUILD_H */
