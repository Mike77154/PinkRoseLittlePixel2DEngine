#include "bytecode.h"

#include <stdio.h>
#include <string.h>

#define GK_BC_MAGIC "GKBC03"

static int gk_bc_const_add(GK_BytecodeProgram *program, const char *text, GK_Error *error)
{
    int i;
    char *copy;
    for (i = 0; i < program->const_count; ++i)
    {
        if (gk_streq(program->consts[i].text, text))
        {
            return i;
        }
    }
    if (program->const_count >= GK_MAX_CONSTS)
    {
        gk_error_set(error, 0, 0, "constant pool overflow %s%s", "", "");
        return GK_ERROR;
    }
    copy = gk_arena_strdup(program->arena, text);
    if (!copy)
    {
        gk_error_set(error, 0, 0, "arena exhausted for constant %s%s", text, "");
        return GK_ERROR;
    }
    program->consts[program->const_count].text = copy;
    program->const_count += 1;
    return program->const_count - 1;
}

static int gk_bc_value_from_ir(GK_BytecodeProgram *program, const GK_Value *value, GK_BcValue *out_value, GK_Error *error)
{
    memset(out_value, 0, sizeof(*out_value));
    switch (value->kind)
    {
        case GK_VALUE_STRING:
            out_value->kind = GK_BC_VALUE_STRING;
            out_value->string_id = gk_bc_const_add(program, value->str_value, error);
            return out_value->string_id >= 0 ? GK_OK : GK_ERROR;
        case GK_VALUE_IDENT:
            out_value->kind = GK_BC_VALUE_IDENT;
            out_value->string_id = gk_bc_const_add(program, value->str_value, error);
            return out_value->string_id >= 0 ? GK_OK : GK_ERROR;
        case GK_VALUE_BOOL:
            out_value->kind = GK_BC_VALUE_BOOL;
            out_value->int_value = value->int_value;
            return GK_OK;
        case GK_VALUE_INT:
            out_value->kind = GK_BC_VALUE_INT;
            out_value->int_value = value->int_value;
            return GK_OK;
        default:
            return GK_OK;
    }
}

static int gk_bc_emit(GK_BytecodeProgram *program, int opcode, int symbol_id, int arg_base, int arg_count, int aux, int flags, GK_Error *error)
{
    GK_BcInstruction *instr;
    if (program->instruction_count >= GK_MAX_INSTRUCTIONS)
    {
        gk_error_set(error, 0, 0, "instruction buffer overflow %s%s", "", "");
        return GK_ERROR;
    }
    instr = &program->instructions[program->instruction_count];
    instr->opcode = opcode;
    instr->symbol_id = symbol_id;
    instr->arg_base = arg_base;
    instr->arg_count = arg_count;
    instr->aux = aux;
    instr->flags = flags;
    program->instruction_count += 1;
    return program->instruction_count - 1;
}

static int gk_bc_action_opcode(const GK_IrAction *ir_action)
{
    if (ir_action->kind == GK_ACTION_SYSTEM)
    {
        if (gk_streq(ir_action->name, "emit") || gk_streq(ir_action->name, "call") || gk_streq(ir_action->name, "dispatch"))
        {
            return GK_OP_EMIT;
        }
        if (gk_streq(ir_action->name, "halt") || gk_streq(ir_action->name, "return") || gk_streq(ir_action->name, "stop"))
        {
            return GK_OP_HALT;
        }
    }
    return ir_action->kind == GK_ACTION_SELF ? GK_OP_SELF : (ir_action->kind == GK_ACTION_SYSTEM ? GK_OP_SYSTEM : GK_OP_CALL);
}

void gk_bytecode_init(GK_BytecodeProgram *program, GK_Arena *arena)
{
    memset(program, 0, sizeof(*program));
    program->arena = arena;
}

