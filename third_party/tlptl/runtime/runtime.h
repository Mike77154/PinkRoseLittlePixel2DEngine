#ifndef GK_RUNTIME_H
#define GK_RUNTIME_H

#include "bytecode.h"

typedef struct GK_Runtime GK_Runtime;
typedef struct GK_Frame GK_Frame;
typedef struct GK_BoundProgram GK_BoundProgram;

typedef int (*GK_SelfFn)(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data);
typedef int (*GK_SystemFn)(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data);
typedef int (*GK_CallFn)(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data);

typedef struct GK_SelfBinding
{
    const char *name;
    GK_SelfFn   fn;
    void       *user_data;
} GK_SelfBinding;

typedef struct GK_SystemBinding
{
    const char  *name;
    GK_SystemFn  fn;
    void        *user_data;
} GK_SystemBinding;

typedef struct GK_CallBinding
{
    const char *name;
    GK_CallFn   fn;
    void       *user_data;
} GK_CallBinding;

typedef struct GK_RuntimeRegistry
{
    GK_SelfBinding   self_bindings[GK_MAX_RUNTIME_BINDINGS];
    GK_SystemBinding system_bindings[GK_MAX_RUNTIME_BINDINGS];
    GK_CallBinding   call_bindings[GK_MAX_RUNTIME_BINDINGS];
    int              self_count;
    int              system_count;
    int              call_count;
} GK_RuntimeRegistry;

typedef struct GK_BoundInstruction
{
    int         opcode;
    int         arg_base;
    int         arg_count;
    int         aux;
    int         flags;
    const char *symbol_name;
    GK_SelfFn   self_fn;
    GK_SystemFn system_fn;
    GK_CallFn   call_fn;
    void       *user_data;
} GK_BoundInstruction;

struct GK_BoundProgram
{
    const GK_BytecodeProgram *program;
    GK_BoundInstruction       instructions[GK_MAX_INSTRUCTIONS];
    int                       instruction_count;
};

typedef struct GK_RuntimeFlag
{
    char name[GK_MAX_PATH];
    int  value;
} GK_RuntimeFlag;

typedef struct GK_RuntimeVar
{
    char     name[GK_MAX_PATH];
    char     storage[GK_MAX_PATH];
    GK_Value value;
} GK_RuntimeVar;

struct GK_Runtime
{
    const GK_RuntimeRegistry *registry;
    const GK_BoundProgram    *bound_program;
    void                     *host;

    int                       blocked;
    int                       allowed;
    int                       gate_open;
    int                       gate_locked;
    int                       destroyed;
    int                       visible;
    int                       collision_enabled;
    int                       freeze_depth;
    int                       halted;
    int                       trace_enabled;
    int                       emit_depth;
    long                      position_x;
    long                      position_y;

    const char               *current_room;
    const char               *pending_room;
    const char               *last_video;
    const char               *last_sfx;
    const char               *last_text;
    const char               *last_anim;
    const char               *sprite_set;
    const char               *input_value;

    const char               *inventory[GK_MAX_INVENTORY];
    int                       inventory_count;
    GK_RuntimeFlag            flags[GK_MAX_FLAGS];
    int                       flag_count;
    GK_RuntimeVar             vars[GK_MAX_VARS];
    int                       var_count;
};

struct GK_Frame
{
    const GK_BoundProgram    *bound_program;
    const GK_BytecodeProgram *program;
    GK_Runtime               *runtime;
    int                       object_index;
    int                       event_index;
};

void gk_runtime_registry_init(GK_RuntimeRegistry *registry);
int  gk_runtime_register_self(GK_RuntimeRegistry *registry, const char *name, GK_SelfFn fn, void *user_data);
int  gk_runtime_register_system(GK_RuntimeRegistry *registry, const char *name, GK_SystemFn fn, void *user_data);
int  gk_runtime_register_call(GK_RuntimeRegistry *registry, const char *name, GK_CallFn fn, void *user_data);
int  gk_runtime_bind_program(const GK_BytecodeProgram *program, const GK_RuntimeRegistry *registry, GK_BoundProgram *bound, GK_Error *error);

void gk_runtime_init(GK_Runtime *runtime, const GK_RuntimeRegistry *registry, const GK_BoundProgram *bound_program);
void gk_runtime_add_inventory(GK_Runtime *runtime, const char *item);
void gk_runtime_set_flag(GK_Runtime *runtime, const char *name, int value);
int  gk_runtime_get_flag(const GK_Runtime *runtime, const char *name);
int  gk_runtime_has_item(const GK_Runtime *runtime, const char *item);
int  gk_runtime_set_var(GK_Runtime *runtime, const char *name, const GK_Value *value);
int  gk_runtime_get_var(const GK_Runtime *runtime, const char *name, GK_Value *out_value);
void gk_runtime_clear_var(GK_Runtime *runtime, const char *name);
int  gk_runtime_lookup_property(const GK_Frame *frame, const char *key, GK_Value *out_value);
int  gk_runtime_resolve_value(const GK_Frame *frame, const GK_BcValue *value, GK_Value *out_value);
void gk_runtime_register_default_bindings(GK_RuntimeRegistry *registry);
void gk_runtime_print_bindings(const GK_RuntimeRegistry *registry);
void gk_runtime_dump_state(const GK_Runtime *runtime);

#endif
