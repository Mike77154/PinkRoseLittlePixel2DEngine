#include "luvscript/luv_vm.h"
#include "luvscript/luv_stdlib.h"

static int cfg_default(int v, int d) {
  return v > 0 ? v : d;
}

static luv_result vm_push(luv_vm* vm, luv_value v) {
  if (vm->stack_top >= vm->stack_cap) return LUV_ERR_LIMIT;
  vm->stack[vm->stack_top] = v;
  vm->stack_top++;
  return LUV_OK;
}

static luv_result vm_pop(luv_vm* vm, luv_value* out) {
  if (out != LUV_NULL) *out = luv_val_none();
  if (vm->stack_top <= 0) return LUV_ERR_RUNTIME;
  vm->stack_top--;
  if (out != LUV_NULL) *out = vm->stack[vm->stack_top];
  return LUV_OK;
}

static luv_result vm_binary_numeric(luv_bc_op op, luv_value a, luv_value b, luv_value* out) {
  luv_fixed af;
  luv_fixed bf;
  luv_fixed rf;
  luv_result r;
  luv_bool as_fixed;
  if (out != LUV_NULL) *out = luv_val_none();
  r = luv_value_to_fixed(a, &af);
  if (r != LUV_OK) return r;
  r = luv_value_to_fixed(b, &bf);
  if (r != LUV_OK) return r;
  as_fixed = (luv_bool)(a.kind == LUV_VAL_FIXED || b.kind == LUV_VAL_FIXED);
  switch (op) {
    case LUV_BC_ADD: rf = luv_fixed_add(af, bf); break;
    case LUV_BC_SUB: rf = luv_fixed_sub(af, bf); break;
    case LUV_BC_MUL: rf = luv_fixed_mul(af, bf); as_fixed = LUV_TRUE; break;
    case LUV_BC_DIV: rf = luv_fixed_div(af, bf, &r); if (r != LUV_OK) return r; as_fixed = LUV_TRUE; break;
    default: return LUV_ERR_UNSUPPORTED;
  }
  if (out != LUV_NULL) *out = as_fixed ? luv_val_fixed(rf) : luv_val_int(luv_fixed_to_int(rf));
  return LUV_OK;
}

static luv_result vm_compare(luv_bc_op op, luv_value a, luv_value b, luv_value* out) {
  luv_fixed af;
  luv_fixed bf;
  luv_bool res;
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  res = LUV_FALSE;
  if (op == LUV_BC_EQ) res = luv_value_eq(a, b);
  else if (op == LUV_BC_NEQ) res = (luv_bool)!luv_value_eq(a, b);
  else {
    r = luv_value_to_fixed(a, &af);
    if (r != LUV_OK) return r;
    r = luv_value_to_fixed(b, &bf);
    if (r != LUV_OK) return r;
    if (op == LUV_BC_LT) res = (luv_bool)(af < bf);
    else if (op == LUV_BC_LTE) res = (luv_bool)(af <= bf);
    else if (op == LUV_BC_GT) res = (luv_bool)(af > bf);
    else if (op == LUV_BC_GTE) res = (luv_bool)(af >= bf);
    else return LUV_ERR_UNSUPPORTED;
  }
  if (out != LUV_NULL) *out = luv_val_bool(res);
  return LUV_OK;
}

static luv_result vm_binary(luv_vm* vm, luv_bc_op op) {
  luv_value a;
  luv_value b;
  luv_value out;
  luv_result r;
  r = vm_pop(vm, &b);
  if (r != LUV_OK) return r;
  r = vm_pop(vm, &a);
  if (r != LUV_OK) return r;
  switch (op) {
    case LUV_BC_ADD:
    case LUV_BC_SUB:
    case LUV_BC_MUL:
    case LUV_BC_DIV:
      r = vm_binary_numeric(op, a, b, &out);
      break;
    case LUV_BC_EQ:
    case LUV_BC_NEQ:
    case LUV_BC_LT:
    case LUV_BC_LTE:
    case LUV_BC_GT:
    case LUV_BC_GTE:
      r = vm_compare(op, a, b, &out);
      break;
    case LUV_BC_AND:
      out = luv_val_bool((luv_bool)(luv_value_truthy(a) && luv_value_truthy(b)));
      r = LUV_OK;
      break;
    case LUV_BC_OR:
      out = luv_val_bool((luv_bool)(luv_value_truthy(a) || luv_value_truthy(b)));
      r = LUV_OK;
      break;
    default:
      r = LUV_ERR_UNSUPPORTED;
      break;
  }
  if (r != LUV_OK) return r;
  return vm_push(vm, out);
}

static luv_result vm_unary(luv_vm* vm, luv_bc_op op) {
  luv_value a;
  luv_value out;
  luv_fixed af;
  luv_result r;
  r = vm_pop(vm, &a);
  if (r != LUV_OK) return r;
  if (op == LUV_BC_NOT) out = luv_val_bool((luv_bool)!luv_value_truthy(a));
  else {
    r = luv_value_to_fixed(a, &af);
    if (r != LUV_OK) return r;
    if (a.kind == LUV_VAL_FIXED) out = luv_val_fixed((luv_fixed)-af);
    else out = luv_val_int((luv_int)-luv_fixed_to_int(af));
  }
  return vm_push(vm, out);
}

