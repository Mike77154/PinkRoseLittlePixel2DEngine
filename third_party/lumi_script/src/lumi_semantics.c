#include "lumi_semantics.h"

static void result_zero(lumi_semantics_result* r)
{
    if (r == 0) return;
    r->block_count = 0u;
    r->event_count = 0u;
    r->var_count = 0u;
    r->warning_count = 0u;
    r->error_count = 0u;
}

void lumi_semantics_options_default(lumi_semantics_options* opt)
{
    if (opt == 0) return;
    opt->strict = 0u;
    opt->errors = 0;
}

static int push_issue(const lumi_semantics_options* opt,
                      lumi_semantics_result* result,
                      int code,
                      lumi_u8 sev,
                      const char* msg)
{
    int rc;
    if (sev == (lumi_u8)LUMI_SEV_ERROR && result != 0) result->error_count = (lumi_u16)(result->error_count + 1u);
    if (sev == (lumi_u8)LUMI_SEV_WARN && result != 0) result->warning_count = (lumi_u16)(result->warning_count + 1u);
    if (opt == 0 || opt->errors == 0) return LUMI_OK;
    rc = lumi_error_push(opt->errors,
                         code,
                         sev,
                         (lumi_u8)LUMI_PHASE_SEMANTICS,
                         lumi_span_invalid(),
                         lumi_slice_from_cstr(msg));
    if (rc == LUMI_ERR_OOM) return LUMI_OK;
    return rc;
}

static int check_stmt(const lumi_ast* ast,
                      const lumi_symtab* symbols,
                      const lumi_semantics_options* opt,
                      lumi_semantics_result* result,
                      lumi_id stmt);

static int check_list(const lumi_ast* ast,
                      const lumi_symtab* symbols,
                      const lumi_semantics_options* opt,
                      lumi_semantics_result* result,
                      lumi_id list)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        rc = check_stmt(ast, symbols, opt, result, ast->lists[li].item);
        if (rc != LUMI_OK) return rc;
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

static int check_stmt(const lumi_ast* ast,
                      const lumi_symtab* symbols,
                      const lumi_semantics_options* opt,
                      lumi_semantics_result* result,
                      lumi_id stmt)
{
    const lumi_node* n;
    lumi_u16 index;
    int rc;
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &ast->nodes[stmt];
    switch (n->kind) {
        case LUMI_NODE_BLOCK:
            if (lumi_slice_is_empty(n->as.block.name)) {
                rc = push_issue(opt, result, LUMI_ERR_PARSE, (lumi_u8)LUMI_SEV_ERROR, "semantic: block name is empty");
                if (rc != LUMI_OK) return rc;
            }
            return check_list(ast, symbols, opt, result, n->as.block.body);
        case LUMI_NODE_EVENT:
            if (lumi_slice_is_empty(n->as.event.spec)) {
                rc = push_issue(opt, result, LUMI_ERR_PARSE, (lumi_u8)LUMI_SEV_ERROR, "semantic: event name is empty");
                if (rc != LUMI_OK) return rc;
            }
            return check_list(ast, symbols, opt, result, n->as.event.body);
        case LUMI_NODE_STMT_GO:
            rc = lumi_symtab_find(symbols, n->as.go_.target, (lumi_u8)LUMI_SYM_BLOCK, &index);
            if (rc != LUMI_OK) {
                lumi_u8 sev;
                sev = (opt != 0 && opt->strict) ? (lumi_u8)LUMI_SEV_ERROR : (lumi_u8)LUMI_SEV_WARN;
                return push_issue(opt, result, LUMI_ERR_NOT_FOUND, sev, "semantic: go target not found");
            }
            return LUMI_OK;
        case LUMI_NODE_STMT_EMIT:
            rc = lumi_symtab_find(symbols, n->as.emit_.event_name, (lumi_u8)LUMI_SYM_EVENT, &index);
            if (rc != LUMI_OK) {
                lumi_u8 sev;
                sev = (opt != 0 && opt->strict) ? (lumi_u8)LUMI_SEV_ERROR : (lumi_u8)LUMI_SEV_WARN;
                return push_issue(opt, result, LUMI_ERR_NOT_FOUND, sev, "semantic: event target not found");
            }
            return LUMI_OK;
        case LUMI_NODE_STMT_IF:
            rc = check_list(ast, symbols, opt, result, n->as.if_.then_body);
            if (rc != LUMI_OK) return rc;
            return check_list(ast, symbols, opt, result, n->as.if_.else_body);
        case LUMI_NODE_STMT_WHILE:
            return check_list(ast, symbols, opt, result, n->as.while_.body);
        case LUMI_NODE_STMT_REPEAT:
            return check_list(ast, symbols, opt, result, n->as.repeat_.body);
        default:
            return LUMI_OK;
    }
}

int lumi_semantics_analyze(const lumi_ast* ast,
                           lumi_symtab* symbols,
                           const lumi_semantics_options* opt,
                           lumi_semantics_result* result)
{
    lumi_semantics_options local_opt;
    const lumi_node* root;
    lumi_u16 i;
    int rc;
    if (ast == 0 || symbols == 0) return LUMI_ERR_BAD_ARG;
    if (opt == 0) {
        lumi_semantics_options_default(&local_opt);
    } else {
        local_opt = *opt;
    }
    result_zero(result);
    if (local_opt.errors != 0) lumi_error_sink_reset(local_opt.errors);
    if (ast->root == LUMI_ID_NONE) {
        return push_issue(&local_opt, result, LUMI_ERR_PARSE, (lumi_u8)LUMI_SEV_ERROR, "semantic: program root missing");
    }
    root = &ast->nodes[ast->root];
    if (root->kind != LUMI_NODE_PROGRAM) {
        return push_issue(&local_opt, result, LUMI_ERR_PARSE, (lumi_u8)LUMI_SEV_ERROR, "semantic: program root kind is invalid");
    }
    rc = lumi_symtab_build_from_ast(symbols, ast);
    if (rc != LUMI_OK) return rc;
    for (i = 0u; i < symbols->len; i = (lumi_u16)(i + 1u)) {
        if (symbols->items[i].kind == (lumi_u8)LUMI_SYM_BLOCK && result != 0) result->block_count = (lumi_u16)(result->block_count + 1u);
        if (symbols->items[i].kind == (lumi_u8)LUMI_SYM_EVENT && result != 0) result->event_count = (lumi_u16)(result->event_count + 1u);
        if (symbols->items[i].kind == (lumi_u8)LUMI_SYM_VAR && result != 0) result->var_count = (lumi_u16)(result->var_count + 1u);
    }
    rc = check_list(ast, symbols, &local_opt, result, root->as.program.items);
    if (rc != LUMI_OK) return rc;
    if (result != 0 && result->error_count != 0u) return LUMI_ERR_PARSE;
    return LUMI_OK;
}
