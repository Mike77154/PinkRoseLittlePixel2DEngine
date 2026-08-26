#include "lumi_runtime.h"
#include "lumi_builtins.h"

void lumi_rt_log(lumi_runtime* rt, int level, const char* msg)
{
    if (rt != 0 && rt->log != 0) {
        rt->log(rt->log_user, level, msg, lumi_cstr_len32(msg));
    }
}

void lumi_rt_init(lumi_runtime* rt, lumi_log_fn log, void* log_user)
{
    if (rt == 0) return;
    rt->log = log;
    rt->log_user = log_user;
    rt->sleep = 0;
    rt->sleep_user = 0;
    lumi_registry_init(&rt->registry);
    lumi_store_init(&rt->store);
    rt->program = 0;
    rt->entry_name = lumi_slice_from_parts(0, 0u);
    rt->current_block = lumi_slice_from_parts(0, 0u);
    rt->return_value = lumi_value_none();
    rt->has_return = 0u;
    rt->last_error = LUMI_OK;
    lumi_vm_init(&rt->vm);
}

void lumi_rt_reset_state(lumi_runtime* rt)
{
    if (rt == 0) return;
    lumi_store_reset(&rt->store);
    rt->current_block = lumi_slice_from_parts(0, 0u);
    rt->return_value = lumi_value_none();
    rt->has_return = 0u;
    rt->last_error = LUMI_OK;
    lumi_vm_reset(&rt->vm);
}

void lumi_rt_set_sleep(lumi_runtime* rt, lumi_sleep_fn sleep_fn, void* sleep_user)
{
    if (rt == 0) return;
    rt->sleep = sleep_fn;
    rt->sleep_user = sleep_user;
}

int lumi_rt_bind(lumi_runtime* rt, const char* name, lumi_u16 name_len, lumi_cmd_fn fn, void* user)
{
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    return lumi_registry_bind(&rt->registry, name, name_len, fn, user);
}

int lumi_rt_bind_ex(lumi_runtime* rt, lumi_slice name, lumi_u16 min_args, lumi_u16 max_args, lumi_cmd_fn fn, void* user, lumi_u16 flags)
{
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    return lumi_registry_bind_ex(&rt->registry, name, min_args, max_args, fn, user, flags);
}

void lumi_rt_mount(lumi_runtime* rt, const lumi_program* program)
{
    if (rt == 0) return;
    rt->program = program;
}

int lumi_rt_set_var(lumi_runtime* rt, lumi_slice name, lumi_value value)
{
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    return lumi_store_set(&rt->store, name, value);
}

int lumi_rt_get_var(const lumi_runtime* rt, lumi_slice name, lumi_value* out_value)
{
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    return lumi_store_get(&rt->store, name, out_value);
}

lumi_bool lumi_rt_eval_condition(const lumi_runtime* rt, lumi_slice cond)
{
    return lumi_builtin_eval_condition(rt, cond);
}

static int collect_args(const lumi_runtime* rt, lumi_id args, lumi_slice* out_argv, lumi_u16* out_argc)
{
    const lumi_ast* ast;
    lumi_id li;
    lumi_u16 argc;
    if (rt == 0 || rt->program == 0 || out_argv == 0 || out_argc == 0) return LUMI_ERR_BAD_ARG;
    ast = &rt->program->ast;
    argc = 0u;
    li = args;
    while (li != LUMI_ID_NONE) {
        lumi_id arg_id;
        const lumi_node* an;
        arg_id = ast->lists[li].item;
        an = &ast->nodes[arg_id];
        if (an->kind == LUMI_NODE_ARG && argc < (lumi_u16)LUMI_MAX_CMD_ARGS) {
            out_argv[argc] = an->as.arg.text;
            argc = (lumi_u16)(argc + 1u);
        }
        li = ast->lists[li].next;
    }
    *out_argc = argc;
    return LUMI_OK;
}

int lumi_rt_call_command_node(lumi_runtime* rt, lumi_id stmt)
{
    const lumi_node* n;
    lumi_slice argv[LUMI_MAX_CMD_ARGS];
    lumi_u16 argc;
    int rc;
    if (rt == 0 || rt->program == 0) return LUMI_ERR_BAD_ARG;
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &rt->program->ast.nodes[stmt];
    if (n->kind != LUMI_NODE_STMT_CMD) return LUMI_ERR_BAD_ARG;
    rc = collect_args(rt, n->as.cmd.args, argv, &argc);
    if (rc != LUMI_OK) return rc;
    rc = lumi_registry_call(&rt->registry, rt, n->as.cmd.verb, argv, argc, n->as.cmd.action);
    if (rc == LUMI_ERR_NOT_FOUND) {
        lumi_rt_log(rt, LUMI_LOG_WARN, "runtime: command not bound");
        return LUMI_OK;
    }
    return rc;
}

