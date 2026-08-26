#ifndef LUV_AST_H
#define LUV_AST_H

#include "luv_arena.h"
#include "luv_token.h"

LUV_BEGIN_DECLS

typedef struct luv_expr luv_expr;
typedef struct luv_stmt luv_stmt;

typedef enum luv_expr_kind {
  LUV_EXPR_INT = 1,
  LUV_EXPR_FIXED,
  LUV_EXPR_BOOL,
  LUV_EXPR_STR,
  LUV_EXPR_VAR,
  LUV_EXPR_BIN,
  LUV_EXPR_UN,
  LUV_EXPR_CALL
} luv_expr_kind;

typedef enum luv_bin_op {
  LUV_BIN_ADD = 1,
  LUV_BIN_SUB,
  LUV_BIN_MUL,
  LUV_BIN_DIV,
  LUV_BIN_EQ,
  LUV_BIN_NEQ,
  LUV_BIN_LT,
  LUV_BIN_LTE,
  LUV_BIN_GT,
  LUV_BIN_GTE,
  LUV_BIN_AND,
  LUV_BIN_OR
} luv_bin_op;

typedef enum luv_un_op {
  LUV_UN_NEG = 1,
  LUV_UN_NOT
} luv_un_op;

struct luv_expr {
  luv_expr_kind kind;
  luv_span span;
  union {
    luv_int int_lit;
    luv_fixed fixed_lit;
    luv_bool bool_lit;
    luv_str str_lit;
    luv_str var_name;
    struct { luv_bin_op op; luv_expr* a; luv_expr* b; } bin;
    struct { luv_un_op op; luv_expr* a; } un;
    struct { luv_str name; luv_expr* args; int argc; } call;
  } as;
  luv_expr* next;
};

typedef enum luv_stmt_kind {
  LUV_STMT_USE = 1,
  LUV_STMT_SET,
  LUV_STMT_REMEMBER,
  LUV_STMT_OP,
  LUV_STMT_INPUT,
  LUV_STMT_DO,
  LUV_STMT_FUNCTION,
  LUV_STMT_WHEN,
  LUV_STMT_WHILE,
  LUV_STMT_REPEAT,
  LUV_STMT_FOR_EACH,
  LUV_STMT_SCREEN,
  LUV_STMT_COMMAND,
  LUV_STMT_RETURN
} luv_stmt_kind;

typedef enum luv_op_kind {
  LUV_OP_ADD = 1,
  LUV_OP_SUBTRACT,
  LUV_OP_INCREASE,
  LUV_OP_DECREASE
} luv_op_kind;

struct luv_stmt {
  luv_stmt_kind kind;
  luv_span span;
  luv_stmt* next;
  union {
    struct { luv_str plugin; } use_stmt;
    struct { luv_str target; luv_expr* value; luv_bool persistent; } set_stmt;
    struct { luv_op_kind op; luv_str target; luv_expr* amount; } op_stmt;
    struct { luv_str name; luv_str type; } input_stmt;
    struct { luv_str func; luv_expr* args; int argc; } do_stmt;
    struct { luv_str name; luv_str* params; int paramc; luv_stmt* body; } func_decl;
    struct { luv_bool is_event; luv_str event_sig; luv_expr* cond; luv_stmt* then_body; luv_stmt* else_body; } when_stmt;
    struct { luv_expr* cond; luv_stmt* body; } while_stmt;
    struct { luv_expr* count; luv_stmt* body; } repeat_stmt;
    struct { luv_str var; luv_str iterable; luv_stmt* body; } for_each_stmt;
    struct { luv_str name; luv_stmt* body; } screen_stmt;
    struct { luv_str verb; luv_expr* args; int argc; } cmd_stmt;
    struct { luv_expr* value; } ret_stmt;
  } as;
};

LUV_API luv_expr* luv_ast_new_expr(luv_arena* arena, luv_expr_kind kind, luv_span sp);
LUV_API luv_stmt* luv_ast_new_stmt(luv_arena* arena, luv_stmt_kind kind, luv_span sp);
LUV_API luv_size luv_ast_count_stmts(luv_stmt* first);

LUV_END_DECLS

#endif
