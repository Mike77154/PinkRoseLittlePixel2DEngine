#include "luvscript/luv_compiler.h"
#include "luvscript/luv_semantics.h"

static int compile_default(int v, int d) {
  return v > 0 ? v : d;
}

static void comp_error(luv_compiler* c, luv_result code, luv_span sp, const char* detail) {
  if (c != LUV_NULL && c->diag.code == LUV_OK) {
    c->diag.code = code;
    c->diag.span = sp;
    c->diag.detail = luv_str_lit(detail);
  }
}

static luv_result emit_ir(luv_compiler* c, luv_ir* ir, luv_bc_instr ins, int* out_index) {
  luv_result r;
  r = luv_ir_emit_bc(ir, ins, out_index);
  if (r != LUV_OK) comp_error(c, r, ins.span, "bytecode capacity exhausted");
  return r;
}

static luv_str comp_temp_name(luv_compiler* c, luv_span sp) {
  char buf[32];
  char rev[16];
  int n;
  int r;
  int i;
  int pos;
  luv_str out;
  char* mem;
  n = c->temp_id++;
  pos = 0;
  buf[pos++] = '_'; buf[pos++] = '_'; buf[pos++] = 'l'; buf[pos++] = 'u'; buf[pos++] = 'v'; buf[pos++] = '_'; buf[pos++] = 't';
  r = 0;
  if (n == 0) rev[r++] = '0';
  while (n > 0 && r < 15) {
    rev[r++] = (char)('0' + (n % 10));
    n /= 10;
  }
  for (i = r - 1; i >= 0; i--) buf[pos++] = rev[i];
  mem = (char*)luv_arena_alloc(c->arena, (luv_size)pos + 1, 1);
  out.ptr = LUV_NULL;
  out.len = 0;
  if (mem == LUV_NULL) {
    comp_error(c, LUV_ERR_OOM, sp, "arena capacity exhausted");
    return out;
  }
  luv_memcpy(mem, buf, (luv_size)pos);
  mem[pos] = '\0';
  out.ptr = mem;
  out.len = (luv_size)pos;
  return out;
}

static luv_result compile_expr(luv_compiler* c, luv_ir* ir, luv_expr* e);
static luv_result compile_block(luv_compiler* c, luv_ir* ir, luv_stmt* s, luv_bool skip_decls);

static luv_bc_op bin_to_bc(luv_bin_op op) {
  switch (op) {
    case LUV_BIN_ADD: return LUV_BC_ADD;
    case LUV_BIN_SUB: return LUV_BC_SUB;
    case LUV_BIN_MUL: return LUV_BC_MUL;
    case LUV_BIN_DIV: return LUV_BC_DIV;
    case LUV_BIN_EQ: return LUV_BC_EQ;
    case LUV_BIN_NEQ: return LUV_BC_NEQ;
    case LUV_BIN_LT: return LUV_BC_LT;
    case LUV_BIN_LTE: return LUV_BC_LTE;
    case LUV_BIN_GT: return LUV_BC_GT;
    case LUV_BIN_GTE: return LUV_BC_GTE;
    case LUV_BIN_AND: return LUV_BC_AND;
    case LUV_BIN_OR: return LUV_BC_OR;
    default: break;
  }
  return LUV_BC_NOP;
}

static luv_result compile_expr(luv_compiler* c, luv_ir* ir, luv_expr* e) {
  luv_bc_instr ins;
  luv_result r;
  if (e == LUV_NULL) {
    ins = luv_bc_make(LUV_BC_PUSH, c->diag.span);
    ins.value = luv_val_none();
    return emit_ir(c, ir, ins, LUV_NULL);
  }
  switch (e->kind) {
    case LUV_EXPR_INT:
      ins = luv_bc_make(LUV_BC_PUSH, e->span);
      ins.value = luv_val_int(e->as.int_lit);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_FIXED:
      ins = luv_bc_make(LUV_BC_PUSH, e->span);
      ins.value = luv_val_fixed(e->as.fixed_lit);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_BOOL:
      ins = luv_bc_make(LUV_BC_PUSH, e->span);
      ins.value = luv_val_bool(e->as.bool_lit);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_STR:
      ins = luv_bc_make(LUV_BC_PUSH, e->span);
      ins.value = luv_val_str(e->as.str_lit);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_VAR:
      ins = luv_bc_make(LUV_BC_LOAD, e->span);
      ins.name = e->as.var_name;
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_UN:
      r = compile_expr(c, ir, e->as.un.a);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(e->as.un.op == LUV_UN_NEG ? LUV_BC_NEG : LUV_BC_NOT, e->span);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_BIN:
      r = compile_expr(c, ir, e->as.bin.a);
      if (r != LUV_OK) return r;
      r = compile_expr(c, ir, e->as.bin.b);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(bin_to_bc(e->as.bin.op), e->span);
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_EXPR_CALL:
      {
        luv_expr* it;
        it = e->as.call.args;
        while (it != LUV_NULL) {
          r = compile_expr(c, ir, it);
          if (r != LUV_OK) return r;
          it = it->next;
        }
        ins = luv_bc_make(LUV_BC_CALL, e->span);
        ins.name = e->as.call.name;
        ins.a = e->as.call.argc;
        return emit_ir(c, ir, ins, LUV_NULL);
      }
    default: break;
  }
  comp_error(c, LUV_ERR_UNSUPPORTED, e->span, "unsupported expression");
  return LUV_ERR_UNSUPPORTED;
}

