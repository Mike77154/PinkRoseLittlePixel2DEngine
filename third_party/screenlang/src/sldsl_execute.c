#include "sldsl_internal.h"

typedef struct SlDslExecCtx {
    const SlDslAst *ast;
    const SlDslUiCallbacks *ui;
    void *ui_user;
    const SlDslEvalCallbacks *eval;
    void *eval_user;
} SlDslExecCtx;

static int exec_children(SlDslExecCtx *ctx, int parent_index);

static int eval_bool_expr(SlDslExecCtx *ctx, const char *expr, int node_index)
{
    int policy;
    if (ctx != 0 && ctx->eval != 0 && ctx->eval->eval_bool != 0) {
        return ctx->eval->eval_bool(ctx->eval_user, expr, ctx->ast, node_index) ? 1 : 0;
    }
    if (expr == 0 || expr[0] == '\0') return 1;
    if (sldsl_eq(expr, "0")) return 0;
    if (sldsl_eq(expr, "False")) return 0;
    if (sldsl_eq(expr, "false")) return 0;
    if (sldsl_eq(expr, "None")) return 0;
    if (sldsl_eq(expr, "none")) return 0;
    policy = SLDSL_CONDITION_UNKNOWN_TRUE;
    if (ctx != 0 && ctx->eval != 0) policy = ctx->eval->unknown_condition_policy;
    if (policy == SLDSL_CONDITION_UNKNOWN_FALSE) return 0;
    return 1;
}

static const char *condition_kind_name(const SlDslNode *n)
{
    if (n == 0) return "condition";
    if (n->kind == SLDSL_NODE_IF) return "if";
    if (n->kind == SLDSL_NODE_ELIF) return "elif";
    if (n->kind == SLDSL_NODE_ELSE) return "else";
    if (n->kind == SLDSL_NODE_SHOWIF) return "showif";
    return "condition";
}

static const char *condition_expr(const SlDslNode *n)
{
    if (n == 0) return "";
    if (n->kind == SLDSL_NODE_ELSE) return "";
    return n->tail;
}

static void emit_condition_begin(SlDslExecCtx *ctx, int node_index, int taken)
{
    const SlDslNode *n;
    if (ctx == 0 || ctx->ast == 0 || ctx->ui == 0 || ctx->ui->condition_begin == 0) return;
    if (node_index < 0 || node_index >= ctx->ast->node_count) return;
    n = &ctx->ast->nodes[node_index];
    ctx->ui->condition_begin(ctx->ui_user, ctx->ast, node_index, condition_kind_name(n), condition_expr(n), taken ? 1 : 0);
}

static void emit_condition_end(SlDslExecCtx *ctx, int node_index, int taken)
{
    const SlDslNode *n;
    if (ctx == 0 || ctx->ast == 0 || ctx->ui == 0 || ctx->ui->condition_end == 0) return;
    if (node_index < 0 || node_index >= ctx->ast->node_count) return;
    n = &ctx->ast->nodes[node_index];
    ctx->ui->condition_end(ctx->ui_user, ctx->ast, node_index, condition_kind_name(n), condition_expr(n), taken ? 1 : 0);
}

static int dispatch_action_expr(SlDslExecCtx *ctx, int node_index, const char *owner, const char *expr)
{
    SlDslAction action;
    SlDslAction *action_ptr;
    int rc;
    if (ctx == 0 || ctx->ui == 0 || ctx->ui->dispatch_action == 0) return SLDSL_OK;
    action_ptr = 0;
    rc = sldsl_action_parse(expr, &action);
    if (rc == SLDSL_OK) action_ptr = &action;
    return ctx->ui->dispatch_action(ctx->ui_user, ctx->ast, node_index, owner, expr, action_ptr);
}

static void emit_node_clauses(SlDslExecCtx *ctx, int node_index)
{
    int ci;
    const SlDslClause *cl;
    const SlDslNode *n;
    if (ctx == 0 || ctx->ast == 0 || node_index < 0 || node_index >= ctx->ast->node_count) return;
    n = &ctx->ast->nodes[node_index];
    ci = n->first_clause;
    while (ci >= 0) {
        cl = &ctx->ast->clauses[ci];
        if (ctx->ui != 0 && ctx->ui->property != 0) ctx->ui->property(ctx->ui_user, ctx->ast, node_index, cl->key, cl->value);
        if (sldsl_is_action_property(cl->key)) {
            if (ctx->ui != 0 && ctx->ui->action != 0) ctx->ui->action(ctx->ui_user, ctx->ast, node_index, n->head, cl->value);
            dispatch_action_expr(ctx, node_index, n->head, cl->value);
        }
        ci = cl->next_clause;
    }
}

