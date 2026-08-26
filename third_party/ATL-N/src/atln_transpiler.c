#include "atln/atln_transpiler.h"

typedef struct ATLN_Transpiler {
    ATLN_Program *program;
    ATLN_Diagnostic *diag;
    int next_label;
    int next_join;
    int next_loop;
    int current_transform_index;
} ATLN_Transpiler;

void atln_transpile_options_default(ATLN_TranspileOptions *options)
{
    if (options == 0) {
        return;
    }
    options->keep_ir = ATLN_TRUE;
}

static int atln_tp_new_label(ATLN_Transpiler *tp)
{
    int id;
    id = tp->next_label;
    tp->next_label = tp->next_label + 1;
    return id;
}

static ATLN_Result atln_tp_emit(ATLN_Transpiler *tp, ATLN_IrOp op, int a, int b, int c, int d, int line)
{
    ATLN_Result r;
    r = atln_ir_emit(&tp->program->ir, op, a, b, c, d, line);
    if (r != ATLN_OK) {
        atln_diag_set(tp->diag, r, line, 0, "IR capacity exceeded");
    }
    return r;
}

static ATLN_Result atln_tp_add_value(ATLN_Transpiler *tp, ATLN_Value value, int *out_index)
{
    ATLN_Result r;
    r = atln_program_add_value(tp->program, value, out_index);
    if (r != ATLN_OK) {
        atln_diag_set(tp->diag, r, value.line, value.column, "value table capacity exceeded");
    }
    return r;
}

static ATLN_Result atln_tp_add_prop_from_ast(ATLN_Transpiler *tp, const ATLN_AstProp *ast_prop, int *out_index)
{
    ATLN_PropAssign prop;
    ATLN_Result r;
    int value_index;
    int first_knot;
    int knot_index;
    int i;
    int circles_index;
    r = atln_tp_add_value(tp, ast_prop->value, &value_index);
    if (r != ATLN_OK) {
        return r;
    }
    first_knot = -1;
    i = 0;
    while (i < ast_prop->knot_count) {
        r = atln_tp_add_value(tp, ast_prop->knots[i], &knot_index);
        if (r != ATLN_OK) {
            return r;
        }
        if (i == 0) {
            first_knot = knot_index;
        }
        i = i + 1;
    }
    circles_index = -1;
    if (ast_prop->circles.kind != ATLN_VALUE_NONE) {
        r = atln_tp_add_value(tp, ast_prop->circles, &circles_index);
        if (r != ATLN_OK) {
            return r;
        }
    }
    prop.property_symbol = ast_prop->property_symbol;
    prop.value_index = value_index;
    prop.first_knot_value = first_knot;
    prop.knot_count = ast_prop->knot_count;
    prop.circular_mode = ast_prop->circular_mode;
    prop.circles_value_index = circles_index;
    r = atln_program_add_prop(tp->program, prop, out_index);
    if (r != ATLN_OK) {
        atln_diag_set(tp->diag, r, ast_prop->value.line, ast_prop->value.column, "property table capacity exceeded");
    }
    return r;
}

static ATLN_Result atln_tp_add_prop_list(ATLN_Transpiler *tp, const ATLN_AstProp *first, int *out_first_index, int *out_count)
{
    const ATLN_AstProp *it;
    int index;
    int first_index;
    int count;
    ATLN_Result r;
    it = first;
    first_index = -1;
    count = 0;
    while (it != 0) {
        r = atln_tp_add_prop_from_ast(tp, it, &index);
        if (r != ATLN_OK) {
            return r;
        }
        if (count == 0) {
            first_index = index;
        }
        count = count + 1;
        it = it->next;
    }
    *out_first_index = first_index;
    *out_count = count;
    return ATLN_OK;
}

static ATLN_Result atln_tp_compile_block(ATLN_Transpiler *tp, const ATLN_AstBlock *block);
static ATLN_Result atln_tp_compile_stmt(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt, int repeat_target_label);

static ATLN_Result atln_tp_compile_block(ATLN_Transpiler *tp, const ATLN_AstBlock *block)
{
    const ATLN_AstStmt *stmt;
    int body_label;
    ATLN_Result r;
    body_label = atln_tp_new_label(tp);
    r = atln_tp_emit(tp, ATLN_IR_PUSH_FRAME, 0, 0, 0, 0, block->first != 0 ? block->first->line : 0);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_LABEL, body_label, 0, 0, 0, block->first != 0 ? block->first->line : 0);
    if (r != ATLN_OK) return r;
    stmt = block->first;
    while (stmt != 0) {
        r = atln_tp_compile_stmt(tp, stmt, body_label);
        if (r != ATLN_OK) {
            return r;
        }
        stmt = stmt->next;
    }
    return atln_tp_emit(tp, ATLN_IR_POP_FRAME, 0, 0, 0, 0, block->last != 0 ? block->last->line : 0);
}

