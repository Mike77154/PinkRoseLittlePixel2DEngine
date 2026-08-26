#include "atln/atln.h"

#include <stdio.h>

static unsigned char g_arena[1024UL * 1024UL * 2UL];
static ATLN_Lane g_lanes[32];
static ATLN_JoinSlot g_joins[32];

static void print_span(ATLN_Span s)
{
    int i;
    i = 0;
    while (i < s.len) {
        putchar((unsigned char) s.ptr[i]);
        i = i + 1;
    }
}

static ATLN_Result host_eval(void *user, ATLN_Value value, ATLN_Fixed *out_value)
{
    (void) user;
    if (value.kind == ATLN_VALUE_FIXED || value.kind == ATLN_VALUE_BOOL || value.kind == ATLN_VALUE_INT) {
        *out_value = value.fixed_value;
    } else {
        *out_value = 0;
    }
    return ATLN_OK;
}

static ATLN_Result host_set_property(void *user, int target_id, ATLN_Span property_name, ATLN_Value value)
{
    (void) user;
    printf("target %d set ", target_id);
    print_span(property_name);
    printf(" = ");
    print_span(value.text);
    printf("\n");
    return ATLN_OK;
}

static ATLN_Result host_set_child(void *user, int target_id, ATLN_Value child, ATLN_Bool has_transition, ATLN_Value transition)
{
    (void) user;
    printf("target %d child ", target_id);
    print_span(child.text);
    if (has_transition) {
        printf(" with ");
        print_span(transition.text);
    }
    printf("\n");
    return ATLN_OK;
}

static ATLN_Result host_interp(void *user, int target_id, ATLN_Span warper_name, ATLN_Value duration, const ATLN_PropAssign *props, const ATLN_Value *values, int first_prop, int prop_count, int *out_ticket)
{
    int i;
    const ATLN_PropAssign *p;
    (void) user;
    (void) out_ticket;
    printf("target %d interp ", target_id);
    print_span(warper_name);
    printf(" duration ");
    print_span(duration.text);
    printf(" props:");
    i = 0;
    while (i < prop_count) {
        p = &props[first_prop + i];
        printf(" #%d=", p->property_symbol);
        print_span(values[p->value_index].text);
        i = i + 1;
    }
    printf("\n");
    return ATLN_OK;
}

static ATLN_Result host_poll(void *user, int ticket, ATLN_Bool *out_done)
{
    (void) user;
    (void) ticket;
    *out_done = ATLN_TRUE;
    return ATLN_OK;
}

static unsigned long host_rand(void *user)
{
    (void) user;
    return 0UL;
}

int main(void)
{
    const char *script;
    ATLN_Arena arena;
    ATLN_Program program;
    ATLN_Diagnostic diag;
    ATLN_BuildConfig cfg;
    ATLN_Result r;
    ATLN_Host host;
    ATLN_InstanceStorage storage;
    ATLN_Instance inst;
    script =
        "transform demo:\n"
        "    alpha 0.0 xalign 0.0\n"
        "    linear 0.25 alpha 1.0 xalign 1.0\n"
        "    pause 0.10\n"
        "    repeat 2\n";
    atln_arena_init(&arena, g_arena, sizeof(g_arena));
    atln_build_config_default(&cfg);
    r = atln_build_program(&arena, script, atln_cstr_len(script), &cfg, &program, &diag);
    if (r != ATLN_OK) {
        printf("build error %d at %d:%d %s\n", (int) r, diag.line, diag.column, diag.message);
        return 1;
    }
    host.user = 0;
    host.eval_expr = host_eval;
    host.set_property = host_set_property;
    host.set_child = host_set_child;
    host.transform_expr = 0;
    host.contains_block = 0;
    host.begin_interpolation = host_interp;
    host.poll_interpolation = host_poll;
    host.call_function = 0;
    host.emit_event = 0;
    host.rand_u32 = host_rand;
    storage.lanes = g_lanes;
    storage.lane_capacity = 32;
    storage.joins = g_joins;
    storage.join_capacity = 32;
    r = atln_instance_init(&inst, &program, "demo", 7, &host, &storage);
    if (r != ATLN_OK) {
        printf("init error %d\n", (int) r);
        return 1;
    }
    while (!atln_instance_is_idle(&inst)) {
        r = atln_instance_step(&inst, atln_fixed_from_int(1), 1024);
        if (r != ATLN_OK) {
            printf("runtime error %d\n", (int) r);
            return 1;
        }
    }
    return 0;
}
