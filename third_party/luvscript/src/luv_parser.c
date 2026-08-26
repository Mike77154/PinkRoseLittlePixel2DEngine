#include "luvscript/luv_parser.h"

typedef struct luv_parser_state {
  luv_context* ctx;
  luv_lexer lx;
  luv_token cur;
} luv_parser_state;

static void parser_error(luv_parser_state* p, luv_result code, luv_span sp, const char* detail) {
  if (p->ctx != LUV_NULL && p->ctx->diag.code == LUV_OK) {
    p->ctx->diag.code = code;
    p->ctx->diag.span = sp;
    p->ctx->diag.detail = luv_str_lit(detail);
  }
}

static void parser_next(luv_parser_state* p) {
  p->cur = luv_lexer_next(&p->lx);
}

static luv_bool parser_match(luv_parser_state* p, luv_tok_kind k) {
  if (p->cur.kind == k) {
    parser_next(p);
    return LUV_TRUE;
  }
  return LUV_FALSE;
}

static void parser_skip_newlines(luv_parser_state* p) {
  while (p->cur.kind == LUV_TOK_NEWLINE) parser_next(p);
}

static luv_bool parser_is_stop(luv_tok_kind k) {
  return (luv_bool)(k == LUV_TOK_EOF || k == LUV_TOK_NEWLINE || k == LUV_TOK_COMMA || k == LUV_TOK_RPAREN || k == LUV_KW_ELSE || k == LUV_KW_END);
}

static void parser_consume_line_end(luv_parser_state* p) {
  if (p->cur.kind == LUV_TOK_COLON) parser_next(p);
  if (p->cur.kind == LUV_TOK_NEWLINE) parser_skip_newlines(p);
}

static luv_expr* parse_expr(luv_parser_state* p, int min_prec);
static luv_stmt* parse_statement(luv_parser_state* p);
static luv_stmt* parse_block(luv_parser_state* p, luv_tok_kind a, luv_tok_kind b);

static luv_str parser_copy_lower(luv_parser_state* p, luv_str s) {
  luv_str out;
  out = luv_arena_copy_str_lower(&p->ctx->arena, s);
  if (s.len != 0 && out.ptr == LUV_NULL) parser_error(p, LUV_ERR_OOM, p->cur.span, "arena capacity exhausted");
  return out;
}

static luv_str parser_join_dot(luv_parser_state* p, luv_str left, luv_str right) {
  char* mem;
  luv_str out;
  out.ptr = LUV_NULL;
  out.len = 0;
  mem = (char*)luv_arena_alloc(&p->ctx->arena, left.len + right.len + 2, 1);
  if (mem == LUV_NULL) {
    parser_error(p, LUV_ERR_OOM, p->cur.span, "arena capacity exhausted");
    return out;
  }
  if (left.len > 0) luv_memcpy(mem, left.ptr, left.len);
  mem[left.len] = '.';
  if (right.len > 0) luv_memcpy(mem + left.len + 1, right.ptr, right.len);
  mem[left.len + 1 + right.len] = '\0';
  out.ptr = mem;
  out.len = left.len + 1 + right.len;
  return out;
}

static luv_bool parser_can_be_name(luv_tok_kind k) {
  return (luv_bool)(k == LUV_TOK_IDENT || k == LUV_KW_TRUE || k == LUV_KW_FALSE);
}

static luv_str parse_ident_chain(luv_parser_state* p) {
  luv_str name;
  luv_str part;
  if (!parser_can_be_name(p->cur.kind)) {
    parser_error(p, LUV_ERR_PARSE, p->cur.span, "expected identifier");
    return luv_str_lit("");
  }
  name = parser_copy_lower(p, p->cur.lexeme);
  parser_next(p);
  while (p->cur.kind == LUV_TOK_DOT) {
    parser_next(p);
    if (!parser_can_be_name(p->cur.kind)) {
      parser_error(p, LUV_ERR_PARSE, p->cur.span, "expected identifier after dot");
      return name;
    }
    part = parser_copy_lower(p, p->cur.lexeme);
    name = parser_join_dot(p, name, part);
    parser_next(p);
  }
  return name;
}

static luv_str parse_name_or_string(luv_parser_state* p) {
  luv_str s;
  if (p->cur.kind == LUV_TOK_STRING) {
    s = p->cur.lexeme;
    parser_next(p);
    return s;
  }
  return parse_ident_chain(p);
}