static luv_result compile_call_and_pop(luv_compiler* c, luv_ir* ir, luv_span sp, luv_str name, luv_expr* args, int argc) {
  luv_expr* it;
  luv_bc_instr ins;
  luv_result r;
  it = args;
  while (it != LUV_NULL) {
    r = compile_expr(c, ir, it);
    if (r != LUV_OK) return r;
    it = it->next;
  }
  ins = luv_bc_make(LUV_BC_CALL, sp);
  ins.name = name;
  ins.a = argc;
  r = emit_ir(c, ir, ins, LUV_NULL);
  if (r != LUV_OK) return r;
  ins = luv_bc_make(LUV_BC_POP, sp);
  return emit_ir(c, ir, ins, LUV_NULL);
}

static luv_result compile_stmt(luv_compiler* c, luv_ir* ir, luv_stmt* s, luv_bool skip_decls) {
  luv_bc_instr ins;
  luv_result r;
  if (s == LUV_NULL) return LUV_OK;
  switch (s->kind) {
    case LUV_STMT_USE:
      ins = luv_bc_make(LUV_BC_PUSH, s->span);
      ins.value = luv_val_str(s->as.use_stmt.plugin);
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      return compile_call_and_pop(c, ir, s->span, luv_str_lit("use"), LUV_NULL, 1);
    case LUV_STMT_SET:
    case LUV_STMT_REMEMBER:
      r = compile_expr(c, ir, s->as.set_stmt.value);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(s->as.set_stmt.persistent ? LUV_BC_STORE_PERSIST : LUV_BC_STORE, s->span);
      ins.name = s->as.set_stmt.target;
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_STMT_OP:
      ins = luv_bc_make(LUV_BC_LOAD, s->span);
      ins.name = s->as.op_stmt.target;
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      r = compile_expr(c, ir, s->as.op_stmt.amount);
      if (r != LUV_OK) return r;
      if (s->as.op_stmt.op == LUV_OP_ADD || s->as.op_stmt.op == LUV_OP_INCREASE) ins = luv_bc_make(LUV_BC_ADD, s->span);
      else ins = luv_bc_make(LUV_BC_SUB, s->span);
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(LUV_BC_STORE, s->span);
      ins.name = s->as.op_stmt.target;
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_STMT_INPUT:
      ins = luv_bc_make(LUV_BC_INPUT, s->span);
      ins.name = s->as.input_stmt.name;
      ins.aux = s->as.input_stmt.type;
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(LUV_BC_STORE, s->span);
      ins.name = s->as.input_stmt.name;
      return emit_ir(c, ir, ins, LUV_NULL);
    case LUV_STMT_DO:
      return compile_call_and_pop(c, ir, s->span, s->as.do_stmt.func, s->as.do_stmt.args, s->as.do_stmt.argc);
    case LUV_STMT_FUNCTION:
      return LUV_OK;
    case LUV_STMT_WHEN:
      if (skip_decls && s->as.when_stmt.is_event) return LUV_OK;
      if (s->as.when_stmt.is_event) return LUV_OK;
      r = compile_expr(c, ir, s->as.when_stmt.cond);
      if (r != LUV_OK) return r;
      {
        int jf;
        int jend;
        ins = luv_bc_make(LUV_BC_JUMP_FALSE, s->span);
        ins.a = -1;
        r = emit_ir(c, ir, ins, &jf);
        if (r != LUV_OK) return r;
        r = compile_block(c, ir, s->as.when_stmt.then_body, skip_decls);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_JUMP, s->span);
        ins.a = -1;
        r = emit_ir(c, ir, ins, &jend);
        if (r != LUV_OK) return r;
        r = luv_ir_patch_jump(ir, jf, ir->count);
        if (r != LUV_OK) return r;
        r = compile_block(c, ir, s->as.when_stmt.else_body, skip_decls);
        if (r != LUV_OK) return r;
        return luv_ir_patch_jump(ir, jend, ir->count);
      }
    case LUV_STMT_WHILE:
      {
        int start;
        int jf2;
        start = ir->count;
        r = compile_expr(c, ir, s->as.while_stmt.cond);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_JUMP_FALSE, s->span);
        ins.a = -1;
        r = emit_ir(c, ir, ins, &jf2);
        if (r != LUV_OK) return r;
        r = compile_block(c, ir, s->as.while_stmt.body, skip_decls);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_JUMP, s->span);
        ins.a = start;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        return luv_ir_patch_jump(ir, jf2, ir->count);
      }
    case LUV_STMT_REPEAT:
      {
        luv_str temp;
        int start2;
        int jf3;
        temp = comp_temp_name(c, s->span);
        if (temp.ptr == LUV_NULL) return LUV_ERR_OOM;
        r = compile_expr(c, ir, s->as.repeat_stmt.count);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_STORE, s->span);
        ins.name = temp;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        start2 = ir->count;
        ins = luv_bc_make(LUV_BC_LOAD, s->span);
        ins.name = temp;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_PUSH, s->span);
        ins.value = luv_val_int(0);
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_GT, s->span);
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_JUMP_FALSE, s->span);
        ins.a = -1;
        r = emit_ir(c, ir, ins, &jf3);
        if (r != LUV_OK) return r;
        r = compile_block(c, ir, s->as.repeat_stmt.body, skip_decls);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_LOAD, s->span);
        ins.name = temp;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_PUSH, s->span);
        ins.value = luv_val_int(1);
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_SUB, s->span);
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_STORE, s->span);
        ins.name = temp;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        ins = luv_bc_make(LUV_BC_JUMP, s->span);
        ins.a = start2;
        r = emit_ir(c, ir, ins, LUV_NULL);
        if (r != LUV_OK) return r;
        return luv_ir_patch_jump(ir, jf3, ir->count);
      }
    case LUV_STMT_FOR_EACH:
      ins = luv_bc_make(LUV_BC_PUSH, s->span);
      ins.value = luv_val_str(s->as.for_each_stmt.var);
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(LUV_BC_PUSH, s->span);
      ins.value = luv_val_str(s->as.for_each_stmt.iterable);
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      return compile_call_and_pop(c, ir, s->span, luv_str_lit("for_each"), LUV_NULL, 2);
    case LUV_STMT_SCREEN:
      ins = luv_bc_make(LUV_BC_PUSH, s->span);
      ins.value = luv_val_str(s->as.screen_stmt.name);
      r = emit_ir(c, ir, ins, LUV_NULL);
      if (r != LUV_OK) return r;
      r = compile_call_and_pop(c, ir, s->span, luv_str_lit("screen"), LUV_NULL, 1);
      if (r != LUV_OK) return r;
      return compile_block(c, ir, s->as.screen_stmt.body, skip_decls);
    case LUV_STMT_COMMAND:
      return compile_call_and_pop(c, ir, s->span, s->as.cmd_stmt.verb, s->as.cmd_stmt.args, s->as.cmd_stmt.argc);
    case LUV_STMT_RETURN:
      r = compile_expr(c, ir, s->as.ret_stmt.value);
      if (r != LUV_OK) return r;
      ins = luv_bc_make(LUV_BC_RETURN, s->span);
      return emit_ir(c, ir, ins, LUV_NULL);
    default: break;
  }
  comp_error(c, LUV_ERR_UNSUPPORTED, s->span, "unsupported statement");
  return LUV_ERR_UNSUPPORTED;
}

