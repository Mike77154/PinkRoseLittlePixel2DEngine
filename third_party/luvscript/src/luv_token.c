#include "luvscript/luv_token.h"

LUV_API const char* luv_token_name(luv_tok_kind kind) {
  switch (kind) {
    case LUV_TOK_EOF: return "EOF";
    case LUV_TOK_NEWLINE: return "NEWLINE";
    case LUV_TOK_IDENT: return "IDENT";
    case LUV_TOK_NUMBER: return "NUMBER";
    case LUV_TOK_FIXED: return "FIXED";
    case LUV_TOK_STRING: return "STRING";
    case LUV_TOK_LPAREN: return "LPAREN";
    case LUV_TOK_RPAREN: return "RPAREN";
    case LUV_TOK_COMMA: return "COMMA";
    case LUV_TOK_DOT: return "DOT";
    case LUV_TOK_COLON: return "COLON";
    case LUV_TOK_EQ: return "EQ";
    case LUV_TOK_EQEQ: return "EQEQ";
    case LUV_TOK_NEQ: return "NEQ";
    case LUV_TOK_LT: return "LT";
    case LUV_TOK_LTE: return "LTE";
    case LUV_TOK_GT: return "GT";
    case LUV_TOK_GTE: return "GTE";
    case LUV_TOK_PLUS: return "PLUS";
    case LUV_TOK_MINUS: return "MINUS";
    case LUV_TOK_STAR: return "STAR";
    case LUV_TOK_SLASH: return "SLASH";
    case LUV_KW_WHEN: return "WHEN";
    case LUV_KW_ELSE: return "ELSE";
    case LUV_KW_END: return "END";
    case LUV_KW_SET: return "SET";
    case LUV_KW_REMEMBER: return "REMEMBER";
    case LUV_KW_ADD: return "ADD";
    case LUV_KW_SUBTRACT: return "SUBTRACT";
    case LUV_KW_INCREASE: return "INCREASE";
    case LUV_KW_DECREASE: return "DECREASE";
    case LUV_KW_INPUT: return "INPUT";
    case LUV_KW_DO: return "DO";
    case LUV_KW_FUNCTION: return "FUNCTION";
    case LUV_KW_USE: return "USE";
    case LUV_KW_CREATE: return "CREATE";
    case LUV_KW_DESTROY: return "DESTROY";
    case LUV_KW_SHOW: return "SHOW";
    case LUV_KW_HIDE: return "HIDE";
    case LUV_KW_SCREEN: return "SCREEN";
    case LUV_KW_GO: return "GO";
    case LUV_KW_TO: return "TO";
    case LUV_KW_FROM: return "FROM";
    case LUV_KW_WHILE: return "WHILE";
    case LUV_KW_REPEAT: return "REPEAT";
    case LUV_KW_FOR: return "FOR";
    case LUV_KW_EACH: return "EACH";
    case LUV_KW_IN: return "IN";
    case LUV_KW_AS: return "AS";
    case LUV_KW_RETURN: return "RETURN";
    case LUV_KW_NOT: return "NOT";
    case LUV_KW_AND: return "AND";
    case LUV_KW_OR: return "OR";
    case LUV_KW_BY: return "BY";
    case LUV_KW_TRUE: return "TRUE";
    case LUV_KW_FALSE: return "FALSE";
    default: break;
  }
  return "UNKNOWN";
}

LUV_API luv_tok_kind luv_keyword_kind(luv_str s) {
  if (luv_str_eq_ci(s, "when")) return LUV_KW_WHEN;
  if (luv_str_eq_ci(s, "else")) return LUV_KW_ELSE;
  if (luv_str_eq_ci(s, "end")) return LUV_KW_END;
  if (luv_str_eq_ci(s, "set")) return LUV_KW_SET;
  if (luv_str_eq_ci(s, "remember")) return LUV_KW_REMEMBER;
  if (luv_str_eq_ci(s, "add")) return LUV_KW_ADD;
  if (luv_str_eq_ci(s, "subtract")) return LUV_KW_SUBTRACT;
  if (luv_str_eq_ci(s, "increase")) return LUV_KW_INCREASE;
  if (luv_str_eq_ci(s, "decrease")) return LUV_KW_DECREASE;
  if (luv_str_eq_ci(s, "input")) return LUV_KW_INPUT;
  if (luv_str_eq_ci(s, "do")) return LUV_KW_DO;
  if (luv_str_eq_ci(s, "function")) return LUV_KW_FUNCTION;
  if (luv_str_eq_ci(s, "use")) return LUV_KW_USE;
  if (luv_str_eq_ci(s, "create")) return LUV_KW_CREATE;
  if (luv_str_eq_ci(s, "destroy")) return LUV_KW_DESTROY;
  if (luv_str_eq_ci(s, "show")) return LUV_KW_SHOW;
  if (luv_str_eq_ci(s, "hide")) return LUV_KW_HIDE;
  if (luv_str_eq_ci(s, "screen")) return LUV_KW_SCREEN;
  if (luv_str_eq_ci(s, "go")) return LUV_KW_GO;
  if (luv_str_eq_ci(s, "to")) return LUV_KW_TO;
  if (luv_str_eq_ci(s, "from")) return LUV_KW_FROM;
  if (luv_str_eq_ci(s, "while")) return LUV_KW_WHILE;
  if (luv_str_eq_ci(s, "repeat")) return LUV_KW_REPEAT;
  if (luv_str_eq_ci(s, "for")) return LUV_KW_FOR;
  if (luv_str_eq_ci(s, "each")) return LUV_KW_EACH;
  if (luv_str_eq_ci(s, "in")) return LUV_KW_IN;
  if (luv_str_eq_ci(s, "as")) return LUV_KW_AS;
  if (luv_str_eq_ci(s, "return")) return LUV_KW_RETURN;
  if (luv_str_eq_ci(s, "not")) return LUV_KW_NOT;
  if (luv_str_eq_ci(s, "and")) return LUV_KW_AND;
  if (luv_str_eq_ci(s, "or")) return LUV_KW_OR;
  if (luv_str_eq_ci(s, "by")) return LUV_KW_BY;
  if (luv_str_eq_ci(s, "true")) return LUV_KW_TRUE;
  if (luv_str_eq_ci(s, "false")) return LUV_KW_FALSE;
  return LUV_TOK_IDENT;
}

LUV_API luv_bool luv_token_is_keyword(luv_tok_kind kind) {
  return (luv_bool)(kind >= LUV_KW_WHEN);
}
