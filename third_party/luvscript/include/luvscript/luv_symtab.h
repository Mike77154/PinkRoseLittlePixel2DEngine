#ifndef LUV_SYMTAB_H
#define LUV_SYMTAB_H

#include "luv_arena.h"
#include "luv_value.h"

LUV_BEGIN_DECLS

typedef enum luv_sym_kind {
  LUV_SYM_EMPTY = 0,
  LUV_SYM_VAR,
  LUV_SYM_FUNC,
  LUV_SYM_EVENT,
  LUV_SYM_TYPE,
  LUV_SYM_COMMAND
} luv_sym_kind;

typedef struct luv_sym_entry {
  luv_str name;
  luv_value value;
  luv_sym_kind kind;
  int index;
  luv_bool used;
} luv_sym_entry;

typedef struct luv_symtab {
  luv_sym_entry* entries;
  int cap;
  int count;
} luv_symtab;

LUV_API luv_result luv_symtab_init(luv_symtab* st, luv_arena* arena, int cap);
LUV_API void luv_symtab_clear(luv_symtab* st);
LUV_API luv_result luv_symtab_put(luv_symtab* st, luv_str name, luv_sym_kind kind, luv_value value, int index);
LUV_API luv_result luv_symtab_get(luv_symtab* st, luv_str name, luv_sym_entry** out);
LUV_API luv_result luv_symtab_set_value(luv_symtab* st, luv_str name, luv_value value);
LUV_API luv_result luv_symtab_get_value(luv_symtab* st, luv_str name, luv_value* out);

LUV_END_DECLS

#endif
