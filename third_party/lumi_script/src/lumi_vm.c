#include "lumi_runtime.h"

void lumi_vm_init(lumi_vm* vm)
{
    if (vm == 0) return;
    lumi_vm_reset(vm);
}

void lumi_vm_reset(lumi_vm* vm)
{
    if (vm == 0) return;
    vm->program = 0;
    vm->ip = 0u;
    vm->entry_pc = 0u;
    vm->steps = 0u;
    vm->running = 0u;
    vm->has_return = 0u;
    vm->call_count = 0u;
    vm->loop_count = 0u;
    vm->return_value = lumi_value_none();
}

static int jump_to_block(lumi_vm* vm, lumi_runtime* rt, lumi_slice name)
{
    lumi_u32 pc;
    int rc;
    rc = lumi_program_find_block_pc(vm->program, name, &pc);
    if (rc != LUMI_OK) {
        lumi_rt_log(rt, LUMI_LOG_WARN, "vm: target block not found");
        return LUMI_OK;
    }
    rt->current_block = name;
    vm->call_count = 0u;
    vm->loop_count = 0u;
    vm->ip = pc + 1u;
    return LUMI_OK;
}

static int call_block(lumi_vm* vm, lumi_runtime* rt, lumi_slice name)
{
    lumi_u32 pc;
    int rc;
    rc = lumi_program_find_block_pc(vm->program, name, &pc);
    if (rc != LUMI_OK) return rc;
    if (vm->call_count >= (lumi_u16)LUMI_MAX_CALL_FRAMES) return LUMI_ERR_RANGE;
    vm->calls[vm->call_count] = vm->ip + 1u;
    vm->call_count = (lumi_u16)(vm->call_count + 1u);
    rt->current_block = name;
    vm->ip = pc + 1u;
    return LUMI_OK;
}

static int call_target_or_command(lumi_vm* vm, lumi_runtime* rt, const lumi_bc_instr* ins)
{
    const lumi_node* n;
    int rc;
    n = &vm->program->ast.nodes[ins->node];
    rc = call_block(vm, rt, n->as.call_.target);
    if (rc == LUMI_OK) return LUMI_OK;
    if (rc == LUMI_ERR_NOT_FOUND) {
        lumi_slice argv[LUMI_MAX_CMD_ARGS];
        lumi_u16 argc;
        lumi_id li;
        argc = 0u;
        li = n->as.call_.args;
        while (li != LUMI_ID_NONE) {
            const lumi_node* an;
            an = &vm->program->ast.nodes[vm->program->ast.lists[li].item];
            if (an->kind == LUMI_NODE_ARG && argc < (lumi_u16)LUMI_MAX_CMD_ARGS) {
                argv[argc] = an->as.arg.text;
                argc = (lumi_u16)(argc + 1u);
            }
            li = vm->program->ast.lists[li].next;
        }
        rc = lumi_registry_call(&rt->registry, rt, n->as.call_.target, argv, argc, LUMI_ID_NONE);
        if (rc == LUMI_ERR_NOT_FOUND) {
            lumi_rt_log(rt, LUMI_LOG_WARN, "vm: call target not found");
            vm->ip = vm->ip + 1u;
            return LUMI_OK;
        }
        vm->ip = vm->ip + 1u;
        return rc;
    }
    return rc;
}

static int repeat_begin(lumi_vm* vm, const lumi_bc_instr* ins)
{
    if (vm->loop_count > 0u) {
        lumi_loop_frame* top;
        top = &vm->loops[vm->loop_count - 1u];
        if (top->begin_pc == vm->ip) {
            if (top->remaining == 0u) {
                vm->loop_count = (lumi_u16)(vm->loop_count - 1u);
                vm->ip = ins->y;
            } else {
                vm->ip = vm->ip + 1u;
            }
            return LUMI_OK;
        }
    }
    if (ins->x == 0u) {
        vm->ip = ins->y;
        return LUMI_OK;
    }
    if (vm->loop_count >= (lumi_u16)LUMI_MAX_LOOP_FRAMES) return LUMI_ERR_RANGE;
    vm->loops[vm->loop_count].begin_pc = vm->ip;
    vm->loops[vm->loop_count].remaining = ins->x;
    vm->loop_count = (lumi_u16)(vm->loop_count + 1u);
    vm->ip = vm->ip + 1u;
    return LUMI_OK;
}

