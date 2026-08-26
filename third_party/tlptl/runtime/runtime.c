#include "runtime.h"

#include <stdio.h>
#include <string.h>

static const char *gk_runtime_value_string(const GK_Value *value)
{
    static char buffer[64];
    if (!value)
    {
        return "";
    }
    switch (value->kind)
    {
        case GK_VALUE_STRING:
        case GK_VALUE_IDENT:
            return value->str_value ? value->str_value : "";
        case GK_VALUE_BOOL:
            return value->int_value ? "true" : "false";
        case GK_VALUE_INT:
            sprintf(buffer, "%ld", value->int_value);
            return buffer;
        default:
            return "";
    }
}

static int gk_runtime_value_compare(const GK_Value *a, const GK_Value *b)
{
    if (!a || !b)
    {
        return 0;
    }
    if (gk_value_is_number(a) && gk_value_is_number(b))
    {
        long av;
        long bv;
        av = gk_value_as_long(a);
        bv = gk_value_as_long(b);
        if (av < bv)
        {
            return -1;
        }
        if (av > bv)
        {
            return 1;
        }
        return 0;
    }
    return strcmp(gk_runtime_value_string(a), gk_runtime_value_string(b));
}

static int gk_runtime_value_equals(const GK_Value *a, const GK_Value *b)
{
    return gk_runtime_value_compare(a, b) == 0;
}

static int gk_runtime_string_contains(const char *haystack, const char *needle)
{
    return (haystack && needle && strstr(haystack, needle) != 0) ? 1 : 0;
}

static int gk_runtime_string_starts_with(const char *text, const char *prefix)
{
    if (!text || !prefix)
    {
        return 0;
    }
    while (*prefix)
    {
        if (*text != *prefix)
        {
            return 0;
        }
        ++text;
        ++prefix;
    }
    return 1;
}

static int gk_runtime_string_ends_with(const char *text, const char *suffix)
{
    size_t text_len;
    size_t suffix_len;
    if (!text || !suffix)
    {
        return 0;
    }
    text_len = strlen(text);
    suffix_len = strlen(suffix);
    if (suffix_len > text_len)
    {
        return 0;
    }
    return strcmp(text + (text_len - suffix_len), suffix) == 0;
}

void gk_runtime_registry_init(GK_RuntimeRegistry *registry)
{
    memset(registry, 0, sizeof(*registry));
}

int gk_runtime_register_self(GK_RuntimeRegistry *registry, const char *name, GK_SelfFn fn, void *user_data)
{
    GK_SelfBinding *binding;
    if (registry->self_count >= GK_MAX_RUNTIME_BINDINGS)
    {
        return GK_ERROR;
    }
    binding = &registry->self_bindings[registry->self_count];
    binding->name = name;
    binding->fn = fn;
    binding->user_data = user_data;
    registry->self_count += 1;
    return GK_OK;
}

int gk_runtime_register_system(GK_RuntimeRegistry *registry, const char *name, GK_SystemFn fn, void *user_data)
{
    GK_SystemBinding *binding;
    if (registry->system_count >= GK_MAX_RUNTIME_BINDINGS)
    {
        return GK_ERROR;
    }
    binding = &registry->system_bindings[registry->system_count];
    binding->name = name;
    binding->fn = fn;
    binding->user_data = user_data;
    registry->system_count += 1;
    return GK_OK;
}

int gk_runtime_register_call(GK_RuntimeRegistry *registry, const char *name, GK_CallFn fn, void *user_data)
{
    GK_CallBinding *binding;
    if (registry->call_count >= GK_MAX_RUNTIME_BINDINGS)
    {
        return GK_ERROR;
    }
    binding = &registry->call_bindings[registry->call_count];
    binding->name = name;
    binding->fn = fn;
    binding->user_data = user_data;
    registry->call_count += 1;
    return GK_OK;
}

static const GK_SelfBinding *gk_runtime_find_self(const GK_RuntimeRegistry *registry, const char *name)
{
    int i;
    for (i = 0; i < registry->self_count; ++i)
    {
        if (gk_streq(registry->self_bindings[i].name, name))
        {
            return &registry->self_bindings[i];
        }
    }
    return 0;
}

