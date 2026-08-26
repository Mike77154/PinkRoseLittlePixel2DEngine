#ifndef CPL_SEMANTICS_H
#define CPL_SEMANTICS_H

#include <stddef.h>

#include "ast.h"
#include "symtab.h"

int semantics_check_program(const Program *program, const Symtab *symtab, char *error, size_t error_cap);

#endif
