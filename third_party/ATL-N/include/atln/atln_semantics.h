#ifndef ATLN_SEMANTICS_H
#define ATLN_SEMANTICS_H

#include "atln_parser.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_SemanticOptions {
    ATLN_Bool strict_renpy_properties;
    ATLN_Bool allow_extensions;
} ATLN_SemanticOptions;

void atln_semantic_options_default(ATLN_SemanticOptions *options);
ATLN_Result atln_semantics_check(const ATLN_AstProgram *program, const ATLN_Symtab *symtab, const ATLN_Registry *registry, const ATLN_SemanticOptions *options, ATLN_Diagnostic *diag);

#ifdef __cplusplus
}
#endif

#endif
