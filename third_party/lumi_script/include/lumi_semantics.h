#ifndef LUMI_SEMANTICS_H
#define LUMI_SEMANTICS_H

#include "lumi_error.h"
#include "lumi_symtab.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_semantic_phase {
    LUMI_PHASE_SEMANTICS = 1
} lumi_semantic_phase;

typedef struct lumi_semantics_options {
    lumi_u8 strict;
    lumi_error_sink* errors;
} lumi_semantics_options;

typedef struct lumi_semantics_result {
    lumi_u16 block_count;
    lumi_u16 event_count;
    lumi_u16 var_count;
    lumi_u16 warning_count;
    lumi_u16 error_count;
} lumi_semantics_result;

void lumi_semantics_options_default(lumi_semantics_options* opt);
int  lumi_semantics_analyze(const lumi_ast* ast,
                            lumi_symtab* symbols,
                            const lumi_semantics_options* opt,
                            lumi_semantics_result* result);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_SEMANTICS_H */
