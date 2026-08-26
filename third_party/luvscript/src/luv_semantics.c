#include "luvscript/luv_semantics.h"

static void sem_set_error(luv_diag* diag, luv_span sp, const char* detail) {
  luv_error_set(diag, LUV_ERR_PARSE, sp, luv_str_lit(detail));
}

static luv_result sem_put_unique(luv_symtab* symbols, luv_str name, luv_sym_kind kind, luv_span sp, luv_diag* diag) {
  luv_sym_entry* existing;
  luv_result r;
  if (symbols == LUV_NULL) return LUV_OK;
  r = luv_symtab_get(symbols, name, &existing);
  if (r == LUV_OK) {
    sem_set_error(diag, sp, "duplicate symbol");
    return LUV_ERR_PARSE;
  }
  if (r != LUV_ERR_NOT_FOUND) return r;
  r = luv_symtab_put(symbols, name, kind, luv_val_none(), -1);
  if (r != LUV_OK) luv_error_set(diag, r, sp, luv_str_lit("symbol capacity exhausted"));
  return r;
}

static luv_result sem_check_params(luv_stmt* fn, luv_diag* diag) {
  int i;
  int j;
  if (fn->as.func_decl.paramc > LUV_MAX_PARAMS) {
    sem_set_error(diag, fn->span, "too many parameters");
    return LUV_ERR_LIMIT;
  }
  for (i = 0; i < fn->as.func_decl.paramc; i++) {
    for (j = i + 1; j < fn->as.func_decl.paramc; j++) {
      if (luv_str_eq(fn->as.func_decl.params[i], fn->as.func_decl.params[j])) {
        sem_set_error(diag, fn->span, "duplicate parameter");
        return LUV_ERR_PARSE;
      }
    }
  }
  return LUV_OK;
}

static luv_result sem_check_stmt(luv_stmt* s, luv_symtab* symbols, luv_diag* diag) {
  luv_result r;
  if (s == LUV_NULL) return LUV_OK;
  switch (s->kind) {
    case LUV_STMT_FUNCTION:
      r = sem_put_unique(symbols, s->as.func_decl.name, LUV_SYM_FUNC, s->span, diag);
      if (r != LUV_OK) return r;
      r = sem_check_params(s, diag);
      if (r != LUV_OK) return r;
      return luv_semantics_check_block(s->as.func_decl.body, LUV_NULL, diag);
    case LUV_STMT_WHEN:
      if (s->as.when_stmt.is_event) {
        r = sem_put_unique(symbols, s->as.when_stmt.event_sig, LUV_SYM_EVENT, s->span, diag);
        if (r != LUV_OK) return r;
      }
      r = luv_semantics_check_block(s->as.when_stmt.then_body, LUV_NULL, diag);
      if (r != LUV_OK) return r;
      return luv_semantics_check_block(s->as.when_stmt.else_body, LUV_NULL, diag);
    case LUV_STMT_WHILE:
      return luv_semantics_check_block(s->as.while_stmt.body, LUV_NULL, diag);
    case LUV_STMT_REPEAT:
      return luv_semantics_check_block(s->as.repeat_stmt.body, LUV_NULL, diag);
    case LUV_STMT_FOR_EACH:
      return luv_semantics_check_block(s->as.for_each_stmt.body, LUV_NULL, diag);
    case LUV_STMT_SCREEN:
      return luv_semantics_check_block(s->as.screen_stmt.body, LUV_NULL, diag);
    default:
      break;
  }
  return LUV_OK;
}

LUV_API luv_result luv_semantics_check_block(luv_stmt* first, luv_symtab* symbols, luv_diag* diag) {
  luv_stmt* it;
  luv_result r;
  if (diag != LUV_NULL && diag->code != LUV_OK) return diag->code;
  it = first;
  while (it != LUV_NULL) {
    r = sem_check_stmt(it, symbols, diag);
    if (r != LUV_OK) return r;
    it = it->next;
  }
  return LUV_OK;
}

LUV_API luv_result luv_semantics_check_program(luv_program* prog, luv_symtab* symbols, luv_diag* diag) {
  if (prog == LUV_NULL) return LUV_ERR_RUNTIME;
  if (symbols != LUV_NULL) luv_symtab_clear(symbols);
  if (diag != LUV_NULL && diag->code == LUV_OK) {
    if (diag->span.line == 0) {
      diag->span.line = (luv_u32)1;
      diag->span.col = (luv_u32)1;
    }
  }
  return luv_semantics_check_block(prog->top, symbols, diag);
}