static int repeat_end(lumi_vm* vm, lumi_runtime* rt, const lumi_bc_instr* ins)
{
    lumi_loop_frame* top;
    if (vm->loop_count == 0u) {
        vm->ip = vm->ip + 1u;
        return LUMI_OK;
    }
    top = &vm->loops[vm->loop_count - 1u];
    if (top->begin_pc != ins->x) {
        vm->ip = vm->ip + 1u;
        return LUMI_OK;
    }
    if (top->remaining > 1u) {
        top->remaining = top->remaining - 1u;
        if (ins->y != 0u && rt->sleep != 0) rt->sleep(rt->sleep_user, ins->y);
        vm->ip = ins->x + 1u;
    } else {
        vm->loop_count = (lumi_u16)(vm->loop_count - 1u);
        vm->ip = vm->ip + 1u;
    }
    return LUMI_OK;
}

static int vm_step(lumi_vm* vm, lumi_runtime* rt)
{
    const lumi_bc_instr* ins;
    const lumi_node* n;
    lumi_value v;
    lumi_u32 old_ip;
    int rc;
    if (vm->ip >= vm->program->bytecode.len) return LUMI_ERR_RANGE;
    ins = &vm->program->bytecode.code[vm->ip];
    switch (ins->op) {
        case LUMI_OP_NOP:
        case LUMI_OP_ENTER_BLOCK:
        case LUMI_OP_NOTE:
            vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_CALL:
            old_ip = vm->ip;
            rc = lumi_rt_call_command_node(rt, ins->node);
            if (rc != LUMI_OK) return rc;
            if (vm->ip == old_ip) vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_GO:
            return jump_to_block(vm, rt, ins->text);
        case LUMI_OP_WAIT:
            if (rt->sleep != 0) {
                rc = rt->sleep(rt->sleep_user, ins->x);
                if (rc != LUMI_OK) return rc;
            }
            vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_JUMP:
            vm->ip = ins->x;
            return LUMI_OK;
        case LUMI_OP_JUMP_IF_FALSE:
            if (!lumi_rt_eval_condition(rt, ins->text)) vm->ip = ins->x;
            else vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_REPEAT_BEGIN:
            return repeat_begin(vm, ins);
        case LUMI_OP_REPEAT_END:
            return repeat_end(vm, rt, ins);
        case LUMI_OP_RESTART:
            vm->ip = vm->entry_pc + 1u;
            vm->loop_count = 0u;
            vm->call_count = 0u;
            return LUMI_OK;
        case LUMI_OP_SET:
            n = &vm->program->ast.nodes[ins->node];
            lumi_value_from_slice(n->as.set_.value, &v);
            rc = lumi_rt_set_var(rt, n->as.set_.name, v);
            if (rc != LUMI_OK) return rc;
            vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_CALL_BLOCK:
            return call_target_or_command(vm, rt, ins);
        case LUMI_OP_RETURN_VALUE:
            n = &vm->program->ast.nodes[ins->node];
            lumi_value_from_slice(n->as.return_.value, &rt->return_value);
            rt->has_return = 1u;
            vm->return_value = rt->return_value;
            vm->has_return = 1u;
            if (vm->call_count > 0u) {
                vm->call_count = (lumi_u16)(vm->call_count - 1u);
                vm->ip = vm->calls[vm->call_count];
            } else {
                vm->running = 0u;
            }
            return LUMI_OK;
        case LUMI_OP_EMIT:
            rc = lumi_rt_emit_event(rt, ins->text);
            if (rc != LUMI_OK) return rc;
            vm->ip = vm->ip + 1u;
            return LUMI_OK;
        case LUMI_OP_RET:
            if (vm->call_count > 0u) {
                vm->call_count = (lumi_u16)(vm->call_count - 1u);
                vm->ip = vm->calls[vm->call_count];
            } else {
                vm->running = 0u;
            }
            return LUMI_OK;
        case LUMI_OP_END:
            vm->running = 0u;
            return LUMI_OK;
        default:
            return LUMI_ERR;
    }
}

int lumi_vm_run_pc(lumi_vm* vm, lumi_runtime* rt, const lumi_program* program, lumi_u32 pc)
{
    int rc;
    if (vm == 0 || rt == 0 || program == 0) return LUMI_ERR_BAD_ARG;
    lumi_vm_reset(vm);
    vm->program = program;
    vm->entry_pc = pc;
    vm->ip = pc + 1u;
    vm->running = 1u;
    rt->has_return = 0u;
    while (vm->running) {
        if (vm->steps >= (lumi_u32)LUMI_MAX_VM_STEPS) return LUMI_ERR_RANGE;
        rc = vm_step(vm, rt);
        if (rc != LUMI_OK) return rc;
        vm->steps = vm->steps + 1u;
    }
    return LUMI_OK;
}

int lumi_vm_run(lumi_vm* vm, lumi_runtime* rt, const lumi_program* program, lumi_slice entry_name)
{
    lumi_u32 pc;
    int rc;
    if (program == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_program_find_block_pc(program, entry_name, &pc);
    if (rc != LUMI_OK) return rc;
    rt->current_block = entry_name;
    return lumi_vm_run_pc(vm, rt, program, pc);
}