static ATLN_Result atln_tp_compile_parallel(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt)
{
    const ATLN_AstBranch *branch;
    int labels[256];
    int branch_count;
    int i;
    int join_id;
    int after_label;
    ATLN_Result r;
    branch_count = stmt->as.branch_stmt.count;
    if (branch_count <= 0 || branch_count > 256) {
        atln_diag_set(tp->diag, ATLN_ERR_COMPILE, stmt->line, stmt->column, "parallel branch count out of supported range");
        return ATLN_ERR_COMPILE;
    }
    join_id = tp->next_join;
    tp->next_join = tp->next_join + 1;
    if (tp->next_join > tp->program->join_slots_required) {
        tp->program->join_slots_required = tp->next_join;
    }
    after_label = atln_tp_new_label(tp);
    i = 0;
    branch = stmt->as.branch_stmt.first;
    while (branch != 0) {
        labels[i] = atln_tp_new_label(tp);
        i = i + 1;
        branch = branch->next;
    }
    r = atln_tp_emit(tp, ATLN_IR_JOIN_INIT, join_id, branch_count, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    i = 0;
    while (i < branch_count) {
        r = atln_tp_emit(tp, ATLN_IR_FORK, labels[i], join_id, 0, 0, stmt->line);
        if (r != ATLN_OK) return r;
        i = i + 1;
    }
    r = atln_tp_emit(tp, ATLN_IR_WAIT_JOIN, join_id, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_JUMP, after_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    i = 0;
    branch = stmt->as.branch_stmt.first;
    while (branch != 0) {
        r = atln_tp_emit(tp, ATLN_IR_LABEL, labels[i], 0, 0, 0, branch->line);
        if (r != ATLN_OK) return r;
        r = atln_tp_compile_block(tp, &branch->block);
        if (r != ATLN_OK) return r;
        r = atln_tp_emit(tp, ATLN_IR_ARRIVE, join_id, 0, 0, 0, branch->line);
        if (r != ATLN_OK) return r;
        r = atln_tp_emit(tp, ATLN_IR_END_THREAD, 0, 0, 0, 0, branch->line);
        if (r != ATLN_OK) return r;
        i = i + 1;
        branch = branch->next;
    }
    return atln_tp_emit(tp, ATLN_IR_LABEL, after_label, 0, 0, 0, stmt->line);
}

static ATLN_Result atln_tp_compile_choice(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt)
{
    const ATLN_AstBranch *branch;
    int labels[256];
    int branch_count;
    int i;
    int first_entry;
    int entry_index;
    int set_index;
    int after_label;
    int weight_index;
    ATLN_ChoiceEntry entry;
    ATLN_ChoiceSet set;
    ATLN_Result r;
    branch_count = stmt->as.branch_stmt.count;
    if (branch_count <= 0 || branch_count > 256) {
        atln_diag_set(tp->diag, ATLN_ERR_COMPILE, stmt->line, stmt->column, "choice branch count out of supported range");
        return ATLN_ERR_COMPILE;
    }
    after_label = atln_tp_new_label(tp);
    i = 0;
    branch = stmt->as.branch_stmt.first;
    while (branch != 0) {
        labels[i] = atln_tp_new_label(tp);
        i = i + 1;
        branch = branch->next;
    }
    first_entry = tp->program->choice_entry_count;
    i = 0;
    branch = stmt->as.branch_stmt.first;
    while (branch != 0) {
        r = atln_tp_add_value(tp, branch->weight, &weight_index);
        if (r != ATLN_OK) return r;
        entry.weight_value_index = weight_index;
        entry.target_pc = labels[i];
        r = atln_program_add_choice_entry(tp->program, entry, &entry_index);
        if (r != ATLN_OK) {
            atln_diag_set(tp->diag, r, branch->line, branch->column, "choice entry capacity exceeded");
            return r;
        }
        i = i + 1;
        branch = branch->next;
    }
    set.first_entry = first_entry;
    set.count = branch_count;
    r = atln_program_add_choice_set(tp->program, set, &set_index);
    if (r != ATLN_OK) {
        atln_diag_set(tp->diag, r, stmt->line, stmt->column, "choice set capacity exceeded");
        return r;
    }
    r = atln_tp_emit(tp, ATLN_IR_CHOICE, set_index, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    i = 0;
    branch = stmt->as.branch_stmt.first;
    while (branch != 0) {
        r = atln_tp_emit(tp, ATLN_IR_LABEL, labels[i], 0, 0, 0, branch->line);
        if (r != ATLN_OK) return r;
        r = atln_tp_compile_block(tp, &branch->block);
        if (r != ATLN_OK) return r;
        r = atln_tp_emit(tp, ATLN_IR_JUMP, after_label, 0, 0, 0, branch->line);
        if (r != ATLN_OK) return r;
        i = i + 1;
        branch = branch->next;
    }
    return atln_tp_emit(tp, ATLN_IR_LABEL, after_label, 0, 0, 0, stmt->line);
}

static ATLN_Result atln_tp_compile_on(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt)
{
    int wait_label;
    int handler_label;
    int handler_index;
    ATLN_Result r;
    const ATLN_AstNameList *event_name;
    ATLN_EventHandler handler;
    wait_label = atln_tp_new_label(tp);
    handler_label = atln_tp_new_label(tp);
    r = atln_tp_emit(tp, ATLN_IR_LABEL, wait_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_WAIT_EVENT, 0, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_JUMP, wait_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    event_name = stmt->as.on_stmt.events;
    while (event_name != 0) {
        handler.event_symbol = event_name->symbol_id;
        handler.entry_pc = handler_label;
        r = atln_program_add_handler(tp->program, handler, &handler_index);
        if (r != ATLN_OK) {
            atln_diag_set(tp->diag, r, stmt->line, stmt->column, "event handler capacity exceeded");
            return r;
        }
        (void) handler_index;
        event_name = event_name->next;
    }
    r = atln_tp_emit(tp, ATLN_IR_LABEL, handler_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_compile_block(tp, &stmt->as.on_stmt.block);
    if (r != ATLN_OK) return r;
    return atln_tp_emit(tp, ATLN_IR_JUMP, wait_label, 0, 0, 0, stmt->line);
}

static ATLN_Result atln_tp_compile_contains_block(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt)
{
    int child_label;
    int after_label;
    ATLN_Result r;
    child_label = atln_tp_new_label(tp);
    after_label = atln_tp_new_label(tp);
    r = atln_tp_emit(tp, ATLN_IR_CONTAINS_BLOCK, child_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_JUMP, after_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_LABEL, child_label, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    r = atln_tp_compile_block(tp, &stmt->as.contains_block_stmt.block);
    if (r != ATLN_OK) return r;
    r = atln_tp_emit(tp, ATLN_IR_END, 0, 0, 0, 0, stmt->line);
    if (r != ATLN_OK) return r;
    return atln_tp_emit(tp, ATLN_IR_LABEL, after_label, 0, 0, 0, stmt->line);
}

static ATLN_Result atln_tp_compile_stmt(ATLN_Transpiler *tp, const ATLN_AstStmt *stmt, int repeat_target_label)
{
    ATLN_Result r;
    int value_index;
    int prop_index;
    int first_prop;
    int prop_count;
    int transition_index;
    int loop_slot;
    const ATLN_AstProp *prop;
    switch (stmt->kind) {
    case ATLN_AST_STMT_PASS:
        return atln_tp_emit(tp, ATLN_IR_NOP, 0, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_ANIMATION:
        return atln_tp_emit(tp, ATLN_IR_SET_TIMEBASE_AT, 0, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_PAUSE:
        r = atln_tp_add_value(tp, stmt->as.pause_stmt.duration, &value_index);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_PAUSE, value_index, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_PROP:
        prop = stmt->as.prop.first;
        while (prop != 0) {
            r = atln_tp_add_prop_from_ast(tp, prop, &prop_index);
            if (r != ATLN_OK) return r;
            r = atln_tp_emit(tp, ATLN_IR_SET_PROP, prop_index, 0, 0, 0, stmt->line);
            if (r != ATLN_OK) return r;
            prop = prop->next;
        }
        return ATLN_OK;
    case ATLN_AST_STMT_REPEAT:
        value_index = -1;
        if (stmt->as.repeat_stmt.has_count) {
            r = atln_tp_add_value(tp, stmt->as.repeat_stmt.count, &value_index);
            if (r != ATLN_OK) return r;
        }
        loop_slot = tp->next_loop;
        tp->next_loop = tp->next_loop + 1;
        if (tp->next_loop > tp->program->loop_slots_required) {
            tp->program->loop_slots_required = tp->next_loop;
        }
        return atln_tp_emit(tp, ATLN_IR_REPEAT, repeat_target_label, value_index, loop_slot, 0, stmt->line);
    case ATLN_AST_STMT_BLOCK:
        return atln_tp_compile_block(tp, &stmt->as.block_stmt.block);
    case ATLN_AST_STMT_PARALLEL:
        return atln_tp_compile_parallel(tp, stmt);
    case ATLN_AST_STMT_CHOICE:
        return atln_tp_compile_choice(tp, stmt);
    case ATLN_AST_STMT_ON:
        return atln_tp_compile_on(tp, stmt);
    case ATLN_AST_STMT_DISPLAYABLE:
        r = atln_tp_add_value(tp, stmt->as.displayable_stmt.child, &value_index);
        if (r != ATLN_OK) return r;
        transition_index = -1;
        if (stmt->as.displayable_stmt.has_transition) {
            r = atln_tp_add_value(tp, stmt->as.displayable_stmt.transition, &transition_index);
            if (r != ATLN_OK) return r;
        }
        return atln_tp_emit(tp, ATLN_IR_SET_CHILD, value_index, transition_index, 0, 0, stmt->line);
    case ATLN_AST_STMT_CONTAINS_INLINE:
        r = atln_tp_add_value(tp, stmt->as.contains_inline_stmt.child, &value_index);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_SET_CHILD, value_index, -1, 1, 0, stmt->line);
    case ATLN_AST_STMT_CONTAINS_BLOCK:
        return atln_tp_compile_contains_block(tp, stmt);
    case ATLN_AST_STMT_TRANSFORM_EXPR:
        r = atln_tp_add_value(tp, stmt->as.transform_expr_stmt.transform, &value_index);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_TRANSFORM_EXPR, value_index, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_FUNCTION:
        r = atln_tp_add_value(tp, stmt->as.function_stmt.function, &value_index);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_CALL_FUNCTION, value_index, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_TIME:
        r = atln_tp_add_value(tp, stmt->as.time_stmt.value, &value_index);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_TIME_GATE, value_index, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_EVENT:
        return atln_tp_emit(tp, ATLN_IR_EMIT_EVENT, stmt->as.event_stmt.event_symbol, 0, 0, 0, stmt->line);
    case ATLN_AST_STMT_INTERP:
        r = atln_tp_add_value(tp, stmt->as.interp_stmt.warper, &value_index);
        if (r != ATLN_OK) return r;
        r = atln_tp_add_value(tp, stmt->as.interp_stmt.duration, &transition_index);
        if (r != ATLN_OK) return r;
        r = atln_tp_add_prop_list(tp, stmt->as.interp_stmt.first_prop, &first_prop, &prop_count);
        if (r != ATLN_OK) return r;
        return atln_tp_emit(tp, ATLN_IR_INTERP_BEGIN, value_index, transition_index, first_prop, prop_count, stmt->line);
    default:
        atln_diag_set(tp->diag, ATLN_ERR_COMPILE, stmt->line, stmt->column, "unsupported AST statement");
        return ATLN_ERR_COMPILE;
    }
}

ATLN_Result atln_transpile_ast_to_ir(const ATLN_AstProgram *ast, ATLN_Program *program, const ATLN_TranspileOptions *options, ATLN_Diagnostic *diag)
{
    ATLN_Transpiler tp;
    const ATLN_AstUnit *unit;
    ATLN_TransformInfo transform;
    int transform_index;
    int entry_label;
    int handler_first;
    ATLN_Result r;
    (void) options;
    if (ast == 0 || program == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    tp.program = program;
    tp.diag = diag;
    tp.next_label = 1;
    tp.next_join = 0;
    tp.next_loop = 0;
    tp.current_transform_index = -1;
    unit = ast->first;
    while (unit != 0) {
        entry_label = atln_tp_new_label(&tp);
        handler_first = program->handler_count;
        transform.name_symbol = unit->name_symbol;
        transform.entry_pc = entry_label;
        transform.handler_first = handler_first;
        transform.handler_count = 0;
        transform.unit_kind = unit->kind;
        r = atln_program_add_transform(program, transform, &transform_index);
        if (r != ATLN_OK) {
            atln_diag_set(diag, r, unit->line, unit->column, "transform table capacity exceeded");
            return r;
        }
        tp.current_transform_index = transform_index;
        r = atln_tp_emit(&tp, ATLN_IR_LABEL, entry_label, 0, 0, 0, unit->line);
        if (r != ATLN_OK) return r;
        r = atln_tp_compile_block(&tp, &unit->block);
        if (r != ATLN_OK) return r;
        r = atln_tp_emit(&tp, ATLN_IR_END, 0, 0, 0, 0, unit->line);
        if (r != ATLN_OK) return r;
        program->transforms[transform_index].handler_count = program->handler_count - handler_first;
        unit = unit->next;
    }
    return ATLN_OK;
}
