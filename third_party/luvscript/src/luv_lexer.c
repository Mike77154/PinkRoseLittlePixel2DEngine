#include "luvscript/luv_lexer.h"

static luv_u8 lx_peek(luv_lexer* lx) {
  if (lx->i >= lx->len) return (luv_u8)0;
  return (luv_u8)lx->src[lx->i];
}

static luv_u8 lx_peek2(luv_lexer* lx) {
  if (lx->i + 1 >= lx->len) return (luv_u8)0;
  return (luv_u8)lx->src[lx->i + 1];
}

static luv_u8 lx_next(luv_lexer* lx) {
  luv_u8 c;
  c = lx_peek(lx);
  if (c == (luv_u8)0) return c;
  lx->i++;
  if (c == (luv_u8)'\n') {
    lx->line++;
    lx->col = 1;
  } else {
    lx->col++;
  }
  return c;
}

static luv_token lx_tok(luv_tok_kind kind, luv_span sp, const char* start, luv_size len) {
  luv_token t;
  t.kind = kind;
  t.span = sp;
  t.lexeme.ptr = start;
  t.lexeme.len = len;
  t.int_value = 0;
  t.fixed_value = 0;
  return t;
}

static luv_span lx_span(luv_lexer* lx) {
  luv_span sp;
  sp.offset = (luv_u32)lx->i;
  sp.line = lx->line;
  sp.col = lx->col;
  return sp;
}

static void lx_diag(luv_lexer* lx, luv_result code, luv_span sp, const char* detail) {
  if (lx->diag != LUV_NULL && lx->diag->code == LUV_OK) {
    lx->diag->code = code;
    lx->diag->span = sp;
    lx->diag->detail = luv_str_lit(detail);
  }
}

static void lx_skip_ws_comments(luv_lexer* lx) {
  luv_bool again;
  again = LUV_TRUE;
  while (again) {
    again = LUV_FALSE;
    while (luv_ascii_is_space(lx_peek(lx))) (void)lx_next(lx);
    if (lx_peek(lx) == (luv_u8)'#') {
      while (lx_peek(lx) != (luv_u8)0 && lx_peek(lx) != (luv_u8)'\n') (void)lx_next(lx);
      again = LUV_TRUE;
    } else if (lx_peek(lx) == (luv_u8)'/' && lx_peek2(lx) == (luv_u8)'/') {
      while (lx_peek(lx) != (luv_u8)0 && lx_peek(lx) != (luv_u8)'\n') (void)lx_next(lx);
      again = LUV_TRUE;
    }
  }
}

static luv_int lx_parse_int(luv_str s) {
  luv_int v;
  luv_size i;
  v = 0;
  for (i = 0; i < s.len; i++) {
    if (luv_ascii_is_digit((luv_u8)s.ptr[i])) v = (v * 10) + (luv_int)(s.ptr[i] - '0');
  }
  return v;
}

static luv_token lx_number(luv_lexer* lx, luv_span sp, const char* start) {
  luv_size start_i;
  luv_size whole_len;
  luv_size frac_len;
  luv_int whole;
  luv_int frac;
  luv_int scale;
  luv_str ws;
  luv_str fs;
  luv_token t;
  start_i = (luv_size)(start - lx->src);
  while (luv_ascii_is_digit(lx_peek(lx))) (void)lx_next(lx);
  whole_len = lx->i - start_i;
  if (lx_peek(lx) == (luv_u8)'.' && luv_ascii_is_digit(lx_peek2(lx))) {
    (void)lx_next(lx);
    frac_len = 0;
    while (luv_ascii_is_digit(lx_peek(lx))) {
      (void)lx_next(lx);
      frac_len++;
    }
    ws = luv_str_make(start, whole_len);
    fs = luv_str_make(start + whole_len + 1, frac_len);
    whole = lx_parse_int(ws);
    frac = lx_parse_int(fs);
    scale = 1;
    while (frac_len > 0) {
      scale *= 10;
      frac_len--;
    }
    t = lx_tok(LUV_TOK_FIXED, sp, start, lx->i - start_i);
    t.fixed_value = luv_fixed_from_parts(whole, frac, scale, LUV_FALSE);
    return t;
  }
  t = lx_tok(LUV_TOK_NUMBER, sp, start, whole_len);
  t.int_value = lx_parse_int(t.lexeme);
  return t;
}

LUV_API void luv_lexer_init(luv_lexer* lx, const char* src, luv_size len, luv_diag* diag) {
  if (lx == LUV_NULL) return;
  lx->src = src;
  lx->len = (len == 0 && src != LUV_NULL) ? luv_strlen(src) : len;
  lx->i = 0;
  lx->line = 1;
  lx->col = 1;
  lx->diag = diag;
}