static luv_result vm_exec_bytecode(luv_vm* vm, luv_bytecode* bc, luv_value* out);

static luv_result vm_call(luv_vm* vm, luv_str name, int argc, luv_value* out) {
  luv_function_bc* fn;
  luv_result r;
  luv_value* argv;
  int i;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 0 || argc > vm->stack_top) return LUV_ERR_RUNTIME;
  argv = &vm->stack[vm->stack_top - argc];
  fn = luv_program_find_function(vm->prog, name);
  if (fn != LUV_NULL) {
    luv_value ret;
    if (vm->call_depth >= vm->max_call_depth) return LUV_ERR_LIMIT;
    for (i = 0; i < fn->paramc; i++) {
      luv_value av;
      av = (i < argc) ? argv[i] : luv_val_none();
      r = luv_runtime_set(&vm->rt, fn->params[i], av);
      if (r != LUV_OK) return r;
    }
    vm->stack_top -= argc;
    vm->call_depth++;
    r = vm_exec_bytecode(vm, &fn->body, &ret);
    vm->call_depth--;
    if (r != LUV_OK) return r;
    if (out != LUV_NULL) *out = ret;
    return vm_push(vm, ret);
  }
  r = luv_runtime_command(&vm->rt, name, argc, argv, out);
  if (r != LUV_OK) return r;
  vm->stack_top -= argc;
  return vm_push(vm, out != LUV_NULL ? *out : luv_val_none());
}

static luv_result vm_exec_bytecode(luv_vm* vm, luv_bytecode* bc, luv_value* out) {
  int pc;
  luv_int guard;
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  if (vm == LUV_NULL || bc == LUV_NULL || bc->code == LUV_NULL) return LUV_ERR_RUNTIME;
  pc = 0;
  guard = vm->loop_limit > 0 ? vm->loop_limit : LUV_DEFAULT_LOOP_LIMIT;
  while (pc >= 0 && pc < bc->count) {
    luv_bc_instr* ins;
    luv_value v;
    luv_value ret;
    ins = &bc->code[pc];
    guard--;
    if (guard < 0) return LUV_ERR_LIMIT;
    switch (ins->op) {
      case LUV_BC_NOP:
        pc++;
        break;
      case LUV_BC_PUSH:
        r = vm_push(vm, ins->value);
        if (r != LUV_OK) return r;
        pc++;
        break;
      case LUV_BC_LOAD:
        r = luv_runtime_get(&vm->rt, ins->name, &v);
        if (r == LUV_ERR_NOT_FOUND) v = luv_val_none();
        else if (r != LUV_OK) return r;
        r = vm_push(vm, v);
        if (r != LUV_OK) return r;
        pc++;
        break;
      case LUV_BC_STORE:
        r = vm_pop(vm, &v);
        if (r != LUV_OK) return r;
        r = luv_runtime_set(&vm->rt, ins->name, v);
        if (r != LUV_OK) return r;
        vm->last_result = v;
        pc++;
        break;
      case LUV_BC_STORE_PERSIST:
        r = vm_pop(vm, &v);
        if (r != LUV_OK) return r;
        r = luv_runtime_persist(&vm->rt, ins->name, v);
        if (r != LUV_OK) return r;
        vm->last_result = v;
        pc++;
        break;
      case LUV_BC_ADD:
      case LUV_BC_SUB:
      case LUV_BC_MUL:
      case LUV_BC_DIV:
      case LUV_BC_EQ:
      case LUV_BC_NEQ:
      case LUV_BC_LT:
      case LUV_BC_LTE:
      case LUV_BC_GT:
      case LUV_BC_GTE:
      case LUV_BC_AND:
      case LUV_BC_OR:
        r = vm_binary(vm, ins->op);
        if (r != LUV_OK) return r;
        pc++;
        break;
      case LUV_BC_NEG:
      case LUV_BC_NOT:
        r = vm_unary(vm, ins->op);
        if (r != LUV_OK) return r;
        pc++;
        break;
      case LUV_BC_JUMP:
        pc = ins->a;
        break;
      case LUV_BC_JUMP_FALSE:
        r = vm_pop(vm, &v);
        if (r != LUV_OK) return r;
        if (!luv_value_truthy(v)) pc = ins->a;
        else pc++;
        break;
      case LUV_BC_POP:
        r = vm_pop(vm, &v);
        if (r != LUV_OK) return r;
        vm->last_result = v;
        pc++;
        break;
      case LUV_BC_CALL:
        r = vm_call(vm, ins->name, ins->a, &ret);
        if (r != LUV_OK) return r;
        vm->last_result = ret;
        pc++;
        break;
      case LUV_BC_INPUT:
        r = luv_runtime_input(&vm->rt, ins->name, ins->aux, &v);
        if (r != LUV_OK) return r;
        r = vm_push(vm, v);
        if (r != LUV_OK) return r;
        pc++;
        break;
      case LUV_BC_RETURN:
        if (vm->stack_top > 0) r = vm_pop(vm, &v);
        else { v = luv_val_none(); r = LUV_OK; }
        if (r != LUV_OK) return r;
        vm->last_result = v;
        if (out != LUV_NULL) *out = v;
        return LUV_OK;
      case LUV_BC_HALT:
        if (out != LUV_NULL) *out = vm->last_result;
        return LUV_OK;
      default:
        return LUV_ERR_UNSUPPORTED;
    }
  }
  if (out != LUV_NULL) *out = vm->last_result;
  return LUV_OK;
}

