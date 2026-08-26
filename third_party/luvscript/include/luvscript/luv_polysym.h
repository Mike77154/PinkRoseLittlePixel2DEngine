#ifndef LUV_POLYSYM_H
#define LUV_POLYSYM_H

#include "luv_symtab.h"
#include "luv_types.h"

LUV_BEGIN_DECLS

typedef struct luv_polysym_entry {
  luv_str name;
  luv_type_id input_type;
  luv_type_id output_type;
  int index;
  luv_bool used;
} luv_polysym_entry;

typedef struct luv_polysym {
  luv_polysym_entry* entries;
  int cap;
  int count;
} luv_polysym;

LUV_API luv_result luv_polysym_init(luv_polysym* ps, luv_arena* arena, int cap);
LUV_API void luv_polysym_clear(luv_polysym* ps);
LUV_API luv_result luv_polysym_put(luv_polysym* ps, luv_str name, luv_type_id in_type, luv_type_id out_type, int index);
LUV_API luv_result luv_polysym_find(luv_polysym* ps, luv_str name, luv_type_id in_type, luv_polysym_entry** out);

LUV_END_DECLS

#endif