int gk_bytecode_from_ir(const GK_Ir *ir, GK_BytecodeProgram *program, GK_Error *error)
{
    int i;
    int j;
    int k;
    int p;
    for (i = 0; i < ir->object_count; ++i)
    {
        GK_BcObject *bc_object;
        const GK_IrObject *ir_object;
        ir_object = &ir->objects[i];
        bc_object = &program->objects[program->object_count++];
        bc_object->kind_id = gk_bc_const_add(program, ir_object->kind, error);
        bc_object->name_id = gk_bc_const_add(program, ir_object->name, error);
        bc_object->property_start = program->property_count;
        bc_object->property_count = ir_object->property_count;
        bc_object->event_start = program->event_count;
        bc_object->event_count = ir_object->event_count;
        if (bc_object->kind_id < 0 || bc_object->name_id < 0)
        {
            return GK_ERROR;
        }
        for (p = 0; p < ir_object->property_count; ++p)
        {
            GK_BcProperty *bc_property;
            GK_BcValue bc_value;
            const GK_IrProperty *ir_property;
            ir_property = &ir->properties[ir_object->property_start + p];
            bc_property = &program->properties[program->property_count++];
            bc_property->object_index = i;
            bc_property->key_id = gk_bc_const_add(program, ir_property->key, error);
            if (bc_property->key_id < 0)
            {
                return GK_ERROR;
            }
            if (gk_bc_value_from_ir(program, &ir_property->value, &bc_value, error) != GK_OK)
            {
                return GK_ERROR;
            }
            bc_property->value = bc_value;
        }
        for (j = 0; j < ir_object->event_count; ++j)
        {
            GK_BcEvent *bc_event;
            const GK_IrEvent *ir_event;
            ir_event = &ir->events[ir_object->event_start + j];
            bc_event = &program->events[program->event_count++];
            bc_event->object_index = i;
            bc_event->name_id = gk_bc_const_add(program, ir_event->name, error);
            bc_event->pc_start = program->instruction_count;
            if (bc_event->name_id < 0)
            {
                return GK_ERROR;
            }
            for (k = 0; k < ir_event->rule_count; ++k)
            {
                int a;
                int arg_base;
                int symbol_id;
                int rule_pc;
                const GK_IrRule *ir_rule;
                GK_BcRuleInfo *bc_rule;
                ir_rule = &ir->rules[ir_event->rule_start + k];
                bc_rule = &program->rules[program->rule_count++];
                bc_rule->event_index = program->event_count - 1;
                bc_rule->pc_start = program->instruction_count;
                arg_base = program->value_count;
                for (a = 0; a < ir_rule->argc; ++a)
                {
                    if (program->value_count >= GK_MAX_INSTRUCTIONS * GK_MAX_ARGS)
                    {
                        gk_error_set(error, 0, 0, "value buffer overflow %s%s", "", "");
                        return GK_ERROR;
                    }
                    if (gk_bc_value_from_ir(program, &ir_rule->args[a], &program->values[program->value_count], error) != GK_OK)
                    {
                        return GK_ERROR;
                    }
                    program->value_count += 1;
                }
                symbol_id = ir_rule->predicate_name ? gk_bc_const_add(program, ir_rule->predicate_name, error) : -1;
                if (ir_rule->predicate_name && symbol_id < 0)
                {
                    return GK_ERROR;
                }
                rule_pc = gk_bc_emit(program, GK_OP_RULE, symbol_id, arg_base, ir_rule->argc, -1, ir_rule->negate, error);
                if (rule_pc < 0)
                {
                    return GK_ERROR;
                }
                for (a = 0; a < ir_rule->action_count; ++a)
                {
                    int argi;
                    int action_arg_base;
                    int opcode;
                    int action_symbol_id;
                    const GK_IrAction *ir_action;
                    ir_action = &ir->actions[ir_rule->action_start + a];
                    action_arg_base = program->value_count;
                    for (argi = 0; argi < ir_action->argc; ++argi)
                    {
                        if (program->value_count >= GK_MAX_INSTRUCTIONS * GK_MAX_ARGS)
                        {
                            gk_error_set(error, 0, 0, "value buffer overflow %s%s", "", "");
                            return GK_ERROR;
                        }
                        if (gk_bc_value_from_ir(program, &ir_action->args[argi], &program->values[program->value_count], error) != GK_OK)
                        {
                            return GK_ERROR;
                        }
                        program->value_count += 1;
                    }
                    opcode = gk_bc_action_opcode(ir_action);
                    action_symbol_id = gk_bc_const_add(program, ir_action->name, error);
                    if (action_symbol_id < 0)
                    {
                        return GK_ERROR;
                    }
                    if (opcode == GK_OP_EMIT && !(ir_action->argc == 1 || ir_action->argc == 2))
                    {
                        gk_error_set(error, 0, 0, "emit expects 1 or 2 args in %s", ir_action->name, "");
                        return GK_ERROR;
                    }
                    if (opcode == GK_OP_HALT && ir_action->argc != 0)
                    {
                        gk_error_set(error, 0, 0, "halt expects no args %s%s", "", "");
                        return GK_ERROR;
                    }
                    if (gk_bc_emit(program, opcode, action_symbol_id, action_arg_base, ir_action->argc, 0, 0, error) < 0)
                    {
                        return GK_ERROR;
                    }
                }
                if (gk_bc_emit(program, GK_OP_END_RULE, -1, 0, 0, 0, 0, error) < 0)
                {
                    return GK_ERROR;
                }
                program->instructions[rule_pc].aux = program->instruction_count;
                bc_rule->pc_end = program->instruction_count;
            }
            if (gk_bc_emit(program, GK_OP_END_EVENT, -1, 0, 0, 0, 0, error) < 0)
            {
                return GK_ERROR;
            }
            bc_event->pc_end = program->instruction_count;
        }
    }
    return GK_OK;
}