static int exec_list(lumi_runtime* rt, lumi_id list)
{
    const lumi_ast* ast;
    lumi_id li;
    int rc;
    ast = &rt->program->ast;
    li = list;
    while (li != LUMI_ID_NONE) {
        rc = lumi_rt_exec_stmt(rt, ast->lists[li].item);
        if (rc != LUMI_OK) return rc;
        if (rt->has_return) return LUMI_OK;
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

int lumi_rt_exec_stmt(lumi_runtime* rt, lumi_id stmt)
{
    const lumi_node* n;
    lumi_value v;
    int rc;
    if (rt == 0 || rt->program == 0) return LUMI_ERR_BAD_ARG;
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &rt->program->ast.nodes[stmt];
    switch (n->kind) {
        case LUMI_NODE_STMT_CMD:
            return lumi_rt_call_command_node(rt, stmt);
        case LUMI_NODE_STMT_GO:
            if (rt->vm.running && rt->vm.program == rt->program) {
                lumi_u32 pc;
                rc = lumi_program_find_block_pc(rt->program, n->as.go_.target, &pc);
                if (rc != LUMI_OK) return rc;
                rt->current_block = n->as.go_.target;
                rt->vm.call_count = 0u;
                rt->vm.loop_count = 0u;
                rt->vm.ip = pc + 1u;
                return LUMI_OK;
            }
            return lumi_rt_run(rt, n->as.go_.target);
        case LUMI_NODE_STMT_WAIT:
            if (rt->sleep != 0) return rt->sleep(rt->sleep_user, n->as.wait_.ms);
            return LUMI_OK;
        case LUMI_NODE_STMT_RESTART:
            if (rt->vm.running && rt->vm.program == rt->program) {
                rt->vm.call_count = 0u;
                rt->vm.loop_count = 0u;
                rt->vm.ip = rt->vm.entry_pc + 1u;
                return LUMI_OK;
            }
            return lumi_rt_run(rt, rt->entry_name);
        case LUMI_NODE_STMT_SET:
            lumi_value_from_slice(n->as.set_.value, &v);
            return lumi_rt_set_var(rt, n->as.set_.name, v);
        case LUMI_NODE_STMT_IF:
            if (lumi_rt_eval_condition(rt, n->as.if_.cond)) return exec_list(rt, n->as.if_.then_body);
            return exec_list(rt, n->as.if_.else_body);
        case LUMI_NODE_STMT_WHILE: {
            lumi_u32 guard;
            guard = 0u;
            while (lumi_rt_eval_condition(rt, n->as.while_.cond)) {
                rc = exec_list(rt, n->as.while_.body);
                if (rc != LUMI_OK) return rc;
                if (rt->has_return) return LUMI_OK;
                guard = guard + 1u;
                if (guard > (lumi_u32)LUMI_MAX_VM_STEPS) return LUMI_ERR_RANGE;
            }
            return LUMI_OK;
        }
        case LUMI_NODE_STMT_REPEAT: {
            lumi_u32 i;
            i = 0u;
            while (i < n->as.repeat_.count) {
                rc = exec_list(rt, n->as.repeat_.body);
                if (rc != LUMI_OK) return rc;
                if (rt->has_return) return LUMI_OK;
                if (n->as.repeat_.every_ms != 0u && rt->sleep != 0) rt->sleep(rt->sleep_user, n->as.repeat_.every_ms);
                i = i + 1u;
            }
            return LUMI_OK;
        }
        case LUMI_NODE_STMT_RETURN:
            lumi_value_from_slice(n->as.return_.value, &rt->return_value);
            rt->has_return = 1u;
            return LUMI_OK;
        case LUMI_NODE_STMT_EMIT:
            return lumi_rt_emit_event(rt, n->as.emit_.event_name);
        default:
            return LUMI_OK;
    }
}

int lumi_rt_run(lumi_runtime* rt, lumi_slice entry_name)
{
    lumi_slice entry;
    int rc;
    if (rt == 0 || rt->program == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_program_default_entry(rt->program, entry_name, &entry);
    if (rc != LUMI_OK) return rc;
    rt->entry_name = entry;
    return lumi_vm_run(&rt->vm, rt, rt->program, entry);
}

int lumi_rt_run_cstr(lumi_runtime* rt, const char* entry_name)
{
    return lumi_rt_run(rt, lumi_slice_from_cstr(entry_name));
}

int lumi_rt_emit_event(lumi_runtime* rt, lumi_slice event_name)
{
    lumi_u32 pc;
    int rc;
    if (rt == 0 || rt->program == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_program_find_event_pc(rt->program, event_name, &pc);
    if (rc != LUMI_OK) {
        lumi_rt_log(rt, LUMI_LOG_WARN, "runtime: event not found");
        return LUMI_OK;
    }
    {
        lumi_vm local_vm;
        lumi_vm_init(&local_vm);
        return lumi_vm_run_pc(&local_vm, rt, rt->program, pc);
    }
}
