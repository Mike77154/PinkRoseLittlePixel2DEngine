#include "atln/atln_ast.h"

ATLN_AstStmt *atln_ast_stmt_new(ATLN_Arena *arena, ATLN_AstStmtKind kind, int line, int column)
{
    ATLN_AstStmt *stmt;
    stmt = (ATLN_AstStmt *) atln_arena_alloc_zero(arena, sizeof(ATLN_AstStmt), sizeof(void *));
    if (stmt == 0) {
        return 0;
    }
    stmt->kind = kind;
    stmt->line = line;
    stmt->column = column;
    stmt->next = 0;
    return stmt;
}

ATLN_AstProp *atln_ast_prop_new(ATLN_Arena *arena, int property_symbol, ATLN_Value value)
{
    ATLN_AstProp *prop;
    prop = (ATLN_AstProp *) atln_arena_alloc_zero(arena, sizeof(ATLN_AstProp), sizeof(void *));
    if (prop == 0) {
        return 0;
    }
    prop->property_symbol = property_symbol;
    prop->value = value;
    prop->knot_count = 0;
    prop->circular_mode = 0;
    prop->circles = atln_value_none();
    prop->next = 0;
    return prop;
}

ATLN_AstBranch *atln_ast_branch_new(ATLN_Arena *arena, int line, int column)
{
    ATLN_AstBranch *branch;
    branch = (ATLN_AstBranch *) atln_arena_alloc_zero(arena, sizeof(ATLN_AstBranch), sizeof(void *));
    if (branch == 0) {
        return 0;
    }
    branch->weight = atln_value_fixed(ATLN_FIXED_ONE, atln_span_make("1.0", 3), line, column);
    branch->next = 0;
    branch->line = line;
    branch->column = column;
    return branch;
}

ATLN_AstNameList *atln_ast_name_new(ATLN_Arena *arena, int symbol_id)
{
    ATLN_AstNameList *name;
    name = (ATLN_AstNameList *) atln_arena_alloc_zero(arena, sizeof(ATLN_AstNameList), sizeof(void *));
    if (name == 0) {
        return 0;
    }
    name->symbol_id = symbol_id;
    name->next = 0;
    return name;
}

ATLN_AstUnit *atln_ast_unit_new(ATLN_Arena *arena, ATLN_AstUnitKind kind, int line, int column)
{
    ATLN_AstUnit *unit;
    unit = (ATLN_AstUnit *) atln_arena_alloc_zero(arena, sizeof(ATLN_AstUnit), sizeof(void *));
    if (unit == 0) {
        return 0;
    }
    unit->kind = kind;
    unit->name_symbol = -1;
    unit->name_text = atln_span_make(0, 0);
    unit->params_text = atln_span_make(0, 0);
    unit->next = 0;
    unit->line = line;
    unit->column = column;
    return unit;
}

void atln_ast_block_append(ATLN_AstBlock *block, ATLN_AstStmt *stmt)
{
    if (block == 0 || stmt == 0) {
        return;
    }
    stmt->next = 0;
    if (block->last == 0) {
        block->first = stmt;
        block->last = stmt;
    } else {
        block->last->next = stmt;
        block->last = stmt;
    }
    block->stmt_count = block->stmt_count + 1;
}

void atln_ast_prop_append(ATLN_AstStmt *stmt, ATLN_AstProp *prop)
{
    if (stmt == 0 || prop == 0) {
        return;
    }
    prop->next = 0;
    if (stmt->as.prop.last == 0) {
        stmt->as.prop.first = prop;
        stmt->as.prop.last = prop;
    } else {
        stmt->as.prop.last->next = prop;
        stmt->as.prop.last = prop;
    }
    stmt->as.prop.count = stmt->as.prop.count + 1;
}

void atln_ast_interp_prop_append(ATLN_AstStmt *stmt, ATLN_AstProp *prop)
{
    if (stmt == 0 || prop == 0) {
        return;
    }
    prop->next = 0;
    if (stmt->as.interp_stmt.last_prop == 0) {
        stmt->as.interp_stmt.first_prop = prop;
        stmt->as.interp_stmt.last_prop = prop;
    } else {
        stmt->as.interp_stmt.last_prop->next = prop;
        stmt->as.interp_stmt.last_prop = prop;
    }
    stmt->as.interp_stmt.prop_count = stmt->as.interp_stmt.prop_count + 1;
}

void atln_ast_branch_append(ATLN_AstStmt *stmt, ATLN_AstBranch *branch)
{
    if (stmt == 0 || branch == 0) {
        return;
    }
    branch->next = 0;
    if (stmt->as.branch_stmt.last == 0) {
        stmt->as.branch_stmt.first = branch;
        stmt->as.branch_stmt.last = branch;
    } else {
        stmt->as.branch_stmt.last->next = branch;
        stmt->as.branch_stmt.last = branch;
    }
    stmt->as.branch_stmt.count = stmt->as.branch_stmt.count + 1;
}

void atln_ast_program_append(ATLN_AstProgram *program, ATLN_AstUnit *unit)
{
    if (program == 0 || unit == 0) {
        return;
    }
    unit->next = 0;
    if (program->last == 0) {
        program->first = unit;
        program->last = unit;
    } else {
        program->last->next = unit;
        program->last = unit;
    }
    program->unit_count = program->unit_count + 1;
}