static void gk_bc_print_value(const GK_BytecodeProgram *program, const GK_BcValue *value)
{
    switch (value->kind)
    {
        case GK_BC_VALUE_STRING:
            printf("\"%s\"", program->consts[value->string_id].text);
            break;
        case GK_BC_VALUE_IDENT:
            printf("%s", program->consts[value->string_id].text);
            break;
        case GK_BC_VALUE_INT:
            printf("%ld", value->int_value);
            break;
        case GK_BC_VALUE_BOOL:
            printf(value->int_value ? "true" : "false");
            break;
        default:
            printf("none");
            break;
    }
}

void gk_bytecode_print(const GK_BytecodeProgram *program)
{
    int i;
    int j;
    printf("BYTECODE\n");
    for (i = 0; i < program->object_count; ++i)
    {
        const GK_BcObject *object = &program->objects[i];
        printf("[%s %s]\n", program->consts[object->kind_id].text, program->consts[object->name_id].text);
    }
    printf("\nconsts:\n");
    for (i = 0; i < program->const_count; ++i)
    {
        printf("  #%d = %s\n", i, program->consts[i].text);
    }
    printf("\ninstructions:\n");
    for (i = 0; i < program->instruction_count; ++i)
    {
        const GK_BcInstruction *instr = &program->instructions[i];
        printf("  %04d %-10s", i, gk_opcode_name((GK_Opcode)instr->opcode));
        if (instr->symbol_id >= 0)
        {
            printf(" %-20s", program->consts[instr->symbol_id].text);
        }
        else
        {
            printf(" %-20s", "-");
        }
        if (instr->opcode == GK_OP_RULE)
        {
            printf(" -> %d", instr->aux);
        }
        for (j = 0; j < instr->arg_count; ++j)
        {
            printf(" ");
            gk_bc_print_value(program, &program->values[instr->arg_base + j]);
        }
        if (instr->opcode == GK_OP_RULE && instr->flags)
        {
            printf(" [negate]");
        }
        printf("\n");
    }
}

static int gk_write_int(FILE *file, int value)
{
    return fwrite(&value, sizeof(value), 1, file) == 1 ? GK_OK : GK_ERROR;
}

static int gk_read_int(FILE *file, int *value)
{
    return fread(value, sizeof(*value), 1, file) == 1 ? GK_OK : GK_ERROR;
}

