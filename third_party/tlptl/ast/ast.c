#include "ast.h"

#include <stdio.h>
#include <string.h>

static void gk_value_print(const GK_Value *value)
{
    switch (value->kind)
    {
        case GK_VALUE_STRING:
            printf("\"%s\"", value->str_value);
            break;
        case GK_VALUE_IDENT:
            printf("%s", value->str_value);
            break;
        case GK_VALUE_BOOL:
            printf(value->int_value ? "true" : "false");
            break;
        case GK_VALUE_INT:
            printf("%ld", value->int_value);
            break;
        default:
            printf("none");
            break;
    }
}

void gk_ast_init(GK_Ast *ast, GK_Arena *arena)
{
    memset(ast, 0, sizeof(*ast));
    ast->arena = arena;
}

int gk_ast_add_object(GK_Ast *ast, const char *kind, const char *name, GK_Error *error)
{
    GK_AstObject *object;
    if (ast->object_count >= GK_MAX_OBJECTS)
    {
        gk_error_set(error, 0, 0, "too many objects %s%s", "", "");
        return GK_ERROR;
    }
    object = &ast->objects[ast->object_count];
    object->kind = gk_arena_strdup(ast->arena, kind);
    object->name = gk_arena_strdup(ast->arena, name);
    object->property_start = ast->property_count;
    object->property_count = 0;
    object->event_start = ast->event_count;
    object->event_count = 0;
    if (!object->kind || !object->name)
    {
        gk_error_set(error, 0, 0, "arena exhausted for object %s%s", kind, "");
        return GK_ERROR;
    }
    ast->object_count += 1;
    return ast->object_count - 1;
}

int gk_ast_add_property(GK_Ast *ast, int object_index, const char *key, const GK_Value *value, GK_Error *error)
{
    GK_AstProperty *property;
    if (ast->property_count >= GK_MAX_PROPERTIES)
    {
        gk_error_set(error, 0, 0, "too many properties %s%s", "", "");
        return GK_ERROR;
    }
    property = &ast->properties[ast->property_count];
    property->object_index = object_index;
    property->key = gk_arena_strdup(ast->arena, key);
    property->value = *value;
    if (value->kind == GK_VALUE_STRING || value->kind == GK_VALUE_IDENT)
    {
        property->value.str_value = gk_arena_strdup(ast->arena, value->str_value);
    }
    if (!property->key || ((value->kind == GK_VALUE_STRING || value->kind == GK_VALUE_IDENT) && !property->value.str_value))
    {
        gk_error_set(error, 0, 0, "arena exhausted for property %s%s", key, "");
        return GK_ERROR;
    }
    ast->properties[ast->property_count] = *property;
    ast->property_count += 1;
    ast->objects[object_index].property_count += 1;
    return ast->property_count - 1;
}

int gk_ast_add_event(GK_Ast *ast, int object_index, const char *name, GK_Error *error)
{
    GK_AstEvent *event;
    if (ast->event_count >= GK_MAX_EVENTS)
    {
        gk_error_set(error, 0, 0, "too many events %s%s", "", "");
        return GK_ERROR;
    }
    event = &ast->events[ast->event_count];
    event->object_index = object_index;
    event->name = gk_arena_strdup(ast->arena, name);
    event->rule_start = ast->rule_count;
    event->rule_count = 0;
    if (!event->name)
    {
        gk_error_set(error, 0, 0, "arena exhausted for event %s%s", name, "");
        return GK_ERROR;
    }
    ast->event_count += 1;
    ast->objects[object_index].event_count += 1;
    return ast->event_count - 1;
}

