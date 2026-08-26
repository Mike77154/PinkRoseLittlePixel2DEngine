#ifndef ATLN_REGISTRY_H
#define ATLN_REGISTRY_H

#include "atln_ast.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_ExtensionTable {
    const char **properties;
    int property_count;
    const char **warpers;
    int warper_count;
    const char **statements;
    int statement_count;
} ATLN_ExtensionTable;

typedef struct ATLN_Registry {
    const ATLN_ExtensionTable *extensions;
    ATLN_Bool strict_renpy;
} ATLN_Registry;

void atln_registry_init(ATLN_Registry *registry);
void atln_registry_set_extensions(ATLN_Registry *registry, const ATLN_ExtensionTable *extensions);
void atln_registry_set_strict_renpy(ATLN_Registry *registry, ATLN_Bool strict_renpy);
ATLN_Bool atln_registry_is_core_property(ATLN_Span name);
ATLN_Bool atln_registry_is_property(const ATLN_Registry *registry, ATLN_Span name);
ATLN_Bool atln_registry_is_core_warper(ATLN_Span name);
ATLN_Bool atln_registry_is_warper(const ATLN_Registry *registry, ATLN_Span name);
ATLN_Bool atln_registry_is_core_event(ATLN_Span name);

#ifdef __cplusplus
}
#endif

#endif
