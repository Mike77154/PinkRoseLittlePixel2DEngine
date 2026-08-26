#include "ir.h"

#include <stdio.h>
#include <string.h>

static void gk_ir_copy_value(GK_Arena *arena, GK_Value *dst, const GK_Value *src)
{
    *dst = *src;
    if (src->kind == GK_VALUE_STRING || src->kind == GK_VALUE_IDENT)
    {
        dst->str_value = gk_arena_strdup(arena, src->str_value);
    }
}

static int gk_ir_is_preset_kind(const char *kind)
{
    return gk_streq(kind, "preset") || gk_streq(kind, "template");
}

static const GK_AstProperty *gk_ir_find_property_on_object(const GK_Ast *ast, const GK_AstObject *object, const char *key)
{
    int i;
    for (i = 0; i < object->property_count; ++i)
    {
        const GK_AstProperty *property = &ast->properties[object->property_start + i];
        if (gk_streq(property->key, key))
        {
            return property;
        }
    }
    return 0;
}

static const GK_AstProperty *gk_ir_find_preset_property(const GK_Ast *ast, const GK_AstObject *object)
{
    const GK_AstProperty *property;
    property = gk_ir_find_property_on_object(ast, object, "use_preset");
    if (property)
    {
        return property;
    }
    property = gk_ir_find_property_on_object(ast, object, "preset");
    if (property)
    {
        return property;
    }
    return gk_ir_find_property_on_object(ast, object, "extends");
}

static int gk_ir_find_named_preset(const GK_Ast *ast, const char *name)
{
    int i;
    for (i = 0; i < ast->object_count; ++i)
    {
        const GK_AstObject *object = &ast->objects[i];
        if (gk_ir_is_preset_kind(object->kind) && gk_streq(object->name, name))
        {
            return i;
        }
    }
    return GK_ERROR;
}

static int gk_ir_validate_unique_names(const GK_Ast *ast, GK_Error *error)
{
    int i;
    int j;
    for (i = 0; i < ast->object_count; ++i)
    {
        const GK_AstObject *a = &ast->objects[i];
        for (j = i + 1; j < ast->object_count; ++j)
        {
            const GK_AstObject *b = &ast->objects[j];
            if (!gk_streq(a->name, b->name))
            {
                continue;
            }
            if (gk_ir_is_preset_kind(a->kind) == gk_ir_is_preset_kind(b->kind))
            {
                gk_error_set(error, 0, 0, "duplicate %s name %s", gk_ir_is_preset_kind(a->kind) ? "preset" : "object", a->name);
                return GK_ERROR;
            }
        }
    }
    return GK_OK;
}

static int gk_ir_parse_preset_segment(const char *source, int start, int end, char *out_name, int out_cap)
{
    int left;
    int right;
    int len;
    left = start;
    right = end;
    while (left < right && (source[left] == ' ' || source[left] == '\t'))
    {
        left += 1;
    }
    while (right > left && (source[right - 1] == ' ' || source[right - 1] == '\t'))
    {
        right -= 1;
    }
    len = right - left;
    if (len <= 0)
    {
        out_name[0] = '\0';
        return GK_OK;
    }
    if (len >= out_cap)
    {
        return GK_ERROR;
    }
    memcpy(out_name, source + left, (size_t)len);
    out_name[len] = '\0';
    return GK_OK;
}