LUV_API luv_result luv_vm_init(luv_vm* vm, void* mem, luv_size bytes, luv_vm_config cfg, luv_host host) {
  luv_result r;
  if (vm == LUV_NULL || mem == LUV_NULL) return LUV_ERR_RUNTIME;
  luv_memzero(vm, (luv_size)sizeof(luv_vm));
  luv_arena_init(&vm->arena, mem, bytes);
  vm->cfg = cfg;
  vm->stack_cap = cfg_default(cfg.stack_capacity, LUV_DEFAULT_STACK_CAP);
  vm->max_call_depth = cfg_default(cfg.call_depth, LUV_DEFAULT_CALL_DEPTH);
  vm->loop_limit = cfg.loop_limit > 0 ? cfg.loop_limit : LUV_DEFAULT_LOOP_LIMIT;
  vm->stack = (luv_value*)luv_arena_alloc_zero(&vm->arena, (luv_size)sizeof(luv_value) * (luv_size)vm->stack_cap, (luv_size)sizeof(void*));
  if (vm->stack == LUV_NULL) return LUV_ERR_OOM;
  r = luv_runtime_init(&vm->rt, &vm->arena, cfg_default(cfg.var_capacity, LUV_DEFAULT_VAR_CAP), cfg_default(cfg.registry_capacity, LUV_DEFAULT_REGISTRY_CAP), host);
  if (r != LUV_OK) return r;
  r = luv_stdlib_install(&vm->rt);
  if (r != LUV_OK) return r;
  vm->code_mark = luv_arena_mark(&vm->arena);
  vm->last_result = luv_val_none();
  return LUV_OK;
}

LUV_API void luv_vm_reset(luv_vm* vm) {
  if (vm == LUV_NULL) return;
  vm->stack_top = 0;
  vm->call_depth = 0;
  vm->last_result = luv_val_none();
  luv_runtime_clear_vars(&vm->rt);
  luv_arena_rewind(&vm->arena, vm->code_mark);
  vm->prog = LUV_NULL;
}

LUV_API luv_result luv_vm_load(luv_vm* vm, luv_program* prog) {
  luv_compiler c;
  luv_compile_config ccfg;
  luv_result r;
  if (vm == LUV_NULL || prog == LUV_NULL) return LUV_ERR_RUNTIME;
  luv_arena_rewind(&vm->arena, vm->code_mark);
  luv_runtime_clear_vars(&vm->rt);
  vm->stack_top = 0;
  vm->call_depth = 0;
  vm->last_result = luv_val_none();
  ccfg.bytecode_capacity = cfg_default(vm->cfg.bytecode_capacity, LUV_DEFAULT_BYTECODE_CAP);
  ccfg.function_capacity = cfg_default(vm->cfg.function_capacity, LUV_DEFAULT_FUNCTION_CAP);
  ccfg.event_capacity = cfg_default(vm->cfg.event_capacity, LUV_DEFAULT_EVENT_CAP);
  ccfg.symbol_capacity = cfg_default(vm->cfg.symbol_capacity, 128);
  luv_compiler_init(&c, &vm->arena, ccfg);
  r = luv_compile_program(&c, prog);
  if (r != LUV_OK) return r;
  vm->prog = prog;
  return LUV_OK;
}

LUV_API luv_result luv_vm_run(luv_vm* vm) {
  luv_value out;
  if (vm == LUV_NULL || vm->prog == LUV_NULL || !vm->prog->compiled) return LUV_ERR_RUNTIME;
  vm->stack_top = 0;
  vm->last_result = luv_val_none();
  return vm_exec_bytecode(vm, &vm->prog->main_bc, &out);
}

LUV_API luv_result luv_vm_emit(luv_vm* vm, luv_str event_sig) {
  luv_event_bc* ev;
  luv_value out;
  if (vm == LUV_NULL || vm->prog == LUV_NULL) return LUV_ERR_RUNTIME;
  ev = luv_program_find_event(vm->prog, event_sig);
  if (ev == LUV_NULL) return LUV_ERR_NOT_FOUND;
  vm->stack_top = 0;
  return vm_exec_bytecode(vm, &ev->body, &out);
}

LUV_API luv_result luv_vm_get(luv_vm* vm, luv_str name, luv_value* out) {
  if (vm == LUV_NULL) return LUV_ERR_RUNTIME;
  return luv_runtime_get(&vm->rt, name, out);
}

LUV_API luv_result luv_vm_set(luv_vm* vm, luv_str name, luv_value value) {
  if (vm == LUV_NULL) return LUV_ERR_RUNTIME;
  return luv_runtime_set(&vm->rt, name, value);
}