static int tok_prec(luv_tok_kind k) {
  switch (k) {
    case LUV_KW_OR: return 1;
    case LUV_KW_AND: return 2;
    case LUV_TOK_EQEQ:
    case LUV_TOK_NEQ: return 3;
    case LUV_TOK_LT:
    case LUV_TOK_LTE:
    case LUV_TOK_GT:
    case LUV_TOK_GTE: return 4;
    case LUV_TOK_PLUS:
    case LUV_TOK_MINUS: return 5;
    case LUV_TOK_STAR:
    case LUV_TOK_SLASH: return 6;
    default: break;
  }
  return 0;
}

static luv_bin_op tok_bin(luv_tok_kind k) {
  switch (k) {
    case LUV_TOK_PLUS: return LUV_BIN_ADD;
    case LUV_TOK_MINUS: return LUV_BIN_SUB;
    case LUV_TOK_STAR: return LUV_BIN_MUL;
    case LUV_TOK_SLASH: return LUV_BIN_DIV;
    case LUV_TOK_EQEQ: return LUV_BIN_EQ;
    case LUV_TOK_NEQ: return LUV_BIN_NEQ;
    case LUV_TOK_LT: return LUV_BIN_LT;
    case LUV_TOK_LTE: return LUV_BIN_LTE;
    case LUV_TOK_GT: return LUV_BIN_GT;
    case LUV_TOK_GTE: return LUV_BIN_GTE;
    case LUV_KW_AND: return LUV_BIN_AND;
    case LUV_KW_OR: return LUV_BIN_OR;
    default: break;
  }
  return LUV_BIN_ADD;
}

static luv_expr* parse_arg_list_paren(luv_parser_state* p, int* out_argc) {
  luv_expr* head;
  luv_expr* tail;
  int argc;
  head = LUV_NULL;
  tail = LUV_NULL;
  argc = 0;
  if (out_argc != LUV_NULL) *out_argc = 0;
  if (!parser_match(p, LUV_TOK_LPAREN)) return LUV_NULL;
  while (p->cur.kind != LUV_TOK_EOF && p->cur.kind != LUV_TOK_RPAREN) {
    luv_expr* e;
    e = parse_expr(p, 1);
    if (e == LUV_NULL) break;
    if (tail == LUV_NULL) head = e;
    else tail->next = e;
    tail = e;
    argc++;
    if (p->cur.kind == LUV_TOK_COMMA) parser_next(p);
    else break;
  }
  if (!parser_match(p, LUV_TOK_RPAREN)) parser_error(p, LUV_ERR_PARSE, p->cur.span, "expected ')'");
  if (out_argc != LUV_NULL) *out_argc = argc;
  return head;
}

static luv_expr* parse_primary(luv_parser_state* p) {
  luv_expr* e;
  luv_span sp;
  luv_str name;
  sp = p->cur.span;
  if (p->cur.kind == LUV_TOK_NUMBER) {
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_INT, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.int_lit = p->cur.int_value;
    parser_next(p);
    return e;
  }
  if (p->cur.kind == LUV_TOK_FIXED) {
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_FIXED, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.fixed_lit = p->cur.fixed_value;
    parser_next(p);
    return e;
  }
  if (p->cur.kind == LUV_TOK_STRING) {
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_STR, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.str_lit = p->cur.lexeme;
    parser_next(p);
    return e;
  }
  if (p->cur.kind == LUV_KW_TRUE || p->cur.kind == LUV_KW_FALSE) {
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_BOOL, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.bool_lit = (luv_bool)(p->cur.kind == LUV_KW_TRUE);
    parser_next(p);
    return e;
  }
  if (p->cur.kind == LUV_TOK_IDENT) {
    name = parse_ident_chain(p);
    if (p->cur.kind == LUV_TOK_LPAREN) {
      int argc;
      e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_CALL, sp);
      if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
      e->as.call.name = name;
      e->as.call.args = parse_arg_list_paren(p, &argc);
      e->as.call.argc = argc;
      return e;
    }
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_VAR, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.var_name = name;
    return e;
  }
  if (parser_match(p, LUV_TOK_LPAREN)) {
    e = parse_expr(p, 1);
    if (!parser_match(p, LUV_TOK_RPAREN)) parser_error(p, LUV_ERR_PARSE, p->cur.span, "expected ')'");
    return e;
  }
  parser_error(p, LUV_ERR_PARSE, p->cur.span, "expected expression");
  return LUV_NULL;
}

static luv_expr* parse_unary(luv_parser_state* p) {
  luv_expr* e;
  luv_span sp;
  if (p->cur.kind == LUV_TOK_MINUS || p->cur.kind == LUV_KW_NOT) {
    luv_tok_kind op;
    op = p->cur.kind;
    sp = p->cur.span;
    parser_next(p);
    e = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_UN, sp);
    if (e == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
    e->as.un.op = (op == LUV_TOK_MINUS) ? LUV_UN_NEG : LUV_UN_NOT;
    e->as.un.a = parse_unary(p);
    return e;
  }
  return parse_primary(p);
}

