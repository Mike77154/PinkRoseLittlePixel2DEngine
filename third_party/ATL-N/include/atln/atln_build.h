#ifndef ATLN_BUILD_H
#define ATLN_BUILD_H

#include "atln_warper.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_BuildConfig {
    ATLN_Bool keep_ir;
    ATLN_Bool strict_renpy;
    const ATLN_ExtensionTable *extensions;
    int max_values;
    int max_props;
    int max_choices;
    int max_choice_entries;
    int max_handlers;
    int max_transforms;
    int max_ir;
    int max_code;
} ATLN_BuildConfig;

void atln_build_config_default(ATLN_BuildConfig *config);
ATLN_Result atln_build_program(ATLN_Arena *arena, const char *source, int source_length, const ATLN_BuildConfig *config, ATLN_Program *out_program, ATLN_Diagnostic *out_diag);

#ifdef __cplusplus
}
#endif

#endif
