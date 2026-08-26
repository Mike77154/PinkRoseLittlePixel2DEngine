#include "luvscript/luv_ast.h"

LUV_API luv_expr* luv_ast_new_expr(luv_arena* arena, luv_expr_kind kind, luv_span sp) {
  luv_expr* e;
  e = (luv_expr*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_expr), (luv_size)sizeof(void*));
  if (e == LUV_NULL) return LUV_NULL;
  e->kind = kind;
  e->span = sp;
  return e;
}

LUV_API luv_stmt* luv_ast_new_stmt(luv_arena* arena, luv_stmt_kind kind, luv_span sp) {
  luv_stmt* s;
  s = (luv_stmt*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_stmt), (luv_size)sizeof(void*));
  if (s == LUV_NULL) return LUV_NULL;
  s->kind = kind;
  s->span = sp;
  return s;
}

LUV_API luv_size luv_ast_count_stmts(luv_stmt* first) {
  luv_size n;
  luv_stmt* it;
  n = 0;
  it = first;
  while (it != LUV_NULL) {
    n++;
    it = it->next;
  }
  return n;
}