int gk_bytecode_save(const GK_BytecodeProgram *program, const char *path, GK_Error *error)
{
    FILE *file;
    int i;
    file = fopen(path, "wb");
    if (!file)
    {
        gk_error_set(error, 0, 0, "could not open output %s%s", path, "");
        return GK_ERROR;
    }
    fwrite(GK_BC_MAGIC, sizeof(char), 6, file);
    gk_write_int(file, program->const_count);
    gk_write_int(file, program->value_count);
    gk_write_int(file, program->property_count);
    gk_write_int(file, program->object_count);
    gk_write_int(file, program->event_count);
    gk_write_int(file, program->rule_count);
    gk_write_int(file, program->instruction_count);
    for (i = 0; i < program->const_count; ++i)
    {
        int len;
        len = (int)strlen(program->consts[i].text);
        gk_write_int(file, len);
        fwrite(program->consts[i].text, sizeof(char), (size_t)len, file);
    }
    fwrite(program->values, sizeof(GK_BcValue), (size_t)program->value_count, file);
    fwrite(program->properties, sizeof(GK_BcProperty), (size_t)program->property_count, file);
    fwrite(program->objects, sizeof(GK_BcObject), (size_t)program->object_count, file);
    fwrite(program->events, sizeof(GK_BcEvent), (size_t)program->event_count, file);
    fwrite(program->rules, sizeof(GK_BcRuleInfo), (size_t)program->rule_count, file);
    fwrite(program->instructions, sizeof(GK_BcInstruction), (size_t)program->instruction_count, file);
    fclose(file);
    return GK_OK;
}

int gk_bytecode_load(GK_BytecodeProgram *program, GK_Arena *arena, const char *path, GK_Error *error)
{
    FILE *file;
    char magic[7];
    int i;
    gk_bytecode_init(program, arena);
    file = fopen(path, "rb");
    if (!file)
    {
        gk_error_set(error, 0, 0, "could not open bytecode %s%s", path, "");
        return GK_ERROR;
    }
    memset(magic, 0, sizeof(magic));
    if (fread(magic, sizeof(char), 6, file) != 6 || strcmp(magic, GK_BC_MAGIC) != 0)
    {
        fclose(file);
        gk_error_set(error, 0, 0, "invalid bytecode file %s%s", path, "");
        return GK_ERROR;
    }
    if (gk_read_int(file, &program->const_count) != GK_OK ||
        gk_read_int(file, &program->value_count) != GK_OK ||
        gk_read_int(file, &program->property_count) != GK_OK ||
        gk_read_int(file, &program->object_count) != GK_OK ||
        gk_read_int(file, &program->event_count) != GK_OK ||
        gk_read_int(file, &program->rule_count) != GK_OK ||
        gk_read_int(file, &program->instruction_count) != GK_OK)
    {
        fclose(file);
        gk_error_set(error, 0, 0, "truncated bytecode header %s%s", path, "");
        return GK_ERROR;
    }
    for (i = 0; i < program->const_count; ++i)
    {
        int len;
        char *copy;
        if (gk_read_int(file, &len) != GK_OK)
        {
            fclose(file);
            return GK_ERROR;
        }
        copy = (char *)gk_arena_alloc(arena, (size_t)len + 1, 1);
        if (!copy)
        {
            fclose(file);
            gk_error_set(error, 0, 0, "arena exhausted while loading %s%s", path, "");
            return GK_ERROR;
        }
        if (fread(copy, sizeof(char), (size_t)len, file) != (size_t)len)
        {
            fclose(file);
            gk_error_set(error, 0, 0, "truncated constant pool %s%s", path, "");
            return GK_ERROR;
        }
        copy[len] = '\0';
        program->consts[i].text = copy;
    }
    if (fread(program->values, sizeof(GK_BcValue), (size_t)program->value_count, file) != (size_t)program->value_count ||
        fread(program->properties, sizeof(GK_BcProperty), (size_t)program->property_count, file) != (size_t)program->property_count ||
        fread(program->objects, sizeof(GK_BcObject), (size_t)program->object_count, file) != (size_t)program->object_count ||
        fread(program->events, sizeof(GK_BcEvent), (size_t)program->event_count, file) != (size_t)program->event_count ||
        fread(program->rules, sizeof(GK_BcRuleInfo), (size_t)program->rule_count, file) != (size_t)program->rule_count ||
        fread(program->instructions, sizeof(GK_BcInstruction), (size_t)program->instruction_count, file) != (size_t)program->instruction_count)
    {
        fclose(file);
        gk_error_set(error, 0, 0, "truncated bytecode payload %s%s", path, "");
        return GK_ERROR;
    }
    fclose(file);
    return GK_OK;
}