static int gk_ir_collect_lineage_recursive(const GK_Ast *ast,
                                           int object_index,
                                           int *lineage,
                                           int *lineage_count,
                                           int *visiting,
                                           int *included,
                                           GK_Error *error)
{
    const GK_AstObject *object;
    const GK_AstProperty *preset_property;
    object = &ast->objects[object_index];

    if (visiting[object_index])
    {
        gk_error_set(error, 0, 0, "preset cycle near %s%s", object->name, "");
        return GK_ERROR;
    }
    if (included[object_index])
    {
        return GK_OK;
    }

    visiting[object_index] = 1;
    preset_property = gk_ir_find_preset_property(ast, object);
    if (preset_property)
    {
        const char *text;
        int length;
        int start;
        int i;
        char preset_name[GK_MAX_PATH];

        if (!(preset_property->value.kind == GK_VALUE_STRING || preset_property->value.kind == GK_VALUE_IDENT))
        {
            gk_error_set(error, 0, 0, "preset list must be string or ident in %s", object->name, "");
            return GK_ERROR;
        }
        text = preset_property->value.str_value;
        length = (int)strlen(text);
        start = 0;
        for (i = 0; i <= length; ++i)
        {
            if (text[i] == ',' || text[i] == '\0')
            {
                int preset_index;
                if (gk_ir_parse_preset_segment(text, start, i, preset_name, (int)sizeof(preset_name)) != GK_OK)
                {
                    gk_error_set(error, 0, 0, "preset name too long in %s", object->name, "");
                    return GK_ERROR;
                }
                if (preset_name[0] != '\0')
                {
                    preset_index = gk_ir_find_named_preset(ast, preset_name);
                    if (preset_index < 0)
                    {
                        gk_error_set(error, 0, 0, "unknown preset %s", preset_name, "");
                        return GK_ERROR;
                    }
                    if (gk_ir_collect_lineage_recursive(ast, preset_index, lineage, lineage_count, visiting, included, error) != GK_OK)
                    {
                        return GK_ERROR;
                    }
                }
                start = i + 1;
            }
        }
    }

    visiting[object_index] = 0;
    if (!included[object_index])
    {
        if (*lineage_count >= GK_MAX_OBJECTS)
        {
            gk_error_set(error, 0, 0, "preset lineage overflow for %s", object->name, "");
            return GK_ERROR;
        }
        lineage[*lineage_count] = object_index;
        *lineage_count += 1;
        included[object_index] = 1;
    }
    return GK_OK;
}

static int gk_ir_object_put_property(GK_Ir *ir, GK_IrObject *object, int object_index, const char *key, const GK_Value *value, GK_Error *error)
{
    int i;
    GK_IrProperty *property;
    for (i = 0; i < object->property_count; ++i)
    {
        property = &ir->properties[object->property_start + i];
        if (gk_streq(property->key, key))
        {
            gk_ir_copy_value(ir->arena, &property->value, value);
            return GK_OK;
        }
    }
    if (ir->property_count >= GK_MAX_IR_PROPERTIES)
    {
        gk_error_set(error, 0, 0, "IR property overflow %s%s", "", "");
        return GK_ERROR;
    }
    property = &ir->properties[ir->property_count++];
    property->object_index = object_index;
    property->key = gk_arena_strdup(ir->arena, key);
    gk_ir_copy_value(ir->arena, &property->value, value);
    object->property_count += 1;
    return GK_OK;
}

static int gk_ir_append_rule_from_ast(GK_Ir *ir, int event_index, const GK_AstRule *src_rule, const GK_Ast *ast, GK_Error *error)
{
    int a;
    int argi;
    GK_IrRule *dst_rule;
    if (ir->rule_count >= GK_MAX_IR_RULES)
    {
        gk_error_set(error, 0, 0, "IR rule overflow %s%s", "", "");
        return GK_ERROR;
    }
    dst_rule = &ir->rules[ir->rule_count++];
    memset(dst_rule, 0, sizeof(*dst_rule));
    dst_rule->event_index = event_index;
    dst_rule->cond_kind = src_rule->cond_kind;
    dst_rule->negate = src_rule->negate;
    dst_rule->predicate_name = src_rule->predicate_name ? gk_arena_strdup(ir->arena, src_rule->predicate_name) : 0;
    dst_rule->argc = src_rule->argc;
    dst_rule->action_start = ir->action_count;
    dst_rule->action_count = src_rule->action_count;
    for (argi = 0; argi < src_rule->argc; ++argi)
    {
        gk_ir_copy_value(ir->arena, &dst_rule->args[argi], &src_rule->args[argi]);
    }
    for (a = 0; a < src_rule->action_count; ++a)
    {
        const GK_AstAction *src_action;
        GK_IrAction *dst_action;
        if (ir->action_count >= GK_MAX_IR_ACTIONS)
        {
            gk_error_set(error, 0, 0, "IR action overflow %s%s", "", "");
            return GK_ERROR;
        }
        src_action = &ast->actions[src_rule->action_start + a];
        dst_action = &ir->actions[ir->action_count++];
        memset(dst_action, 0, sizeof(*dst_action));
        dst_action->rule_index = ir->rule_count - 1;
        dst_action->kind = src_action->kind;
        dst_action->name = gk_arena_strdup(ir->arena, src_action->name);
        dst_action->argc = src_action->argc;
        for (argi = 0; argi < src_action->argc; ++argi)
        {
            gk_ir_copy_value(ir->arena, &dst_action->args[argi], &src_action->args[argi]);
        }
    }
    return GK_OK;
}

