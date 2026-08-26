#ifndef CPL_AST_H
#define CPL_AST_H

#include <stdio.h>

#include "symtab.h"

typedef struct Assign Assign;
typedef struct ModuleDecl ModuleDecl;
typedef struct StatePatch StatePatch;
typedef struct StateDecl StateDecl;
typedef struct RuleDecl RuleDecl;
typedef struct ProfileDecl ProfileDecl;

struct Assign {
    int key_sym;
    int value_sym;
    Assign *next;
};

struct ModuleDecl {
    int name_sym;
    int preset_sym;
    Assign *fields;
    ModuleDecl *next;
};

struct StatePatch {
    int module_sym;
    Assign *fields;
    StatePatch *next;
};

struct StateDecl {
    int name_sym;
    StatePatch *patches;
    StateDecl *next;
};

struct RuleDecl {
    int cond_sym;
    int action_sym;
    RuleDecl *next;
};

struct ProfileDecl {
    int name_sym;
    int host_sym;
    int target_sym;
    ModuleDecl *modules;
    StateDecl *states;
    RuleDecl *rules;
    ProfileDecl *next;
};

typedef struct Program {
    ProfileDecl *profiles;
} Program;

void ast_dump(const Program *program, const Symtab *symtab, FILE *out);

#endif