static luv_result compile_block(luv_compiler* c, luv_ir* ir, luv_stmt* s, luv_bool skip_decls) {
  luv_stmt* it;
  luv_result r;
  it = s;
  while (it != LUV_NULL) {
    r = compile_stmt(c, ir, it, skip_decls);
    if (r != LUV_OK) return r;
    it = it->next;
  }
  return LUV_OK;
}

static luv_result compile_chunk(luv_compiler* c, luv_stmt* body, luv_bytecode* out_bc, luv_bool skip_decls) {
  luv_ir ir;
  luv_result r;
  luv_bc_instr ins;
  r = luv_ir_init(&ir, c->arena, compile_default(c->cfg.bytecode_capacity, LUV_DEFAULT_BYTECODE_CAP));
  if (r != LUV_OK) { comp_error(c, r, c->diag.span, "arena capacity exhausted"); return r; }
  r = compile_block(c, &ir, body, skip_decls);
  if (r != LUV_OK) return r;
  ins = luv_bc_make(LUV_BC_HALT, c->diag.span);
  r = emit_ir(c, &ir, ins, LUV_NULL);
  if (r != LUV_OK) return r;
  r = luv_bytecode_init(out_bc, c->arena, compile_default(c->cfg.bytecode_capacity, LUV_DEFAULT_BYTECODE_CAP));
  if (r != LUV_OK) { comp_error(c, r, c->diag.span, "arena capacity exhausted"); return r; }
  return luv_ir_to_bytecode(&ir, out_bc);
}

