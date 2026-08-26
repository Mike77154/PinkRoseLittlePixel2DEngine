#ifndef ATLN_AST_H
#define ATLN_AST_H

#include "atln_value.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_AstUnitKind {
    ATLN_AST_UNIT_TRANSFORM = 1,
    ATLN_AST_UNIT_IMAGE,
    ATLN_AST_UNIT_SHOW,
    ATLN_AST_UNIT_SCENE,
    ATLN_AST_UNIT_ANONYMOUS_BLOCK
} ATLN_AstUnitKind;

typedef enum ATLN_AstStmtKind {
    ATLN_AST_STMT_PROP = 1,
    ATLN_AST_STMT_PAUSE,
    ATLN_AST_STMT_PASS,
    ATLN_AST_STMT_REPEAT,
    ATLN_AST_STMT_BLOCK,
    ATLN_AST_STMT_PARALLEL,
    ATLN_AST_STMT_CHOICE,
    ATLN_AST_STMT_ANIMATION,
    ATLN_AST_STMT_ON,
    ATLN_AST_STMT_DISPLAYABLE,
    ATLN_AST_STMT_TRANSFORM_EXPR,
    ATLN_AST_STMT_CONTAINS_INLINE,
    ATLN_AST_STMT_CONTAINS_BLOCK,
    ATLN_AST_STMT_FUNCTION,
    ATLN_AST_STMT_TIME,
    ATLN_AST_STMT_EVENT,
    ATLN_AST_STMT_INTERP
} ATLN_AstStmtKind;

typedef struct ATLN_AstProp ATLN_AstProp;
typedef struct ATLN_AstStmt ATLN_AstStmt;
typedef struct ATLN_AstBlock ATLN_AstBlock;
typedef struct ATLN_AstBranch ATLN_AstBranch;
typedef struct ATLN_AstNameList ATLN_AstNameList;
typedef struct ATLN_AstUnit ATLN_AstUnit;

struct ATLN_AstProp {
    int property_symbol;
    ATLN_Value value;
    ATLN_Value knots[ATLN_MAX_KNOTS];
    int knot_count;
    int circular_mode;
    ATLN_Value circles;
    ATLN_AstProp *next;
};

struct ATLN_AstBlock {
    ATLN_AstStmt *first;
    ATLN_AstStmt *last;
    int stmt_count;
};

struct ATLN_AstBranch {
    ATLN_AstBlock block;
    ATLN_Value weight;
    ATLN_AstBranch *next;
    int line;
    int column;
};

struct ATLN_AstNameList {
    int symbol_id;
    ATLN_AstNameList *next;
};

struct ATLN_AstStmt {
    ATLN_AstStmtKind kind;
    int line;
    int column;
    ATLN_AstStmt *next;
    union {
        struct {
            ATLN_AstProp *first;
            ATLN_AstProp *last;
            int count;
        } prop;
        struct {
            ATLN_Value duration;
        } pause_stmt;
        struct {
            ATLN_Bool has_count;
            ATLN_Value count;
            int loop_slot;
        } repeat_stmt;
        struct {
            ATLN_AstBlock block;
        } block_stmt;
        struct {
            ATLN_AstBranch *first;
            ATLN_AstBranch *last;
            int count;
        } branch_stmt;
        struct {
            ATLN_AstNameList *events;
            ATLN_AstBlock block;
        } on_stmt;
        struct {
            ATLN_Value child;
            ATLN_Bool has_transition;
            ATLN_Value transition;
        } displayable_stmt;
        struct {
            ATLN_Value child;
        } contains_inline_stmt;
        struct {
            ATLN_AstBlock block;
        } contains_block_stmt;
        struct {
            ATLN_Value transform;
        } transform_expr_stmt;
        struct {
            ATLN_Value function;
        } function_stmt;
        struct {
            ATLN_Value value;
        } time_stmt;
        struct {
            int event_symbol;
        } event_stmt;
        struct {
            ATLN_Value warper;
            ATLN_Value duration;
            ATLN_AstProp *first_prop;
            ATLN_AstProp *last_prop;
            int prop_count;
        } interp_stmt;
    } as;
};

struct ATLN_AstUnit {
    ATLN_AstUnitKind kind;
    int name_symbol;
    ATLN_Span name_text;
    ATLN_Span params_text;
    ATLN_AstBlock block;
    ATLN_AstUnit *next;
    int line;
    int column;
};

typedef struct ATLN_AstProgram {
    ATLN_AstUnit *first;
    ATLN_AstUnit *last;
    int unit_count;
} ATLN_AstProgram;

ATLN_AstStmt *atln_ast_stmt_new(ATLN_Arena *arena, ATLN_AstStmtKind kind, int line, int column);
ATLN_AstProp *atln_ast_prop_new(ATLN_Arena *arena, int property_symbol, ATLN_Value value);
ATLN_AstBranch *atln_ast_branch_new(ATLN_Arena *arena, int line, int column);
ATLN_AstNameList *atln_ast_name_new(ATLN_Arena *arena, int symbol_id);
ATLN_AstUnit *atln_ast_unit_new(ATLN_Arena *arena, ATLN_AstUnitKind kind, int line, int column);
void atln_ast_block_append(ATLN_AstBlock *block, ATLN_AstStmt *stmt);
void atln_ast_prop_append(ATLN_AstStmt *stmt, ATLN_AstProp *prop);
void atln_ast_interp_prop_append(ATLN_AstStmt *stmt, ATLN_AstProp *prop);
void atln_ast_branch_append(ATLN_AstStmt *stmt, ATLN_AstBranch *branch);
void atln_ast_program_append(ATLN_AstProgram *program, ATLN_AstUnit *unit);

#ifdef __cplusplus
}
#endif

#endif