static void parse_default_tail(const char *tail, char *name, int name_size, char *value, int value_size)
{
    int eq;
    int fw;
    if (name != 0 && name_size > 0) name[0] = '\0';
    if (value != 0 && value_size > 0) value[0] = '\0';
    if (tail == 0) return;
    eq = sldsl_find_char_top(tail, '=');
    if (eq >= 0) {
        sldsl_trim_copy(name, name_size, tail, eq);
        sldsl_trim_copy(value, value_size, tail + eq + 1, sldsl_len(tail + eq + 1));
        return;
    }
    fw = sldsl_first_word_len(tail);
    sldsl_copy_len(name, name_size, tail, fw);
    sldsl_trim_copy(value, value_size, tail + fw, sldsl_len(tail + fw));
}

static void append_token(char *dst, int dst_size, const char *tok)
{
    char tmp[SLDSL_TEXT_SIZE];
    if (dst == 0 || dst_size <= 0 || tok == 0) return;
    sldsl_copy(tmp, SLDSL_TEXT_SIZE, dst);
    sldsl_join2(dst, dst_size, tmp, tok);
}

static void parse_for_tail(const char *tail, char *var_name, int var_size, char *iter_expr, int iter_size)
{
    char segs[8][SLDSL_TEXT_SIZE];
    int count;
    int i;
    int start;
    if (var_name != 0 && var_size > 0) var_name[0] = '\0';
    if (iter_expr != 0 && iter_size > 0) iter_expr[0] = '\0';
    if (tail == 0) return;
    count = sldsl_split_top_ws(tail, segs, 8);
    if (count >= 3 && sldsl_eq(segs[1], "in")) {
        sldsl_copy(var_name, var_size, segs[0]);
        start = 0;
        for (i = 2; i < count; ++i) {
            if (start) append_token(iter_expr, iter_size, " ");
            append_token(iter_expr, iter_size, segs[i]);
            start = 1;
        }
    } else if (count > 0) {
        sldsl_copy(var_name, var_size, "_");
        sldsl_copy(iter_expr, iter_size, tail);
    }
}

static void parse_use_target(const char *tail, char *target, int target_size)
{
    int fw;
    if (target != 0 && target_size > 0) target[0] = '\0';
    if (tail == 0) return;
    fw = sldsl_first_word_len(tail);
    if (fw <= 0) sldsl_copy(target, target_size, tail);
    else sldsl_copy_len(target, target_size, tail, fw);
}