static void count_decls(luv_stmt* s, int* fnc, int* evc) {
  luv_stmt* it;
  it = s;
  while (it != LUV_NULL) {
    if (it->kind == LUV_STMT_FUNCTION) (*fnc)++;
    else if (it->kind == LUV_STMT_WHEN && it->as.when_stmt.is_event) (*evc)++;
    it = it->next;
  }
}

LUV_API void luv_compiler_init(luv_compiler* c, luv_arena* arena, luv_compile_config cfg) {
  if (c == LUV_NULL) return;
  luv_memzero(c, (luv_size)sizeof(luv_compiler));
  c->arena = arena;
  c->cfg = cfg;
  c->diag.code = LUV_OK;
  c->diag.span.line = 1;
  c->diag.span.col = 1;
  c->diag.detail = luv_str_lit("");
  c->temp_id = 0;
  (void)luv_symtab_init(&c->symbols, arena, compile_default(cfg.symbol_capacity, 128));
  (void)luv_polysym_init(&c->overloads, arena, compile_default(cfg.symbol_capacity, 128));
}

LUV_API luv_result luv_compile_program(luv_compiler* c, luv_program* prog) {
  int fnc;
  int evc;
  int fi;
  int ei;
  luv_stmt* it;
  luv_result r;
  if (c == LUV_NULL || prog == LUV_NULL) return LUV_ERR_RUNTIME;
  r = luv_semantics_check_program(prog, &c->symbols, &c->diag);
  if (r != LUV_OK) return r;
  fnc = 0;
  evc = 0;
  count_decls(prog->top, &fnc, &evc);
  prog->function_cap = compile_default(c->cfg.function_capacity, LUV_DEFAULT_FUNCTION_CAP);
  prog->event_cap = compile_default(c->cfg.event_capacity, LUV_DEFAULT_EVENT_CAP);
  if (fnc > prog->function_cap || evc > prog->event_cap) {
    comp_error(c, LUV_ERR_LIMIT, c->diag.span, "function or event capacity exhausted");
    return LUV_ERR_LIMIT;
  }
  prog->functions = (luv_function_bc*)luv_arena_alloc_zero(c->arena, (luv_size)sizeof(luv_function_bc) * (luv_size)prog->function_cap, (luv_size)sizeof(void*));
  prog->events = (luv_event_bc*)luv_arena_alloc_zero(c->arena, (luv_size)sizeof(luv_event_bc) * (luv_size)prog->event_cap, (luv_size)sizeof(void*));
  if (prog->functions == LUV_NULL || prog->events == LUV_NULL) {
    comp_error(c, LUV_ERR_OOM, c->diag.span, "arena capacity exhausted");
    return LUV_ERR_OOM;
  }
  fi = 0;
  ei = 0;
  it = prog->top;
  while (it != LUV_NULL) {
    if (it->kind == LUV_STMT_FUNCTION) {
      prog->functions[fi].name = it->as.func_decl.name;
      prog->functions[fi].params = it->as.func_decl.params;
      prog->functions[fi].paramc = it->as.func_decl.paramc;
      (void)luv_symtab_put(&c->symbols, it->as.func_decl.name, LUV_SYM_FUNC, luv_val_none(), fi);
      fi++;
    } else if (it->kind == LUV_STMT_WHEN && it->as.when_stmt.is_event) {
      prog->events[ei].name = it->as.when_stmt.event_sig;
      (void)luv_symtab_put(&c->symbols, it->as.when_stmt.event_sig, LUV_SYM_EVENT, luv_val_none(), ei);
      ei++;
    }
    it = it->next;
  }
  prog->function_count = fi;
  prog->event_count = ei;
  fi = 0;
  ei = 0;
  it = prog->top;
  while (it != LUV_NULL) {
    if (it->kind == LUV_STMT_FUNCTION) {
      r = compile_chunk(c, it->as.func_decl.body, &prog->functions[fi].body, LUV_FALSE);
      if (r != LUV_OK) return r;
      fi++;
    } else if (it->kind == LUV_STMT_WHEN && it->as.when_stmt.is_event) {
      r = compile_chunk(c, it->as.when_stmt.then_body, &prog->events[ei].body, LUV_FALSE);
      if (r != LUV_OK) return r;
      ei++;
    }
    it = it->next;
  }
  r = compile_chunk(c, prog->top, &prog->main_bc, LUV_TRUE);
  if (r != LUV_OK) return r;
  prog->compiled = LUV_TRUE;
  return LUV_OK;
}