static luv_expr* parse_expr(luv_parser_state* p, int min_prec) {
  luv_expr* left;
  left = parse_unary(p);
  while (left != LUV_NULL && !parser_is_stop(p->cur.kind)) {
    int prec;
    luv_tok_kind op_tok;
    luv_expr* right;
    luv_expr* bin;
    luv_span sp;
    prec = tok_prec(p->cur.kind);
    if (prec < min_prec || prec == 0) break;
    op_tok = p->cur.kind;
    sp = p->cur.span;
    parser_next(p);
    right = parse_expr(p, prec + 1);
    if (right == LUV_NULL) return left;
    bin = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_BIN, sp);
    if (bin == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return left; }
    bin->as.bin.op = tok_bin(op_tok);
    bin->as.bin.a = left;
    bin->as.bin.b = right;
    left = bin;
  }
  return left;
}

static luv_expr* parse_args_until_eol(luv_parser_state* p, int* out_argc) {
  luv_expr* head;
  luv_expr* tail;
  int argc;
  head = LUV_NULL;
  tail = LUV_NULL;
  argc = 0;
  if (out_argc != LUV_NULL) *out_argc = 0;
  while (!parser_is_stop(p->cur.kind)) {
    luv_expr* e;
    e = parse_expr(p, 1);
    if (e == LUV_NULL) break;
    if (tail == LUV_NULL) head = e;
    else tail->next = e;
    tail = e;
    argc++;
    if (p->cur.kind == LUV_TOK_COMMA) parser_next(p);
  }
  if (out_argc != LUV_NULL) *out_argc = argc;
  return head;
}