int gk_ast_add_rule(GK_Ast *ast, int object_index, int event_index, GK_CondKind cond_kind, int negate, const char *predicate_name, const GK_Value *args, int argc, GK_Error *error)
{
    GK_AstRule *rule;
    int i;
    if (ast->rule_count >= GK_MAX_RULES)
    {
        gk_error_set(error, 0, 0, "too many rules %s%s", "", "");
        return GK_ERROR;
    }
    rule = &ast->rules[ast->rule_count];
    memset(rule, 0, sizeof(*rule));
    rule->object_index = object_index;
    rule->event_index = event_index;
    rule->cond_kind = cond_kind;
    rule->negate = negate;
    rule->predicate_name = predicate_name ? gk_arena_strdup(ast->arena, predicate_name) : 0;
    rule->action_start = ast->action_count;
    rule->action_count = 0;
    rule->argc = argc;
    for (i = 0; i < argc; ++i)
    {
        rule->args[i] = args[i];
        if (args[i].kind == GK_VALUE_STRING || args[i].kind == GK_VALUE_IDENT)
        {
            rule->args[i].str_value = gk_arena_strdup(ast->arena, args[i].str_value);
        }
    }
    ast->rule_count += 1;
    ast->events[event_index].rule_count += 1;
    return ast->rule_count - 1;
}

int gk_ast_add_action(GK_Ast *ast, int object_index, int event_index, int rule_index, GK_ActionKind kind, const char *name, const GK_Value *args, int argc, GK_Error *error)
{
    GK_AstAction *action;
    int i;
    if (ast->action_count >= GK_MAX_ACTIONS)
    {
        gk_error_set(error, 0, 0, "too many actions %s%s", "", "");
        return GK_ERROR;
    }
    action = &ast->actions[ast->action_count];
    memset(action, 0, sizeof(*action));
    action->object_index = object_index;
    action->event_index = event_index;
    action->rule_index = rule_index;
    action->kind = kind;
    action->name = gk_arena_strdup(ast->arena, name);
    action->argc = argc;
    for (i = 0; i < argc; ++i)
    {
        action->args[i] = args[i];
        if (args[i].kind == GK_VALUE_STRING || args[i].kind == GK_VALUE_IDENT)
        {
            action->args[i].str_value = gk_arena_strdup(ast->arena, args[i].str_value);
        }
    }
    if (!action->name)
    {
        gk_error_set(error, 0, 0, "arena exhausted for action %s%s", name, "");
        return GK_ERROR;
    }
    ast->action_count += 1;
    ast->rules[rule_index].action_count += 1;
    return ast->action_count - 1;
}

void gk_ast_print(const GK_Ast *ast)
{
    int i;
    int j;
    int k;
    int p;
    const GK_AstObject *object;
    const GK_AstEvent *event;
    const GK_AstRule *rule;
    const GK_AstAction *action;

    for (i = 0; i < ast->object_count; ++i)
    {
        object = &ast->objects[i];
        printf("[%s %s]\n", object->kind, object->name);
        for (p = 0; p < object->property_count; ++p)
        {
            const GK_AstProperty *property = &ast->properties[object->property_start + p];
            printf("  %s=", property->key);
            gk_value_print(&property->value);
            printf("\n");
        }
        for (j = 0; j < object->event_count; ++j)
        {
            event = &ast->events[object->event_start + j];
            printf("  %s:\n", event->name);
            for (k = 0; k < event->rule_count; ++k)
            {
                int a;
                rule = &ast->rules[event->rule_start + k];
                if (rule->cond_kind != GK_COND_NONE)
                {
                    printf("    guard %s%s(", rule->negate ? "not " : "", rule->predicate_name ? rule->predicate_name : "<none>");
                    for (a = 0; a < rule->argc; ++a)
                    {
                        if (a > 0)
                        {
                            printf(", ");
                        }
                        gk_value_print(&rule->args[a]);
                    }
                    printf(")\n");
                }
                for (a = 0; a < rule->action_count; ++a)
                {
                    int argi;
                    action = &ast->actions[rule->action_start + a];
                    printf("    %s%s", action->kind == GK_ACTION_SELF ? "!" : (action->kind == GK_ACTION_SYSTEM ? "@" : "("), action->name);
                    for (argi = 0; argi < action->argc; ++argi)
                    {
                        if (action->kind == GK_ACTION_CALL)
                        {
                            printf(argi == 0 ? " " : ", ");
                        }
                        else
                        {
                            printf(" ");
                        }
                        gk_value_print(&action->args[argi]);
                    }
                    if (action->kind == GK_ACTION_CALL)
                    {
                        printf(")");
                    }
                    printf("\n");
                }
            }
        }
        printf("\n");
    }
}