static const GK_SystemBinding *gk_runtime_find_system(const GK_RuntimeRegistry *registry, const char *name)
{
    int i;
    for (i = 0; i < registry->system_count; ++i)
    {
        if (gk_streq(registry->system_bindings[i].name, name))
        {
            return &registry->system_bindings[i];
        }
    }
    return 0;
}

static const GK_CallBinding *gk_runtime_find_call(const GK_RuntimeRegistry *registry, const char *name)
{
    int i;
    for (i = 0; i < registry->call_count; ++i)
    {
        if (gk_streq(registry->call_bindings[i].name, name))
        {
            return &registry->call_bindings[i];
        }
    }
    return 0;
}

int gk_runtime_bind_program(const GK_BytecodeProgram *program, const GK_RuntimeRegistry *registry, GK_BoundProgram *bound, GK_Error *error)
{
    int i;
    memset(bound, 0, sizeof(*bound));
    bound->program = program;
    bound->instruction_count = program->instruction_count;
    for (i = 0; i < program->instruction_count; ++i)
    {
        const GK_BcInstruction *src;
        GK_BoundInstruction *dst;
        src = &program->instructions[i];
        dst = &bound->instructions[i];
        dst->opcode = src->opcode;
        dst->arg_base = src->arg_base;
        dst->arg_count = src->arg_count;
        dst->aux = src->aux;
        dst->flags = src->flags;
        dst->symbol_name = src->symbol_id >= 0 ? program->consts[src->symbol_id].text : 0;
        switch (src->opcode)
        {
            case GK_OP_SELF:
            {
                const GK_SelfBinding *binding;
                binding = gk_runtime_find_self(registry, dst->symbol_name);
                if (!binding)
                {
                    gk_error_set(error, 0, 0, "unbound self symbol %s%s", dst->symbol_name, "");
                    return GK_ERROR;
                }
                dst->self_fn = binding->fn;
                dst->user_data = binding->user_data;
                break;
            }
            case GK_OP_SYSTEM:
            {
                const GK_SystemBinding *binding;
                binding = gk_runtime_find_system(registry, dst->symbol_name);
                if (!binding)
                {
                    gk_error_set(error, 0, 0, "unbound system symbol %s%s", dst->symbol_name, "");
                    return GK_ERROR;
                }
                dst->system_fn = binding->fn;
                dst->user_data = binding->user_data;
                break;
            }
            case GK_OP_CALL:
            case GK_OP_RULE:
            {
                if (dst->symbol_name)
                {
                    const GK_CallBinding *binding;
                    binding = gk_runtime_find_call(registry, dst->symbol_name);
                    if (!binding)
                    {
                        gk_error_set(error, 0, 0, "unbound call symbol %s%s", dst->symbol_name, "");
                        return GK_ERROR;
                    }
                    dst->call_fn = binding->fn;
                    dst->user_data = binding->user_data;
                }
                break;
            }
            case GK_OP_EMIT:
            case GK_OP_HALT:
            case GK_OP_END_RULE:
            case GK_OP_END_EVENT:
            default:
                break;
        }
    }
    return GK_OK;
}

void gk_runtime_init(GK_Runtime *runtime, const GK_RuntimeRegistry *registry, const GK_BoundProgram *bound_program)
{
    memset(runtime, 0, sizeof(*runtime));
    runtime->registry = registry;
    runtime->bound_program = bound_program;
    runtime->allowed = 1;
    runtime->visible = 1;
    runtime->collision_enabled = 1;
    runtime->current_room = "<none>";
}

void gk_runtime_add_inventory(GK_Runtime *runtime, const char *item)
{
    if (runtime->inventory_count < GK_MAX_INVENTORY)
    {
        runtime->inventory[runtime->inventory_count++] = item;
    }
}

void gk_runtime_set_flag(GK_Runtime *runtime, const char *name, int value)
{
    int i;
    for (i = 0; i < runtime->flag_count; ++i)
    {
        if (gk_streq(runtime->flags[i].name, name))
        {
            runtime->flags[i].value = value;
            return;
        }
    }
    if (runtime->flag_count < GK_MAX_FLAGS)
    {
        strncpy(runtime->flags[runtime->flag_count].name, name, GK_MAX_PATH - 1);
        runtime->flags[runtime->flag_count].name[GK_MAX_PATH - 1] = '\0';
        runtime->flags[runtime->flag_count].value = value;
        runtime->flag_count += 1;
    }
}

