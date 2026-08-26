#include "sldsl_internal.h"

static int op_is_control_begin(int opcode)
{
    return opcode == SLDSL_OP_IF_BEGIN || opcode == SLDSL_OP_ELIF_BEGIN || opcode == SLDSL_OP_ELSE_BEGIN || opcode == SLDSL_OP_SHOWIF_BEGIN || opcode == SLDSL_OP_FOR_BEGIN;
}

static int op_is_control_end(int opcode)
{
    return opcode == SLDSL_OP_IF_END || opcode == SLDSL_OP_ELIF_END || opcode == SLDSL_OP_ELSE_END || opcode == SLDSL_OP_SHOWIF_END || opcode == SLDSL_OP_FOR_END;
}

int sldsl_vm_run(SlDslRuntime *runtime, const SlDslVmCallbacks *callbacks, void *user)
{
    const SlDslInstruction *ins;
    if (runtime == 0 || runtime->program == 0 || runtime->ast == 0) return SLDSL_ERR;
    runtime->status = SLDSL_OK;
    runtime->pc = 0;
    while (runtime->pc < runtime->program->code_count) {
        ins = &runtime->program->code[runtime->pc];
        if (ins->opcode == SLDSL_OP_HALT) break;
        if (ins->opcode == SLDSL_OP_NODE_BEGIN) {
            if (callbacks != 0 && callbacks->node_begin != 0) callbacks->node_begin(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_CLAUSE) {
            if (callbacks != 0 && callbacks->clause != 0) callbacks->clause(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_NODE_END) {
            if (callbacks != 0 && callbacks->node_end != 0) callbacks->node_end(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_SCREEN_BEGIN) {
            if (callbacks != 0 && callbacks->screen_begin != 0) callbacks->screen_begin(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_begin != 0) callbacks->node_begin(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_SCREEN_END) {
            if (callbacks != 0 && callbacks->screen_end != 0) callbacks->screen_end(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_end != 0) callbacks->node_end(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_DISPLAYABLE_BEGIN) {
            if (callbacks != 0 && callbacks->displayable_begin != 0) callbacks->displayable_begin(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_begin != 0) callbacks->node_begin(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_DISPLAYABLE_END) {
            if (callbacks != 0 && callbacks->displayable_end != 0) callbacks->displayable_end(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_end != 0) callbacks->node_end(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_PROP_SET) {
            if (callbacks != 0 && callbacks->property != 0) callbacks->property(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->clause != 0) callbacks->clause(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_ACTION) {
            if (callbacks != 0 && callbacks->action != 0) callbacks->action(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_USE) {
            if (callbacks != 0 && callbacks->use_screen != 0) callbacks->use_screen(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_begin != 0) callbacks->node_begin(user, runtime->ast, ins->a);
        } else if (ins->opcode == SLDSL_OP_DEFAULT) {
            if (callbacks != 0 && callbacks->default_var != 0) callbacks->default_var(user, runtime->ast, ins->a);
        } else if (op_is_control_begin(ins->opcode)) {
            if (callbacks != 0 && callbacks->control_begin != 0) callbacks->control_begin(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_begin != 0) callbacks->node_begin(user, runtime->ast, ins->a);
        } else if (op_is_control_end(ins->opcode)) {
            if (callbacks != 0 && callbacks->control_end != 0) callbacks->control_end(user, runtime->ast, ins->a);
            if (callbacks != 0 && callbacks->node_end != 0) callbacks->node_end(user, runtime->ast, ins->a);
        } else {
            runtime->status = SLDSL_ERR;
            return SLDSL_ERR;
        }
        ++runtime->pc;
    }
    return runtime->status;
}