static int gk_ir_event_name_index(const char **names, int count, const char *name)
{
    int i;
    for (i = 0; i < count; ++i)
    {
        if (gk_streq(names[i], name))
        {
            return i;
        }
    }
    return GK_ERROR;
}

static int gk_ir_emit_object_from_ast(const GK_Ast *ast, GK_Ir *ir, int object_index, GK_Error *error)
{
    int lineage[GK_MAX_OBJECTS];
    int visiting[GK_MAX_OBJECTS];
    int included[GK_MAX_OBJECTS];
    const GK_AstEvent *event_occurrences[GK_MAX_EVENTS];
    const char *unique_event_names[GK_MAX_EVENTS];
    int lineage_count;
    int occurrence_count;
    int unique_event_count;
    int i;
    int j;
    GK_IrObject *dst_object;
    const GK_AstObject *root_object;

    memset(lineage, 0, sizeof(lineage));
    memset(visiting, 0, sizeof(visiting));
    memset(included, 0, sizeof(included));
    memset(event_occurrences, 0, sizeof(event_occurrences));
    memset(unique_event_names, 0, sizeof(unique_event_names));

    lineage_count = 0;
    occurrence_count = 0;
    unique_event_count = 0;
    root_object = &ast->objects[object_index];

    if (gk_ir_collect_lineage_recursive(ast, object_index, lineage, &lineage_count, visiting, included, error) != GK_OK)
    {
        return GK_ERROR;
    }

    if (ir->object_count >= GK_MAX_IR_OBJECTS)
    {
        gk_error_set(error, 0, 0, "IR object overflow %s%s", "", "");
        return GK_ERROR;
    }
    dst_object = &ir->objects[ir->object_count++];
    memset(dst_object, 0, sizeof(*dst_object));
    dst_object->kind = gk_arena_strdup(ir->arena, root_object->kind);
    dst_object->name = gk_arena_strdup(ir->arena, root_object->name);
    dst_object->property_start = ir->property_count;
    dst_object->event_start = ir->event_count;

    for (i = 0; i < lineage_count; ++i)
    {
        const GK_AstObject *src_object = &ast->objects[lineage[i]];
        int p;
        for (p = 0; p < src_object->property_count; ++p)
        {
            const GK_AstProperty *src_property = &ast->properties[src_object->property_start + p];
            if (gk_streq(src_property->key, "use_preset") || gk_streq(src_property->key, "preset") || gk_streq(src_property->key, "extends"))
            {
                continue;
            }
            if (gk_ir_object_put_property(ir, dst_object, ir->object_count - 1, src_property->key, &src_property->value, error) != GK_OK)
            {
                return GK_ERROR;
            }
        }
        for (p = 0; p < src_object->event_count; ++p)
        {
            const GK_AstEvent *src_event = &ast->events[src_object->event_start + p];
            if (occurrence_count >= GK_MAX_EVENTS)
            {
                gk_error_set(error, 0, 0, "event occurrence overflow in %s", root_object->name, "");
                return GK_ERROR;
            }
            event_occurrences[occurrence_count++] = src_event;
            if (gk_ir_event_name_index(unique_event_names, unique_event_count, src_event->name) < 0)
            {
                if (unique_event_count >= GK_MAX_EVENTS)
                {
                    gk_error_set(error, 0, 0, "unique event overflow in %s", root_object->name, "");
                    return GK_ERROR;
                }
                unique_event_names[unique_event_count++] = src_event->name;
            }
        }
    }

    for (i = 0; i < unique_event_count; ++i)
    {
        GK_IrEvent *dst_event;
        if (ir->event_count >= GK_MAX_IR_EVENTS)
        {
            gk_error_set(error, 0, 0, "IR event overflow %s%s", "", "");
            return GK_ERROR;
        }
        dst_event = &ir->events[ir->event_count++];
        memset(dst_event, 0, sizeof(*dst_event));
        dst_event->object_index = ir->object_count - 1;
        dst_event->name = gk_arena_strdup(ir->arena, unique_event_names[i]);
        dst_event->rule_start = ir->rule_count;
        for (j = 0; j < occurrence_count; ++j)
        {
            const GK_AstEvent *src_event = event_occurrences[j];
            int r;
            if (!gk_streq(src_event->name, unique_event_names[i]))
            {
                continue;
            }
            for (r = 0; r < src_event->rule_count; ++r)
            {
                const GK_AstRule *src_rule = &ast->rules[src_event->rule_start + r];
                if (gk_ir_append_rule_from_ast(ir, ir->event_count - 1, src_rule, ast, error) != GK_OK)
                {
                    return GK_ERROR;
                }
                dst_event->rule_count += 1;
            }
        }
        dst_object->event_count += 1;
    }

    return GK_OK;
}