static luv_stmt* parse_simple_command(luv_parser_state* p, luv_str verb, luv_span sp) {
  luv_stmt* s;
  int argc;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_COMMAND, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.cmd_stmt.verb = verb;
  s->as.cmd_stmt.args = parse_args_until_eol(p, &argc);
  s->as.cmd_stmt.argc = argc;
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_set_like(luv_parser_state* p, luv_bool persistent, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, persistent ? LUV_STMT_REMEMBER : LUV_STMT_SET, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.set_stmt.persistent = persistent;
  s->as.set_stmt.target = parse_ident_chain(p);
  if (p->cur.kind == LUV_TOK_EQ || p->cur.kind == LUV_KW_TO) parser_next(p);
  s->as.set_stmt.value = parse_expr(p, 1);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_op_stmt(luv_parser_state* p, luv_op_kind op, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_OP, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.op_stmt.op = op;
  if (op == LUV_OP_ADD || op == LUV_OP_SUBTRACT) {
    s->as.op_stmt.amount = parse_expr(p, 1);
    if (p->cur.kind == LUV_KW_TO || p->cur.kind == LUV_KW_FROM) parser_next(p);
    s->as.op_stmt.target = parse_ident_chain(p);
  } else {
    s->as.op_stmt.target = parse_ident_chain(p);
    if (p->cur.kind == LUV_KW_BY) {
      parser_next(p);
      s->as.op_stmt.amount = parse_expr(p, 1);
    } else {
      luv_expr* one;
      one = luv_ast_new_expr(&p->ctx->arena, LUV_EXPR_INT, sp);
      if (one == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return s; }
      one->as.int_lit = 1;
      s->as.op_stmt.amount = one;
    }
  }
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_input_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_INPUT, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.input_stmt.name = parse_ident_chain(p);
  if (p->cur.kind == LUV_KW_AS) parser_next(p);
  if (!parser_is_stop(p->cur.kind)) s->as.input_stmt.type = parse_name_or_string(p);
  else s->as.input_stmt.type = luv_str_lit("value");
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_do_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  int argc;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_DO, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.do_stmt.func = parse_ident_chain(p);
  s->as.do_stmt.args = parse_args_until_eol(p, &argc);
  s->as.do_stmt.argc = argc;
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_function_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  luv_str* params;
  int paramc;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_FUNCTION, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.func_decl.name = parse_ident_chain(p);
  params = (luv_str*)luv_arena_alloc_zero(&p->ctx->arena, (luv_size)sizeof(luv_str) * (luv_size)LUV_MAX_PARAMS, (luv_size)sizeof(void*));
  if (params == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return s; }
  paramc = 0;
  while (!parser_is_stop(p->cur.kind)) {
    if (paramc >= LUV_MAX_PARAMS) { parser_error(p, LUV_ERR_LIMIT, p->cur.span, "too many parameters"); break; }
    params[paramc] = parse_ident_chain(p);
    paramc++;
    if (p->cur.kind == LUV_TOK_COMMA) parser_next(p);
  }
  s->as.func_decl.params = params;
  s->as.func_decl.paramc = paramc;
  parser_consume_line_end(p);
  s->as.func_decl.body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
  if (p->cur.kind == LUV_KW_END) parser_next(p);
  parser_consume_line_end(p);
  return s;
}

static luv_bool expr_is_event_sig(luv_expr* e, luv_str* out) {
  if (out != LUV_NULL) *out = luv_str_lit("");
  if (e == LUV_NULL) return LUV_FALSE;
  if (e->kind == LUV_EXPR_STR) {
    if (out != LUV_NULL) *out = e->as.str_lit;
    return LUV_TRUE;
  }
  if (e->kind == LUV_EXPR_VAR) {
    if (out != LUV_NULL) *out = e->as.var_name;
    return LUV_TRUE;
  }
  return LUV_FALSE;
}

static luv_stmt* parse_when_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  luv_str sig;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_WHEN, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.when_stmt.cond = parse_expr(p, 1);
  s->as.when_stmt.is_event = expr_is_event_sig(s->as.when_stmt.cond, &sig);
  s->as.when_stmt.event_sig = sig;
  parser_consume_line_end(p);
  s->as.when_stmt.then_body = parse_block(p, LUV_KW_ELSE, LUV_KW_END);
  if (p->cur.kind == LUV_KW_ELSE) {
    parser_next(p);
    parser_consume_line_end(p);
    s->as.when_stmt.else_body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
  }
  if (p->cur.kind == LUV_KW_END) parser_next(p);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_while_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_WHILE, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.while_stmt.cond = parse_expr(p, 1);
  parser_consume_line_end(p);
  s->as.while_stmt.body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
  if (p->cur.kind == LUV_KW_END) parser_next(p);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_repeat_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_REPEAT, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.repeat_stmt.count = parse_expr(p, 1);
  parser_consume_line_end(p);
  s->as.repeat_stmt.body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
  if (p->cur.kind == LUV_KW_END) parser_next(p);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_for_each_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_FOR_EACH, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  if (p->cur.kind == LUV_KW_EACH) parser_next(p);
  s->as.for_each_stmt.var = parse_ident_chain(p);
  if (p->cur.kind == LUV_KW_IN) parser_next(p);
  s->as.for_each_stmt.iterable = parse_name_or_string(p);
  parser_consume_line_end(p);
  s->as.for_each_stmt.body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
  if (p->cur.kind == LUV_KW_END) parser_next(p);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_screen_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_SCREEN, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.screen_stmt.name = parse_name_or_string(p);
  parser_consume_line_end(p);
  if (p->cur.kind != LUV_TOK_EOF && p->cur.kind != LUV_KW_END && p->cur.kind != LUV_KW_ELSE) {
    s->as.screen_stmt.body = parse_block(p, LUV_KW_END, LUV_TOK_EOF);
    if (p->cur.kind == LUV_KW_END) parser_next(p);
    parser_consume_line_end(p);
  }
  return s;
}

static luv_stmt* parse_return_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_RETURN, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  if (!parser_is_stop(p->cur.kind)) s->as.ret_stmt.value = parse_expr(p, 1);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_use_stmt(luv_parser_state* p, luv_span sp) {
  luv_stmt* s;
  s = luv_ast_new_stmt(&p->ctx->arena, LUV_STMT_USE, sp);
  if (s == LUV_NULL) { parser_error(p, LUV_ERR_OOM, sp, "arena capacity exhausted"); return LUV_NULL; }
  s->as.use_stmt.plugin = parse_name_or_string(p);
  parser_consume_line_end(p);
  return s;
}

static luv_stmt* parse_statement(luv_parser_state* p) {
  luv_span sp;
  luv_str verb;
  sp = p->cur.span;
  switch (p->cur.kind) {
    case LUV_KW_USE: parser_next(p); return parse_use_stmt(p, sp);
    case LUV_KW_SET: parser_next(p); return parse_set_like(p, LUV_FALSE, sp);
    case LUV_KW_REMEMBER: parser_next(p); return parse_set_like(p, LUV_TRUE, sp);
    case LUV_KW_ADD: parser_next(p); return parse_op_stmt(p, LUV_OP_ADD, sp);
    case LUV_KW_SUBTRACT: parser_next(p); return parse_op_stmt(p, LUV_OP_SUBTRACT, sp);
    case LUV_KW_INCREASE: parser_next(p); return parse_op_stmt(p, LUV_OP_INCREASE, sp);
    case LUV_KW_DECREASE: parser_next(p); return parse_op_stmt(p, LUV_OP_DECREASE, sp);
    case LUV_KW_INPUT: parser_next(p); return parse_input_stmt(p, sp);
    case LUV_KW_DO: parser_next(p); return parse_do_stmt(p, sp);
    case LUV_KW_FUNCTION: parser_next(p); return parse_function_stmt(p, sp);
    case LUV_KW_WHEN: parser_next(p); return parse_when_stmt(p, sp);
    case LUV_KW_WHILE: parser_next(p); return parse_while_stmt(p, sp);
    case LUV_KW_REPEAT: parser_next(p); return parse_repeat_stmt(p, sp);
    case LUV_KW_FOR: parser_next(p); return parse_for_each_stmt(p, sp);
    case LUV_KW_SCREEN: parser_next(p); return parse_screen_stmt(p, sp);
    case LUV_KW_CREATE: parser_next(p); return parse_simple_command(p, luv_str_lit("create"), sp);
    case LUV_KW_DESTROY: parser_next(p); return parse_simple_command(p, luv_str_lit("destroy"), sp);
    case LUV_KW_SHOW: parser_next(p); return parse_simple_command(p, luv_str_lit("show"), sp);
    case LUV_KW_HIDE: parser_next(p); return parse_simple_command(p, luv_str_lit("hide"), sp);
    case LUV_KW_GO:
      parser_next(p);
      if (p->cur.kind == LUV_KW_TO) parser_next(p);
      return parse_simple_command(p, luv_str_lit("go_to"), sp);
    case LUV_KW_RETURN: parser_next(p); return parse_return_stmt(p, sp);
    case LUV_TOK_IDENT:
      verb = parse_ident_chain(p);
      return parse_simple_command(p, verb, sp);
    default: break;
  }
  parser_error(p, LUV_ERR_PARSE, p->cur.span, "unexpected token");
  parser_next(p);
  return LUV_NULL;
}

static luv_stmt* parse_block(luv_parser_state* p, luv_tok_kind a, luv_tok_kind b) {
  luv_stmt* head;
  luv_stmt* tail;
  head = LUV_NULL;
  tail = LUV_NULL;
  parser_skip_newlines(p);
  while (p->cur.kind != LUV_TOK_EOF && p->cur.kind != a && p->cur.kind != b) {
    luv_stmt* s;
    s = parse_statement(p);
    if (s != LUV_NULL) {
      if (tail == LUV_NULL) head = s;
      else tail->next = s;
      tail = s;
    }
    if (p->ctx->diag.code != LUV_OK) break;
    parser_skip_newlines(p);
  }
  return head;
}

LUV_API void luv_init(luv_context* ctx, void* mem, luv_size bytes) {
  if (ctx == LUV_NULL) return;
  luv_arena_init(&ctx->arena, mem, bytes);
  ctx->diag.code = LUV_OK;
  ctx->diag.span.offset = 0;
  ctx->diag.span.line = 1;
  ctx->diag.span.col = 1;
  ctx->diag.detail = luv_str_lit("");
}

LUV_API luv_result luv_parse(luv_context* ctx, const char* src, luv_size src_len, luv_program** out_prog) {
  luv_parser_state p;
  luv_program* prog;
  if (out_prog != LUV_NULL) *out_prog = LUV_NULL;
  if (ctx == LUV_NULL || src == LUV_NULL || out_prog == LUV_NULL) return LUV_ERR_RUNTIME;
  ctx->diag.code = LUV_OK;
  ctx->diag.detail = luv_str_lit("");
  luv_lexer_init(&p.lx, src, src_len, &ctx->diag);
  p.ctx = ctx;
  parser_next(&p);
  prog = (luv_program*)luv_arena_alloc_zero(&ctx->arena, (luv_size)sizeof(luv_program), (luv_size)sizeof(void*));
  if (prog == LUV_NULL) {
    ctx->diag.code = LUV_ERR_OOM;
    ctx->diag.detail = luv_str_lit("arena capacity exhausted");
    return LUV_ERR_OOM;
  }
  luv_program_init(prog);
  prog->top = parse_block(&p, LUV_TOK_EOF, LUV_TOK_EOF);
  if (ctx->diag.code != LUV_OK) return ctx->diag.code;
  *out_prog = prog;
  return LUV_OK;
}
