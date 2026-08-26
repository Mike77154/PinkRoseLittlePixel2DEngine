#ifndef LUV_VM_H
#define LUV_VM_H

#include "luv_runtime.h"
#include "luv_program.h"
#include "luv_compiler.h"

LUV_BEGIN_DECLS

typedef struct luv_vm luv_vm;

typedef struct luv_vm_config {
  int var_capacity;
  int call_depth;
  int stack_capacity;
  int registry_capacity;
  int bytecode_capacity;
  int function_capacity;
  int event_capacity;
  int symbol_capacity;
  luv_int loop_limit;
} luv_vm_config;

struct luv_vm {
  luv_arena arena;
  luv_size code_mark;
  luv_runtime rt;
  luv_program* prog;
  luv_value* stack;
  int stack_cap;
  int stack_top;
  int call_depth;
  int max_call_depth;
  luv_int loop_limit;
  luv_value last_result;
  luv_vm_config cfg;
};

LUV_API luv_result luv_vm_init(luv_vm* vm, void* mem, luv_size bytes, luv_vm_config cfg, luv_host host);
LUV_API void luv_vm_reset(luv_vm* vm);
LUV_API luv_result luv_vm_load(luv_vm* vm, luv_program* prog);
LUV_API luv_result luv_vm_run(luv_vm* vm);
LUV_API luv_result luv_vm_emit(luv_vm* vm, luv_str event_sig);
LUV_API luv_result luv_vm_get(luv_vm* vm, luv_str name, luv_value* out);
LUV_API luv_result luv_vm_set(luv_vm* vm, luv_str name, luv_value value);

LUV_END_DECLS

#endif