int gk_runtime_get_flag(const GK_Runtime *runtime, const char *name)
{
    int i;
    for (i = 0; i < runtime->flag_count; ++i)
    {
        if (gk_streq(runtime->flags[i].name, name))
        {
            return runtime->flags[i].value;
        }
    }
    return 0;
}

int gk_runtime_has_item(const GK_Runtime *runtime, const char *item)
{
    int i;
    for (i = 0; i < runtime->inventory_count; ++i)
    {
        if (gk_streq(runtime->inventory[i], item))
        {
            return 1;
        }
    }
    return 0;
}

int gk_runtime_set_var(GK_Runtime *runtime, const char *name, const GK_Value *value)
{
    int i;
    GK_RuntimeVar *slot;

    for (i = 0; i < runtime->var_count; ++i)
    {
        if (gk_streq(runtime->vars[i].name, name))
        {
            slot = &runtime->vars[i];
            slot->value = *value;
            if ((value->kind == GK_VALUE_STRING || value->kind == GK_VALUE_IDENT) && value->str_value)
            {
                strncpy(slot->storage, value->str_value, GK_MAX_PATH - 1);
                slot->storage[GK_MAX_PATH - 1] = '\0';
                slot->value.str_value = slot->storage;
            }
            else
            {
                slot->storage[0] = '\0';
            }
            return GK_OK;
        }
    }

    if (runtime->var_count >= GK_MAX_VARS)
    {
        return GK_ERROR;
    }

    slot = &runtime->vars[runtime->var_count];
    strncpy(slot->name, name, GK_MAX_PATH - 1);
    slot->name[GK_MAX_PATH - 1] = '\0';
    slot->storage[0] = '\0';
    slot->value = *value;
    if ((value->kind == GK_VALUE_STRING || value->kind == GK_VALUE_IDENT) && value->str_value)
    {
        strncpy(slot->storage, value->str_value, GK_MAX_PATH - 1);
        slot->storage[GK_MAX_PATH - 1] = '\0';
        slot->value.str_value = slot->storage;
    }
    runtime->var_count += 1;
    return GK_OK;
}

int gk_runtime_get_var(const GK_Runtime *runtime, const char *name, GK_Value *out_value)
{
    int i;
    for (i = 0; i < runtime->var_count; ++i)
    {
        if (gk_streq(runtime->vars[i].name, name))
        {
            if (out_value)
            {
                *out_value = runtime->vars[i].value;
            }
            return GK_TRUE;
        }
    }
    return GK_FALSE;
}

void gk_runtime_clear_var(GK_Runtime *runtime, const char *name)
{
    int i;
    for (i = 0; i < runtime->var_count; ++i)
    {
        if (gk_streq(runtime->vars[i].name, name))
        {
            int j;
            for (j = i; j + 1 < runtime->var_count; ++j)
            {
                runtime->vars[j] = runtime->vars[j + 1];
            }
            runtime->var_count -= 1;
            return;
        }
    }
}

int gk_runtime_lookup_property(const GK_Frame *frame, const char *key, GK_Value *out_value)
{
    int i;
    const GK_BytecodeProgram *program;
    const GK_BcObject *object;
    program = frame->program;
    object = &program->objects[frame->object_index];
    for (i = 0; i < object->property_count; ++i)
    {
        const GK_BcProperty *property;
        const char *prop_name;
        property = &program->properties[object->property_start + i];
        prop_name = program->consts[property->key_id].text;
        if (gk_streq(prop_name, key))
        {
            return gk_runtime_resolve_value(frame, &property->value, out_value);
        }
    }
    return GK_FALSE;
}

