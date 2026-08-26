#include "atln/atln_semantics.h"

void atln_semantic_options_default(ATLN_SemanticOptions *options)
{
    if (options == 0) {
        return;
    }
    options->strict_renpy_properties = ATLN_FALSE;
    options->allow_extensions = ATLN_TRUE;
}

static ATLN_Result atln_semantic_check_props(const ATLN_AstProp *prop, const ATLN_Symtab *symtab, const ATLN_Registry *registry, const ATLN_SemanticOptions *options, ATLN_Diagnostic *diag, int line, int column)
{
    ATLN_Span name;
    const ATLN_AstProp *it;
    it = prop;
    while (it != 0) {
        name = atln_symtab_name(symtab, it->property_symbol);
        if (options != 0 && options->strict_renpy_properties) {
            if (atln_registry_is_property(registry, name) == ATLN_FALSE) {
                atln_diag_set(diag, ATLN_ERR_SEMANTIC, line, column, "unknown transform property in strict Ren'Py mode");
                return ATLN_ERR_SEMANTIC;
            }
        }
        it = it->next;
    }
    return ATLN_OK;
}

static ATLN_Result atln_semantic_check_block(const ATLN_AstBlock *block, const ATLN_Symtab *symtab, const ATLN_Registry *registry, const ATLN_SemanticOptions *options, ATLN_Diagnostic *diag)
{
    const ATLN_AstStmt *stmt;
    ATLN_Bool seen_non_animation;
    ATLN_Fixed last_time;
    ATLN_Bool has_last_time;
    ATLN_Result r;
    const ATLN_AstBranch *branch;
    stmt = block->first;
    seen_non_animation = ATLN_FALSE;
    last_time = 0;
    has_last_time = ATLN_FALSE;
    while (stmt != 0) {
        if (stmt->kind != ATLN_AST_STMT_ANIMATION) {
            seen_non_animation = ATLN_TRUE;
        } else if (seen_non_animation) {
            atln_diag_set(diag, ATLN_ERR_SEMANTIC, stmt->line, stmt->column, "animation must be the first statement in its ATL block");
            return ATLN_ERR_SEMANTIC;
        }
        if (stmt->kind == ATLN_AST_STMT_REPEAT && stmt->next != 0) {
            atln_diag_set(diag, ATLN_ERR_SEMANTIC, stmt->line, stmt->column, "repeat must be the last statement in its ATL block");
            return ATLN_ERR_SEMANTIC;
        }
        if (stmt->kind == ATLN_AST_STMT_TIME) {
            if (stmt->as.time_stmt.value.kind == ATLN_VALUE_FIXED || stmt->as.time_stmt.value.kind == ATLN_VALUE_INT) {
                if (has_last_time && stmt->as.time_stmt.value.fixed_value <= last_time) {
                    atln_diag_set(diag, ATLN_ERR_SEMANTIC, stmt->line, stmt->column, "time statements must strictly increase inside one block");
                    return ATLN_ERR_SEMANTIC;
                }
                last_time = stmt->as.time_stmt.value.fixed_value;
                has_last_time = ATLN_TRUE;
            }
        }
        if (stmt->kind == ATLN_AST_STMT_PROP) {
            r = atln_semantic_check_props(stmt->as.prop.first, symtab, registry, options, diag, stmt->line, stmt->column);
            if (r != ATLN_OK) return r;
        } else if (stmt->kind == ATLN_AST_STMT_INTERP) {
            if (stmt->as.interp_stmt.prop_count <= 0) {
                atln_diag_set(diag, ATLN_ERR_SEMANTIC, stmt->line, stmt->column, "interpolation needs at least one property");
                return ATLN_ERR_SEMANTIC;
            }
            r = atln_semantic_check_props(stmt->as.interp_stmt.first_prop, symtab, registry, options, diag, stmt->line, stmt->column);
            if (r != ATLN_OK) return r;
        } else if (stmt->kind == ATLN_AST_STMT_BLOCK) {
            r = atln_semantic_check_block(&stmt->as.block_stmt.block, symtab, registry, options, diag);
            if (r != ATLN_OK) return r;
        } else if (stmt->kind == ATLN_AST_STMT_CONTAINS_BLOCK) {
            r = atln_semantic_check_block(&stmt->as.contains_block_stmt.block, symtab, registry, options, diag);
            if (r != ATLN_OK) return r;
        } else if (stmt->kind == ATLN_AST_STMT_ON) {
            r = atln_semantic_check_block(&stmt->as.on_stmt.block, symtab, registry, options, diag);
            if (r != ATLN_OK) return r;
        } else if (stmt->kind == ATLN_AST_STMT_PARALLEL || stmt->kind == ATLN_AST_STMT_CHOICE) {
            if (stmt->as.branch_stmt.count <= 0) {
                atln_diag_set(diag, ATLN_ERR_SEMANTIC, stmt->line, stmt->column, "branching statement needs at least one branch");
                return ATLN_ERR_SEMANTIC;
            }
            branch = stmt->as.branch_stmt.first;
            while (branch != 0) {
                r = atln_semantic_check_block(&branch->block, symtab, registry, options, diag);
                if (r != ATLN_OK) return r;
                branch = branch->next;
            }
        }
        stmt = stmt->next;
    }
    return ATLN_OK;
}

ATLN_Result atln_semantics_check(const ATLN_AstProgram *program, const ATLN_Symtab *symtab, const ATLN_Registry *registry, const ATLN_SemanticOptions *options, ATLN_Diagnostic *diag)
{
    const ATLN_AstUnit *unit;
    const ATLN_AstUnit *other;
    ATLN_Result r;
    ATLN_SemanticOptions defaults;
    const ATLN_SemanticOptions *opts;
    if (program == 0 || symtab == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (options == 0) {
        atln_semantic_options_default(&defaults);
        opts = &defaults;
    } else {
        opts = options;
    }
    unit = program->first;
    while (unit != 0) {
        other = unit->next;
        while (other != 0) {
            if (unit->name_symbol == other->name_symbol && unit->kind == other->kind) {
                atln_diag_set(diag, ATLN_ERR_SEMANTIC, other->line, other->column, "duplicate ATL unit name");
                return ATLN_ERR_SEMANTIC;
            }
            other = other->next;
        }
        r = atln_semantic_check_block(&unit->block, symtab, registry, opts, diag);
        if (r != ATLN_OK) {
            return r;
        }
        unit = unit->next;
    }
    return ATLN_OK;
}
