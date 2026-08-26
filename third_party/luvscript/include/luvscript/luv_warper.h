#ifndef LUV_WARPER_H
#define LUV_WARPER_H

#include "luv_arena.h"

LUV_BEGIN_DECLS

typedef struct luv_warper_rule {
  luv_str from;
  luv_str to;
  luv_bool used;
} luv_warper_rule;

typedef struct luv_warper {
  luv_warper_rule* rules;
  int cap;
  int count;
} luv_warper;

LUV_API luv_result luv_warper_init(luv_warper* w, luv_arena* arena, int cap);
LUV_API luv_result luv_warper_add(luv_warper* w, luv_str from, luv_str to);
LUV_API luv_str luv_warper_apply(luv_warper* w, luv_str in);

LUV_END_DECLS

#endif