int gk_runtime_resolve_value(const GK_Frame *frame, const GK_BcValue *value, GK_Value *out_value)
{
    const GK_BytecodeProgram *program;
    GK_Value property_value;
    GK_Value runtime_value;
    program = frame->program;
    memset(out_value, 0, sizeof(*out_value));
    switch (value->kind)
    {
        case GK_BC_VALUE_STRING:
            out_value->kind = GK_VALUE_STRING;
            out_value->str_value = program->consts[value->string_id].text;
            return GK_TRUE;
        case GK_BC_VALUE_IDENT:
        {
            const char *name;
            name = program->consts[value->string_id].text;
            if (gk_runtime_lookup_property(frame, name, &property_value))
            {
                *out_value = property_value;
            }
            else if (frame->runtime && gk_runtime_get_var(frame->runtime, name, &runtime_value))
            {
                *out_value = runtime_value;
            }
            else
            {
                out_value->kind = GK_VALUE_IDENT;
                out_value->str_value = name;
            }
            return GK_TRUE;
        }
        case GK_BC_VALUE_INT:
            out_value->kind = GK_VALUE_INT;
            out_value->int_value = value->int_value;
            return GK_TRUE;
        case GK_BC_VALUE_BOOL:
            out_value->kind = GK_VALUE_BOOL;
            out_value->int_value = value->int_value;
            return GK_TRUE;
        default:
            return GK_FALSE;
    }
}

/* self bindings */

static int gk_self_open(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->gate_open = 1;
    printf("self.open\n");
    return GK_OK;
}

static int gk_self_close(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->gate_open = 0;
    printf("self.close\n");
    return GK_OK;
}

static int gk_self_lock(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->gate_locked = 1;
    printf("self.lock\n");
    return GK_OK;
}

static int gk_self_unlock(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->gate_locked = 0;
    printf("self.unlock\n");
    return GK_OK;
}

static int gk_self_move(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        const char *dir;
        dir = gk_runtime_value_string(&args[0]);
        if (gk_streq(dir, "right")) runtime->position_x += 1;
        else if (gk_streq(dir, "left")) runtime->position_x -= 1;
        else if (gk_streq(dir, "up")) runtime->position_y -= 1;
        else if (gk_streq(dir, "down")) runtime->position_y += 1;
    }
    printf("self.move\n");
    return GK_OK;
}

static int gk_self_play_anim(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->last_anim = gk_runtime_value_string(&args[0]);
    }
    printf("self.play_anim %s\n", runtime->last_anim ? runtime->last_anim : "");
    return GK_OK;
}

static int gk_self_set_sprites(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->sprite_set = gk_runtime_value_string(&args[0]);
    }
    printf("self.set_sprites %s\n", runtime->sprite_set ? runtime->sprite_set : "");
    return GK_OK;
}

static int gk_self_set_sprite(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    return gk_self_set_sprites(runtime, frame, args, argc, user_data);
}

static int gk_self_show(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->visible = 1;
    printf("self.show\n");
    return GK_OK;
}

static int gk_self_hide(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->visible = 0;
    printf("self.hide\n");
    return GK_OK;
}

static int gk_self_enable_collision(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->collision_enabled = 1;
    printf("self.enable_collision\n");
    return GK_OK;
}

static int gk_self_disable_collision(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->collision_enabled = 0;
    printf("self.disable_collision\n");
    return GK_OK;
}

static int gk_self_destroy(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->destroyed = 1;
    printf("self.destroy\n");
    return GK_OK;
}

/* system bindings */

static int gk_system_block(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->blocked = 1;
    runtime->allowed = 0;
    printf("system.block\n");
    return GK_OK;
}

static int gk_system_allow(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->blocked = 0;
    runtime->allowed = 1;
    printf("system.allow\n");
    return GK_OK;
}

static int gk_system_load(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->pending_room = gk_runtime_value_string(&args[0]);
    }
    if (runtime->pending_room)
    {
        runtime->current_room = runtime->pending_room;
    }
    printf("system.load %s\n", runtime->current_room ? runtime->current_room : "");
    return GK_OK;
}

static int gk_system_set_flag(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    const char *name;
    int value;
    (void)frame; (void)user_data;
    if (argc < 1)
    {
        return GK_ERROR;
    }
    name = gk_runtime_value_string(&args[0]);
    value = argc >= 2 ? gk_value_truthy(&args[1]) : 1;
    gk_runtime_set_flag(runtime, name, value);
    printf("system.set_flag %s=%d\n", name, value);
    return GK_OK;
}

static int gk_system_clear_flag(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    const char *name;
    (void)frame; (void)user_data;
    if (argc < 1)
    {
        return GK_ERROR;
    }
    name = gk_runtime_value_string(&args[0]);
    gk_runtime_set_flag(runtime, name, 0);
    printf("system.clear_flag %s\n", name);
    return GK_OK;
}