static int exec_node(SlDslExecCtx *ctx, int node_index)
{
    const SlDslNode *n;
    char name[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
    char iter_expr[SLDSL_TEXT_SIZE];
    int count;
    int i;
    int take;
    if (ctx == 0 || ctx->ast == 0 || node_index < 0 || node_index >= ctx->ast->node_count) return SLDSL_ERR;
    n = &ctx->ast->nodes[node_index];
    if (n->kind == SLDSL_NODE_ROOT) return exec_children(ctx, node_index);
    if (n->kind == SLDSL_NODE_STYLE || n->kind == SLDSL_NODE_TRANSLATE) return SLDSL_OK;
    if (n->kind == SLDSL_NODE_SCREEN) {
        if (ctx->ui != 0 && ctx->ui->screen_begin != 0) ctx->ui->screen_begin(ctx->ui_user, ctx->ast, node_index, n->head, n->tail);
        emit_node_clauses(ctx, node_index);
        exec_children(ctx, node_index);
        if (ctx->ui != 0 && ctx->ui->screen_end != 0) ctx->ui->screen_end(ctx->ui_user, ctx->ast, node_index, n->head);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_STMT) {
        if (ctx->ui != 0 && ctx->ui->displayable_begin != 0) ctx->ui->displayable_begin(ctx->ui_user, ctx->ast, node_index, n->head);
        emit_node_clauses(ctx, node_index);
        exec_children(ctx, node_index);
        if (ctx->ui != 0 && ctx->ui->displayable_end != 0) ctx->ui->displayable_end(ctx->ui_user, ctx->ast, node_index, n->head);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_SHOWIF) {
        take = eval_bool_expr(ctx, n->tail, node_index);
        emit_condition_begin(ctx, node_index, take);
        if (take) exec_children(ctx, node_index);
        emit_condition_end(ctx, node_index, take);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_FOR) {
        parse_for_tail(n->tail, name, SLDSL_NAME_SIZE, iter_expr, SLDSL_TEXT_SIZE);
        count = 1;
        if (ctx->eval != 0 && ctx->eval->eval_for_count != 0) count = ctx->eval->eval_for_count(ctx->eval_user, name, iter_expr, ctx->ast, node_index);
        if (count < 0) count = 0;
        for (i = 0; i < count; ++i) {
            if (ctx->eval != 0 && ctx->eval->set_loop_index != 0) ctx->eval->set_loop_index(ctx->eval_user, name, iter_expr, i, count);
            exec_children(ctx, node_index);
        }
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_DEFAULT) {
        parse_default_tail(n->tail, name, SLDSL_NAME_SIZE, value, SLDSL_TEXT_SIZE);
        if (ctx->eval != 0 && ctx->eval->default_var != 0) ctx->eval->default_var(ctx->eval_user, name, value);
        if (ctx->ui != 0 && ctx->ui->default_var != 0) ctx->ui->default_var(ctx->ui_user, ctx->ast, node_index, name, value);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_USE) {
        parse_use_target(n->tail, name, SLDSL_NAME_SIZE);
        if (ctx->ui != 0 && ctx->ui->use_screen != 0) ctx->ui->use_screen(ctx->ui_user, ctx->ast, node_index, name, n->has_block);
        emit_node_clauses(ctx, node_index);
        exec_children(ctx, node_index);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_ON) {
        emit_node_clauses(ctx, node_index);
        exec_children(ctx, node_index);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_HAS) {
        if (ctx->ui != 0 && ctx->ui->displayable_begin != 0) ctx->ui->displayable_begin(ctx->ui_user, ctx->ast, node_index, n->tail);
        if (ctx->ui != 0 && ctx->ui->displayable_end != 0) ctx->ui->displayable_end(ctx->ui_user, ctx->ast, node_index, n->tail);
        return SLDSL_OK;
    }
    if (n->kind == SLDSL_NODE_PROP) {
        emit_node_clauses(ctx, node_index);
        return SLDSL_OK;
    }
    return exec_children(ctx, node_index);
}

static int exec_if_chain(SlDslExecCtx *ctx, int node_index, int *out_next)
{
    int cur;
    int chosen;
    int take;
    const SlDslNode *n;
    cur = node_index;
    chosen = 0;
    while (cur >= 0 && cur < ctx->ast->node_count) {
        n = &ctx->ast->nodes[cur];
        if (cur == node_index) {
            if (n->kind != SLDSL_NODE_IF) break;
        } else {
            if (!(n->kind == SLDSL_NODE_ELIF || n->kind == SLDSL_NODE_ELSE)) break;
        }
        take = 0;
        if (!chosen) {
            if (n->kind == SLDSL_NODE_ELSE) take = 1;
            else take = eval_bool_expr(ctx, n->tail, cur);
        }
        emit_condition_begin(ctx, cur, take);
        if (take) {
            exec_children(ctx, cur);
            chosen = 1;
        }
        emit_condition_end(ctx, cur, take);
        cur = n->next_sibling;
    }
    if (out_next != 0) *out_next = cur;
    return SLDSL_OK;
}

static int exec_children(SlDslExecCtx *ctx, int parent_index)
{
    int ch;
    int next;
    const SlDslNode *n;
    if (ctx == 0 || ctx->ast == 0 || parent_index < 0 || parent_index >= ctx->ast->node_count) return SLDSL_ERR;
    ch = ctx->ast->nodes[parent_index].first_child;
    while (ch >= 0) {
        n = &ctx->ast->nodes[ch];
        if (n->kind == SLDSL_NODE_IF) {
            next = -1;
            exec_if_chain(ctx, ch, &next);
            ch = next;
        } else if (n->kind == SLDSL_NODE_ELIF || n->kind == SLDSL_NODE_ELSE) {
            ch = n->next_sibling;
        } else {
            exec_node(ctx, ch);
            ch = n->next_sibling;
        }
    }
    return SLDSL_OK;
}

int sldsl_execute_ui(const SlDslAst *ast, const SlDslUiCallbacks *ui, void *ui_user, const SlDslEvalCallbacks *eval, void *eval_user)
{
    SlDslExecCtx ctx;
    if (ast == 0) return SLDSL_ERR;
    ctx.ast = ast;
    ctx.ui = ui;
    ctx.ui_user = ui_user;
    ctx.eval = eval;
    ctx.eval_user = eval_user;
    return exec_node(&ctx, 0);
}