LUV_API luv_token luv_lexer_next(luv_lexer* lx) {
  luv_span sp;
  const char* start;
  luv_u8 c;
  luv_size start_i;
  luv_token t;
  if (lx == LUV_NULL || lx->src == LUV_NULL) return lx_tok(LUV_TOK_EOF, lx_span(lx), LUV_NULL, 0);
  lx_skip_ws_comments(lx);
  sp = lx_span(lx);
  start = lx->src + lx->i;
  start_i = lx->i;
  c = lx_peek(lx);
  if (c == (luv_u8)0) return lx_tok(LUV_TOK_EOF, sp, start, 0);
  if (c == (luv_u8)'\n') {
    (void)lx_next(lx);
    return lx_tok(LUV_TOK_NEWLINE, sp, start, 1);
  }
  if (luv_ascii_is_digit(c)) return lx_number(lx, sp, start);
  if (luv_ascii_is_alpha(c)) {
    while (luv_ascii_is_alnum(lx_peek(lx))) (void)lx_next(lx);
    t = lx_tok(LUV_TOK_IDENT, sp, start, lx->i - start_i);
    t.kind = luv_keyword_kind(t.lexeme);
    return t;
  }
  if (c == (luv_u8)'"' || c == (luv_u8)'\'') {
    luv_u8 quote;
    quote = c;
    (void)lx_next(lx);
    start = lx->src + lx->i;
    start_i = lx->i;
    while (lx_peek(lx) != (luv_u8)0 && lx_peek(lx) != quote && lx_peek(lx) != (luv_u8)'\n') {
      if (lx_peek(lx) == (luv_u8)'\\' && lx_peek2(lx) != (luv_u8)0) (void)lx_next(lx);
      (void)lx_next(lx);
    }
    if (lx_peek(lx) != quote) {
      lx_diag(lx, LUV_ERR_LEX, sp, "unterminated string");
      return lx_tok(LUV_TOK_STRING, sp, start, lx->i - start_i);
    }
    t = lx_tok(LUV_TOK_STRING, sp, start, lx->i - start_i);
    (void)lx_next(lx);
    return t;
  }
  (void)lx_next(lx);
  switch (c) {
    case (luv_u8)'(': return lx_tok(LUV_TOK_LPAREN, sp, start, 1);
    case (luv_u8)')': return lx_tok(LUV_TOK_RPAREN, sp, start, 1);
    case (luv_u8)',': return lx_tok(LUV_TOK_COMMA, sp, start, 1);
    case (luv_u8)'.': return lx_tok(LUV_TOK_DOT, sp, start, 1);
    case (luv_u8)':': return lx_tok(LUV_TOK_COLON, sp, start, 1);
    case (luv_u8)'+': return lx_tok(LUV_TOK_PLUS, sp, start, 1);
    case (luv_u8)'-': return lx_tok(LUV_TOK_MINUS, sp, start, 1);
    case (luv_u8)'*': return lx_tok(LUV_TOK_STAR, sp, start, 1);
    case (luv_u8)'/': return lx_tok(LUV_TOK_SLASH, sp, start, 1);
    case (luv_u8)'=':
      if (lx_peek(lx) == (luv_u8)'=') {
        (void)lx_next(lx);
        return lx_tok(LUV_TOK_EQEQ, sp, start, 2);
      }
      return lx_tok(LUV_TOK_EQ, sp, start, 1);
    case (luv_u8)'!':
      if (lx_peek(lx) == (luv_u8)'=') {
        (void)lx_next(lx);
        return lx_tok(LUV_TOK_NEQ, sp, start, 2);
      }
      break;
    case (luv_u8)'<':
      if (lx_peek(lx) == (luv_u8)'=') {
        (void)lx_next(lx);
        return lx_tok(LUV_TOK_LTE, sp, start, 2);
      }
      return lx_tok(LUV_TOK_LT, sp, start, 1);
    case (luv_u8)'>':
      if (lx_peek(lx) == (luv_u8)'=') {
        (void)lx_next(lx);
        return lx_tok(LUV_TOK_GTE, sp, start, 2);
      }
      return lx_tok(LUV_TOK_GT, sp, start, 1);
    default: break;
  }
  lx_diag(lx, LUV_ERR_LEX, sp, "unknown character");
  return lx_tok(LUV_TOK_EOF, sp, start, 1);
}

LUV_API luv_token luv_lexer_peek_token(luv_lexer* lx) {
  luv_lexer saved;
  luv_token t;
  saved = *lx;
  t = luv_lexer_next(lx);
  *lx = saved;
  return t;
}