static int gk_system_freeze_player(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    runtime->freeze_depth += 1;
    printf("system.freeze_player\n");
    return GK_OK;
}

static int gk_system_release_player(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (runtime->freeze_depth > 0)
    {
        runtime->freeze_depth -= 1;
    }
    printf("system.release_player\n");
    return GK_OK;
}

static int gk_system_fade_in(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)runtime; (void)frame; (void)args; (void)argc; (void)user_data;
    printf("system.fade_in\n");
    return GK_OK;
}

static int gk_system_fade_out(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)runtime; (void)frame; (void)args; (void)argc; (void)user_data;
    printf("system.fade_out\n");
    return GK_OK;
}

static int gk_system_noop(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    (void)runtime; (void)frame; (void)args; (void)argc; (void)user_data;
    return GK_OK;
}

static int gk_system_set_var(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    GK_Value value;
    const char *name;
    (void)frame; (void)user_data;
    if (argc < 1)
    {
        return GK_ERROR;
    }
    name = gk_runtime_value_string(&args[0]);
    memset(&value, 0, sizeof(value));
    if (argc >= 2)
    {
        value = args[1];
    }
    else
    {
        value.kind = GK_VALUE_BOOL;
        value.int_value = 1;
    }
    if (gk_runtime_set_var(runtime, name, &value) != GK_OK)
    {
        return GK_ERROR;
    }
    printf("system.set_var %s=%s\n", name, gk_runtime_value_string(&value));
    return GK_OK;
}

static int gk_system_clear_var(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    const char *name;
    (void)frame; (void)user_data;
    if (argc < 1)
    {
        return GK_ERROR;
    }
    name = gk_runtime_value_string(&args[0]);
    gk_runtime_clear_var(runtime, name);
    printf("system.clear_var %s\n", name);
    return GK_OK;
}

static int gk_system_trace(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, void *user_data)
{
    int i;
    (void)frame; (void)user_data;
    printf("system.trace");
    for (i = 0; i < argc; ++i)
    {
        printf(" %s", gk_runtime_value_string(&args[i]));
    }
    printf("\n");
    if (argc >= 1)
    {
        runtime->last_text = gk_runtime_value_string(&args[0]);
    }
    return GK_OK;
}

/* call bindings */

static int gk_call_text(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->last_text = gk_runtime_value_string(&args[0]);
        printf("call.text %s\n", runtime->last_text);
    }
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 1;
    }
    return GK_OK;
}

static int gk_call_sfx(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->last_sfx = gk_runtime_value_string(&args[0]);
        printf("call.sfx %s\n", runtime->last_sfx);
    }
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 1;
    }
    return GK_OK;
}

static int gk_call_video(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->last_video = gk_runtime_value_string(&args[0]);
        printf("call.video %s\n", runtime->last_video);
    }
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 1;
    }
    return GK_OK;
}

static int gk_call_room(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)user_data;
    if (argc >= 1)
    {
        runtime->pending_room = gk_runtime_value_string(&args[0]);
        printf("call.room %s\n", runtime->pending_room);
    }
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 1;
    }
    return GK_OK;
}

static int gk_call_has(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)frame; (void)user_data;
    result = argc >= 1 ? gk_runtime_has_item(runtime, gk_runtime_value_string(&args[0])) : 0;
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = result;
    }
    if (runtime->trace_enabled) printf("call.has -> %d\n", result);
    return GK_OK;
}

static int gk_call_flag(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)frame; (void)user_data;
    result = argc >= 1 ? gk_runtime_get_flag(runtime, gk_runtime_value_string(&args[0])) : 0;
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = result;
    }
    if (runtime->trace_enabled) printf("call.flag -> %d\n", result);
    return GK_OK;
}

static int gk_call_input(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)frame; (void)user_data;
    result = 0;
    if (argc >= 1 && runtime->input_value)
    {
        result = gk_streq(runtime->input_value, gk_runtime_value_string(&args[0]));
    }
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = result;
    }
    if (runtime->trace_enabled) printf("call.input -> %d\n", result);
    return GK_OK;
}

static int gk_call_truthy(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 1 ? gk_value_truthy(&args[0]) : 0;
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = result;
    }
    return GK_OK;
}

