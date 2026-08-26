#include "atln/atln_build.h"

void atln_build_config_default(ATLN_BuildConfig *config)
{
    if (config == 0) {
        return;
    }
    config->keep_ir = ATLN_TRUE;
    config->strict_renpy = ATLN_FALSE;
    config->extensions = 0;
    config->max_values = ATLN_DEFAULT_MAX_VALUES;
    config->max_props = ATLN_DEFAULT_MAX_PROPS;
    config->max_choices = ATLN_DEFAULT_MAX_CHOICES;
    config->max_choice_entries = ATLN_DEFAULT_MAX_CHOICE_ENTRIES;
    config->max_handlers = ATLN_DEFAULT_MAX_HANDLERS;
    config->max_transforms = ATLN_DEFAULT_MAX_TRANSFORMS;
    config->max_ir = ATLN_DEFAULT_MAX_IR;
    config->max_code = ATLN_DEFAULT_MAX_CODE;
}

static int atln_resolve_label_pc(const ATLN_IrProgram *ir, int label_id)
{
    int i;
    int pc;
    i = 0;
    pc = 0;
    while (i < ir->count) {
        if (ir->code[i].op == ATLN_IR_LABEL) {
            if (ir->code[i].a == label_id) {
                return pc;
            }
        } else {
            pc = pc + 1;
        }
        i = i + 1;
    }
    return -1;
}

static ATLN_Result atln_patch_program_labels(ATLN_Program *program, ATLN_Diagnostic *diag)
{
    int i;
    int pc;
    i = 0;
    while (i < program->transform_count) {
        pc = atln_resolve_label_pc(&program->ir, program->transforms[i].entry_pc);
        if (pc < 0) {
            atln_diag_set(diag, ATLN_ERR_COMPILE, 0, 0, "unresolved transform entry label");
            return ATLN_ERR_COMPILE;
        }
        program->transforms[i].entry_pc = pc;
        i = i + 1;
    }
    i = 0;
    while (i < program->handler_count) {
        pc = atln_resolve_label_pc(&program->ir, program->handlers[i].entry_pc);
        if (pc < 0) {
            atln_diag_set(diag, ATLN_ERR_COMPILE, 0, 0, "unresolved event handler label");
            return ATLN_ERR_COMPILE;
        }
        program->handlers[i].entry_pc = pc;
        i = i + 1;
    }
    i = 0;
    while (i < program->choice_entry_count) {
        pc = atln_resolve_label_pc(&program->ir, program->choice_entries[i].target_pc);
        if (pc < 0) {
            atln_diag_set(diag, ATLN_ERR_COMPILE, 0, 0, "unresolved choice target label");
            return ATLN_ERR_COMPILE;
        }
        program->choice_entries[i].target_pc = pc;
        i = i + 1;
    }
    return ATLN_OK;
}

static char *atln_copy_source(ATLN_Arena *arena, const char *source, int source_length)
{
    char *copy;
    int i;
    copy = (char *) atln_arena_alloc(arena, (size_t) source_length + 1U, 1U);
    if (copy == 0) {
        return 0;
    }
    i = 0;
    while (i < source_length) {
        copy[i] = source[i];
        i = i + 1;
    }
    copy[source_length] = '\0';
    return copy;
}

ATLN_Result atln_build_program(ATLN_Arena *arena, const char *source, int source_length, const ATLN_BuildConfig *config, ATLN_Program *out_program, ATLN_Diagnostic *out_diag)
{
    ATLN_BuildConfig defaults;
    const ATLN_BuildConfig *cfg;
    ATLN_Registry registry;
    ATLN_SemanticOptions sem_opts;
    ATLN_TranspileOptions tp_opts;
    ATLN_Parser parser;
    ATLN_AstProgram ast;
    ATLN_Result r;
    int max_values;
    int max_props;
    int max_choices;
    int max_choice_entries;
    int max_handlers;
    int max_transforms;
    int max_ir;
    int max_code;
    if (arena == 0 || source == 0 || source_length < 0 || out_program == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    atln_diag_clear(out_diag);
    if (config == 0) {
        atln_build_config_default(&defaults);
        cfg = &defaults;
    } else {
        cfg = config;
    }
    out_program->source_copy = 0;
    out_program->source_length = 0;
    out_program->values = 0;
    out_program->value_count = 0;
    out_program->value_capacity = 0;
    out_program->props = 0;
    out_program->prop_count = 0;
    out_program->prop_capacity = 0;
    out_program->choice_entries = 0;
    out_program->choice_entry_count = 0;
    out_program->choice_entry_capacity = 0;
    out_program->choice_sets = 0;
    out_program->choice_set_count = 0;
    out_program->choice_set_capacity = 0;
    out_program->handlers = 0;
    out_program->handler_count = 0;
    out_program->handler_capacity = 0;
    out_program->transforms = 0;
    out_program->transform_count = 0;
    out_program->transform_capacity = 0;
    out_program->join_slots_required = 0;
    out_program->loop_slots_required = 0;
    atln_symtab_init(&out_program->symtab);
    out_program->source_copy = atln_copy_source(arena, source, source_length);
    if (out_program->source_copy == 0) {
        atln_diag_set(out_diag, ATLN_ERR_OOM, 0, 0, "source copy allocation failed");
        return ATLN_ERR_OOM;
    }
    out_program->source_length = source_length;
    max_values = cfg->max_values;
    max_props = cfg->max_props;
    max_choices = cfg->max_choices;
    max_choice_entries = cfg->max_choice_entries;
    max_handlers = cfg->max_handlers;
    max_transforms = cfg->max_transforms;
    max_ir = cfg->max_ir;
    max_code = cfg->max_code;
    r = atln_program_init_storage(out_program, arena, max_values, max_props, max_choices, max_choice_entries, max_handlers, max_transforms, max_ir, max_code);
    if (r != ATLN_OK) {
        atln_diag_set(out_diag, r, 0, 0, "program storage allocation failed");
        return r;
    }
    atln_registry_init(&registry);
    atln_registry_set_strict_renpy(&registry, cfg->strict_renpy);
    atln_registry_set_extensions(&registry, cfg->extensions);
    atln_parser_init(&parser, arena, &out_program->symtab, &registry, out_program->source_copy, out_program->source_length, out_diag);
    r = atln_parse_program(&parser, &ast);
    if (r != ATLN_OK) {
        return r;
    }
    atln_semantic_options_default(&sem_opts);
    sem_opts.strict_renpy_properties = cfg->strict_renpy;
    sem_opts.allow_extensions = cfg->extensions != 0 ? ATLN_TRUE : ATLN_FALSE;
    r = atln_semantics_check(&ast, &out_program->symtab, &registry, &sem_opts, out_diag);
    if (r != ATLN_OK) {
        return r;
    }
    atln_transpile_options_default(&tp_opts);
    tp_opts.keep_ir = cfg->keep_ir;
    r = atln_transpile_ast_to_ir(&ast, out_program, &tp_opts, out_diag);
    if (r != ATLN_OK) {
        return r;
    }
    r = atln_bytecode_from_ir(&out_program->ir, &out_program->bc, out_diag);
    if (r != ATLN_OK) {
        return r;
    }
    r = atln_patch_program_labels(out_program, out_diag);
    if (r != ATLN_OK) {
        return r;
    }
    return ATLN_OK;
}
