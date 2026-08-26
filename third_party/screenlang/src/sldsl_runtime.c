#include "sldsl_internal.h"

typedef struct RuntimeDumpUser {
    SlDslEmitFn emit;
    void *user;
} RuntimeDumpUser;

void sldsl_runtime_init(SlDslRuntime *runtime, const SlDslAst *ast, const SlDslProgram *program)
{
    if (runtime == 0) return;
    runtime->ast = ast;
    runtime->program = program;
    runtime->eval_callbacks = 0;
    runtime->eval_user = 0;
    runtime->pc = 0;
    runtime->status = SLDSL_OK;
}

void sldsl_runtime_set_eval_callbacks(SlDslRuntime *runtime, const SlDslEvalCallbacks *callbacks, void *user)
{
    if (runtime == 0) return;
    runtime->eval_callbacks = callbacks;
    runtime->eval_user = user;
}

static void dump_node_begin(void *user, const SlDslAst *ast, int node_index)
{
    RuntimeDumpUser *du;
    const SlDslNode *n;
    du = (RuntimeDumpUser *)user;
    if (du == 0 || ast == 0 || node_index < 0 || node_index >= ast->node_count) return;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(du->emit, du->user, n->depth);
    sldsl_emit(du->emit, du->user, "begin ");
    sldsl_emit(du->emit, du->user, sldsl_node_kind_name(n->kind));
    sldsl_emit(du->emit, du->user, " ");
    sldsl_emit(du->emit, du->user, n->head);
    sldsl_emit_lf(du->emit, du->user);
}

static void dump_clause(void *user, const SlDslAst *ast, int clause_index)
{
    RuntimeDumpUser *du;
    const SlDslClause *cl;
    int depth;
    du = (RuntimeDumpUser *)user;
    if (du == 0 || ast == 0 || clause_index < 0 || clause_index >= ast->clause_count) return;
    cl = &ast->clauses[clause_index];
    depth = 0;
    if (cl->node_index >= 0 && cl->node_index < ast->node_count) depth = ast->nodes[cl->node_index].depth + 1;
    sldsl_emit_indent(du->emit, du->user, depth);
    sldsl_emit(du->emit, du->user, "clause ");
    sldsl_emit(du->emit, du->user, cl->key);
    sldsl_emit(du->emit, du->user, " = ");
    sldsl_emit(du->emit, du->user, cl->value);
    sldsl_emit_lf(du->emit, du->user);
}

static void dump_node_end(void *user, const SlDslAst *ast, int node_index)
{
    RuntimeDumpUser *du;
    const SlDslNode *n;
    du = (RuntimeDumpUser *)user;
    if (du == 0 || ast == 0 || node_index < 0 || node_index >= ast->node_count) return;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(du->emit, du->user, n->depth);
    sldsl_emit(du->emit, du->user, "end ");
    sldsl_emit(du->emit, du->user, sldsl_node_kind_name(n->kind));
    sldsl_emit_lf(du->emit, du->user);
}

int sldsl_runtime_dump_run(const SlDslAst *ast, const SlDslProgram *program, SlDslEmitFn emit, void *user)
{
    SlDslRuntime runtime;
    SlDslVmCallbacks callbacks;
    RuntimeDumpUser du;
    sldsl_zero(&callbacks, (int)sizeof(callbacks));
    du.emit = emit;
    du.user = user;
    callbacks.node_begin = dump_node_begin;
    callbacks.clause = dump_clause;
    callbacks.node_end = dump_node_end;
    sldsl_runtime_init(&runtime, ast, program);
    return sldsl_vm_run(&runtime, &callbacks, &du);
}