void gk_ir_init(GK_Ir *ir, GK_Arena *arena)
{
    memset(ir, 0, sizeof(*ir));
    ir->arena = arena;
}

int gk_ir_from_ast(const GK_Ast *ast, GK_Ir *ir, GK_Error *error)
{
    int i;
    if (gk_ir_validate_unique_names(ast, error) != GK_OK)
    {
        return GK_ERROR;
    }
    for (i = 0; i < ast->object_count; ++i)
    {
        const GK_AstObject *object = &ast->objects[i];
        if (gk_ir_is_preset_kind(object->kind))
        {
            continue;
        }
        if (gk_ir_emit_object_from_ast(ast, ir, i, error) != GK_OK)
        {
            return GK_ERROR;
        }
    }
    return GK_OK;
}

static void gk_ir_print_value(const GK_Value *value)
{
    switch (value->kind)
    {
        case GK_VALUE_STRING: printf("\"%s\"", value->str_value); break;
        case GK_VALUE_IDENT: printf("%s", value->str_value); break;
        case GK_VALUE_INT: printf("%ld", value->int_value); break;
        case GK_VALUE_BOOL: printf(value->int_value ? "true" : "false"); break;
        default: printf("none"); break;
    }
}

void gk_ir_print(const GK_Ir *ir)
{
    int i;
    int p;
    int e;
    int r;
    int a;
    const GK_IrObject *object;
    const GK_IrEvent *event;
    const GK_IrRule *rule;
    const GK_IrAction *action;

    printf("IR\n");
    for (i = 0; i < ir->object_count; ++i)
    {
        object = &ir->objects[i];
        printf("[%s %s]\n", object->kind, object->name);
        for (p = 0; p < object->property_count; ++p)
        {
            const GK_IrProperty *property = &ir->properties[object->property_start + p];
            printf("  .prop %s=", property->key);
            gk_ir_print_value(&property->value);
            printf("\n");
        }
        for (e = 0; e < object->event_count; ++e)
        {
            event = &ir->events[object->event_start + e];
            printf("  .event %s\n", event->name);
            for (r = 0; r < event->rule_count; ++r)
            {
                rule = &ir->rules[event->rule_start + r];
                if (rule->predicate_name)
                {
                    printf("    .guard %s%s(", rule->negate ? "not " : "", rule->predicate_name);
                    for (a = 0; a < rule->argc; ++a)
                    {
                        if (a > 0)
                        {
                            printf(", ");
                        }
                        gk_ir_print_value(&rule->args[a]);
                    }
                    printf(")\n");
                }
                for (a = 0; a < rule->action_count; ++a)
                {
                    int argi;
                    action = &ir->actions[rule->action_start + a];
                    printf("    .%s %s", action->kind == GK_ACTION_SELF ? "self" : (action->kind == GK_ACTION_SYSTEM ? "system" : "call"), action->name);
                    for (argi = 0; argi < action->argc; ++argi)
                    {
                        printf(" ");
                        gk_ir_print_value(&action->args[argi]);
                    }
                    printf("\n");
                }
            }
        }
    }
}