static int gk_call_eq(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? gk_runtime_value_equals(&args[0], &args[1]) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_neq(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? !gk_runtime_value_equals(&args[0], &args[1]) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_gt(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? (gk_runtime_value_compare(&args[0], &args[1]) > 0) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_gte(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? (gk_runtime_value_compare(&args[0], &args[1]) >= 0) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_lt(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? (gk_runtime_value_compare(&args[0], &args[1]) < 0) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_lte(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? (gk_runtime_value_compare(&args[0], &args[1]) <= 0) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_contains(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? gk_runtime_string_contains(gk_runtime_value_string(&args[0]), gk_runtime_value_string(&args[1])) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_starts_with(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? gk_runtime_string_starts_with(gk_runtime_value_string(&args[0]), gk_runtime_value_string(&args[1])) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_ends_with(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc >= 2 ? gk_runtime_string_ends_with(gk_runtime_value_string(&args[0]), gk_runtime_value_string(&args[1])) : 0;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_all(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int i;
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc > 0 ? 1 : 0;
    for (i = 0; i < argc; ++i)
    {
        if (!gk_value_truthy(&args[i])) { result = 0; break; }
    }
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_any(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int i;
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = 0;
    for (i = 0; i < argc; ++i)
    {
        if (gk_value_truthy(&args[i])) { result = 1; break; }
    }
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_none(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int i;
    int result;
    (void)runtime; (void)frame; (void)user_data;
    result = argc > 0 ? 1 : 0;
    for (i = 0; i < argc; ++i)
    {
        if (gk_value_truthy(&args[i])) { result = 0; break; }
    }
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = result; }
    return GK_OK;
}

static int gk_call_open(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = runtime->gate_open; }
    return GK_OK;
}

static int gk_call_locked(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = runtime->gate_locked; }
    return GK_OK;
}

static int gk_call_blocked(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = runtime->blocked; }
    return GK_OK;
}

static int gk_call_allowed(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = runtime->allowed; }
    return GK_OK;
}

static int gk_call_destroyed(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    (void)frame; (void)args; (void)argc; (void)user_data;
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = runtime->destroyed; }
    return GK_OK;
}

static int gk_call_prop(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int found;
    (void)runtime; (void)user_data;
    found = 0;
    if (argc >= 1)
    {
        GK_Value property_value;
        found = gk_runtime_lookup_property(frame, gk_runtime_value_string(&args[0]), &property_value);
        if (found && out_value)
        {
            *out_value = property_value;
        }
    }
    if (!found && out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 0;
    }
    return GK_OK;
}

static int gk_call_var(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int found;
    (void)frame; (void)user_data;
    found = 0;
    if (argc >= 1)
    {
        found = gk_runtime_get_var(runtime, gk_runtime_value_string(&args[0]), out_value);
    }
    if (!found && out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 0;
    }
    return GK_OK;
}

static int gk_call_exists(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int found;
    GK_Value temp;
    (void)user_data;
    found = 0;
    memset(&temp, 0, sizeof(temp));
    if (argc >= 1)
    {
        found = gk_runtime_lookup_property(frame, gk_runtime_value_string(&args[0]), &temp);
        if (!found)
        {
            found = gk_runtime_get_var(runtime, gk_runtime_value_string(&args[0]), &temp);
        }
    }
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = found; }
    return GK_OK;
}

static int gk_call_missing(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    int found;
    GK_Value temp;
    (void)user_data;
    found = 0;
    memset(&temp, 0, sizeof(temp));
    if (argc >= 1)
    {
        found = gk_runtime_lookup_property(frame, gk_runtime_value_string(&args[0]), &temp);
        if (!found)
        {
            found = gk_runtime_get_var(runtime, gk_runtime_value_string(&args[0]), &temp);
        }
    }
    if (out_value) { out_value->kind = GK_VALUE_BOOL; out_value->int_value = !found; }
    return GK_OK;
}

static int gk_call_state(GK_Runtime *runtime, GK_Frame *frame, const GK_Value *args, int argc, GK_Value *out_value, void *user_data)
{
    const char *name;
    (void)frame; (void)user_data;
    name = argc >= 1 ? gk_runtime_value_string(&args[0]) : "";
    if (out_value)
    {
        out_value->kind = GK_VALUE_BOOL;
        out_value->int_value = 0;
        if (gk_streq(name, "blocked")) out_value->int_value = runtime->blocked;
        else if (gk_streq(name, "allowed")) out_value->int_value = runtime->allowed;
        else if (gk_streq(name, "open")) out_value->int_value = runtime->gate_open;
        else if (gk_streq(name, "locked")) out_value->int_value = runtime->gate_locked;
        else if (gk_streq(name, "destroyed")) out_value->int_value = runtime->destroyed;
        else if (gk_streq(name, "visible")) out_value->int_value = runtime->visible;
        else if (gk_streq(name, "collision")) out_value->int_value = runtime->collision_enabled;
        else if (gk_streq(name, "frozen")) out_value->int_value = runtime->freeze_depth > 0;
        else if (gk_streq(name, "halted")) out_value->int_value = runtime->halted;
    }
    return GK_OK;
}

void gk_runtime_register_default_bindings(GK_RuntimeRegistry *registry)
{
    gk_runtime_register_self(registry, "open", gk_self_open, 0);
    gk_runtime_register_self(registry, "close", gk_self_close, 0);
    gk_runtime_register_self(registry, "lock", gk_self_lock, 0);
    gk_runtime_register_self(registry, "unlock", gk_self_unlock, 0);
    gk_runtime_register_self(registry, "move", gk_self_move, 0);
    gk_runtime_register_self(registry, "play_anim", gk_self_play_anim, 0);
    gk_runtime_register_self(registry, "set_sprites", gk_self_set_sprites, 0);
    gk_runtime_register_self(registry, "set_sprite", gk_self_set_sprite, 0);
    gk_runtime_register_self(registry, "show", gk_self_show, 0);
    gk_runtime_register_self(registry, "hide", gk_self_hide, 0);
    gk_runtime_register_self(registry, "enable_collision", gk_self_enable_collision, 0);
    gk_runtime_register_self(registry, "disable_collision", gk_self_disable_collision, 0);
    gk_runtime_register_self(registry, "destroy", gk_self_destroy, 0);

    gk_runtime_register_system(registry, "block", gk_system_block, 0);
    gk_runtime_register_system(registry, "deny", gk_system_block, 0);
    gk_runtime_register_system(registry, "allow", gk_system_allow, 0);
    gk_runtime_register_system(registry, "accept", gk_system_allow, 0);
    gk_runtime_register_system(registry, "load", gk_system_load, 0);
    gk_runtime_register_system(registry, "set_flag", gk_system_set_flag, 0);
    gk_runtime_register_system(registry, "clear_flag", gk_system_clear_flag, 0);
    gk_runtime_register_system(registry, "freeze_player", gk_system_freeze_player, 0);
    gk_runtime_register_system(registry, "release_player", gk_system_release_player, 0);
    gk_runtime_register_system(registry, "fade_in", gk_system_fade_in, 0);
    gk_runtime_register_system(registry, "fade_out", gk_system_fade_out, 0);
    gk_runtime_register_system(registry, "noop", gk_system_noop, 0);
    gk_runtime_register_system(registry, "set_var", gk_system_set_var, 0);
    gk_runtime_register_system(registry, "clear_var", gk_system_clear_var, 0);
    gk_runtime_register_system(registry, "trace", gk_system_trace, 0);

    gk_runtime_register_call(registry, "text", gk_call_text, 0);
    gk_runtime_register_call(registry, "sfx", gk_call_sfx, 0);
    gk_runtime_register_call(registry, "video", gk_call_video, 0);
    gk_runtime_register_call(registry, "room", gk_call_room, 0);
    gk_runtime_register_call(registry, "has", gk_call_has, 0);
    gk_runtime_register_call(registry, "flag", gk_call_flag, 0);
    gk_runtime_register_call(registry, "input", gk_call_input, 0);
    gk_runtime_register_call(registry, "truthy", gk_call_truthy, 0);
    gk_runtime_register_call(registry, "eq", gk_call_eq, 0);
    gk_runtime_register_call(registry, "neq", gk_call_neq, 0);
    gk_runtime_register_call(registry, "gt", gk_call_gt, 0);
    gk_runtime_register_call(registry, "gte", gk_call_gte, 0);
    gk_runtime_register_call(registry, "lt", gk_call_lt, 0);
    gk_runtime_register_call(registry, "lte", gk_call_lte, 0);
    gk_runtime_register_call(registry, "contains", gk_call_contains, 0);
    gk_runtime_register_call(registry, "starts_with", gk_call_starts_with, 0);
    gk_runtime_register_call(registry, "ends_with", gk_call_ends_with, 0);
    gk_runtime_register_call(registry, "all", gk_call_all, 0);
    gk_runtime_register_call(registry, "any", gk_call_any, 0);
    gk_runtime_register_call(registry, "none", gk_call_none, 0);
    gk_runtime_register_call(registry, "open", gk_call_open, 0);
    gk_runtime_register_call(registry, "locked", gk_call_locked, 0);
    gk_runtime_register_call(registry, "blocked", gk_call_blocked, 0);
    gk_runtime_register_call(registry, "allowed", gk_call_allowed, 0);
    gk_runtime_register_call(registry, "destroyed", gk_call_destroyed, 0);
    gk_runtime_register_call(registry, "prop", gk_call_prop, 0);
    gk_runtime_register_call(registry, "var", gk_call_var, 0);
    gk_runtime_register_call(registry, "exists", gk_call_exists, 0);
    gk_runtime_register_call(registry, "missing", gk_call_missing, 0);
    gk_runtime_register_call(registry, "state", gk_call_state, 0);
}

void gk_runtime_print_bindings(const GK_RuntimeRegistry *registry)
{
    int i;
    printf("SELF BINDINGS\n");
    for (i = 0; i < registry->self_count; ++i)
    {
        printf("  !%s\n", registry->self_bindings[i].name);
    }
    printf("\nSYSTEM BINDINGS\n");
    for (i = 0; i < registry->system_count; ++i)
    {
        printf("  @%s\n", registry->system_bindings[i].name);
    }
    printf("\nCALL BINDINGS\n");
    for (i = 0; i < registry->call_count; ++i)
    {
        printf("  (%s)\n", registry->call_bindings[i].name);
    }
}

void gk_runtime_dump_state(const GK_Runtime *runtime)
{
    int i;
    printf("\nSTATE\n");
    printf("  blocked            = %d\n", runtime->blocked);
    printf("  allowed            = %d\n", runtime->allowed);
    printf("  gate_open          = %d\n", runtime->gate_open);
    printf("  gate_locked        = %d\n", runtime->gate_locked);
    printf("  destroyed          = %d\n", runtime->destroyed);
    printf("  visible            = %d\n", runtime->visible);
    printf("  collision_enabled  = %d\n", runtime->collision_enabled);
    printf("  freeze_depth       = %d\n", runtime->freeze_depth);
    printf("  halted             = %d\n", runtime->halted);
    printf("  current_room       = %s\n", runtime->current_room ? runtime->current_room : "<none>");
    printf("  pending_room       = %s\n", runtime->pending_room ? runtime->pending_room : "<none>");
    printf("  last_video         = %s\n", runtime->last_video ? runtime->last_video : "<none>");
    printf("  last_sfx           = %s\n", runtime->last_sfx ? runtime->last_sfx : "<none>");
    printf("  last_text          = %s\n", runtime->last_text ? runtime->last_text : "<none>");
    printf("  last_anim          = %s\n", runtime->last_anim ? runtime->last_anim : "<none>");
    printf("  sprite_set         = %s\n", runtime->sprite_set ? runtime->sprite_set : "<none>");
    printf("  position           = (%ld, %ld)\n", runtime->position_x, runtime->position_y);
    printf("  inventory          =");
    for (i = 0; i < runtime->inventory_count; ++i)
    {
        printf(" %s", runtime->inventory[i]);
    }
    printf("\n");
    printf("  flags              =");
    for (i = 0; i < runtime->flag_count; ++i)
    {
        printf(" %s=%d", runtime->flags[i].name, runtime->flags[i].value);
    }
    printf("\n");
    printf("  vars               =");
    for (i = 0; i < runtime->var_count; ++i)
    {
        printf(" %s=%s", runtime->vars[i].name, gk_runtime_value_string(&runtime->vars[i].value));
    }
    printf("\n");
}
