#ifndef GK_AST_H
#define GK_AST_H

#include "common.h"
#include "arena.h"

typedef enum GK_ActionKind
{
    GK_ACTION_SELF = 0,
    GK_ACTION_SYSTEM,
    GK_ACTION_CALL
} GK_ActionKind;

typedef enum GK_CondKind
{
    GK_COND_NONE = 0,
    GK_COND_IF,
    GK_COND_WHEN,
    GK_COND_UNLESS
} GK_CondKind;

typedef struct GK_AstProperty
{
    int      object_index;
    const char *key;
    GK_Value value;
} GK_AstProperty;

typedef struct GK_AstAction
{
    int           object_index;
    int           event_index;
    int           rule_index;
    GK_ActionKind kind;
    const char   *name;
    int           argc;
    GK_Value      args[GK_MAX_ARGS];
} GK_AstAction;

typedef struct GK_AstRule
{
    int         object_index;
    int         event_index;
    GK_CondKind cond_kind;
    int         negate;
    const char *predicate_name;
    int         argc;
    GK_Value    args[GK_MAX_ARGS];
    int         action_start;
    int         action_count;
} GK_AstRule;

typedef struct GK_AstEvent
{
    int         object_index;
    const char *name;
    int         rule_start;
    int         rule_count;
} GK_AstEvent;

typedef struct GK_AstObject
{
    const char *kind;
    const char *name;
    int         property_start;
    int         property_count;
    int         event_start;
    int         event_count;
} GK_AstObject;

typedef struct GK_Ast
{
    GK_Arena        *arena;
    GK_AstObject     objects[GK_MAX_OBJECTS];
    GK_AstProperty   properties[GK_MAX_PROPERTIES];
    GK_AstEvent      events[GK_MAX_EVENTS];
    GK_AstRule       rules[GK_MAX_RULES];
    GK_AstAction     actions[GK_MAX_ACTIONS];
    int              object_count;
    int              property_count;
    int              event_count;
    int              rule_count;
    int              action_count;
} GK_Ast;

void gk_ast_init(GK_Ast *ast, GK_Arena *arena);
int  gk_ast_add_object(GK_Ast *ast, const char *kind, const char *name, GK_Error *error);
int  gk_ast_add_property(GK_Ast *ast, int object_index, const char *key, const GK_Value *value, GK_Error *error);
int  gk_ast_add_event(GK_Ast *ast, int object_index, const char *name, GK_Error *error);
int  gk_ast_add_rule(GK_Ast *ast, int object_index, int event_index, GK_CondKind cond_kind, int negate, const char *predicate_name, const GK_Value *args, int argc, GK_Error *error);
int  gk_ast_add_action(GK_Ast *ast, int object_index, int event_index, int rule_index, GK_ActionKind kind, const char *name, const GK_Value *args, int argc, GK_Error *error);
void gk_ast_print(const GK_Ast *ast);

#endif
