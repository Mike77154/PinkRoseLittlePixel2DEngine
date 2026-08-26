# Host API

ATL-N is intentionally agnostic. The host implements behavior through `ATLN_Host`.

```c
typedef struct ATLN_Host {
    void *user;
    ATLN_Result (*eval_expr)(void *user, ATLN_Value value, ATLN_Fixed *out_value);
    ATLN_Result (*set_property)(void *user, int target_id, ATLN_Span property_name, ATLN_Value value);
    ATLN_Result (*set_child)(void *user, int target_id, ATLN_Value child, ATLN_Bool has_transition, ATLN_Value transition);
    ATLN_Result (*transform_expr)(void *user, int target_id, ATLN_Value transform_expr);
    ATLN_Result (*contains_block)(void *user, int target_id, const ATLN_Program *program, int entry_pc);
    ATLN_Result (*begin_interpolation)(void *user, int target_id, ATLN_Span warper_name, ATLN_Value duration, const ATLN_PropAssign *props, const ATLN_Value *values, int first_prop, int prop_count, int *out_ticket);
    ATLN_Result (*poll_interpolation)(void *user, int ticket, ATLN_Bool *out_done);
    ATLN_Result (*call_function)(void *user, int target_id, ATLN_Value function_name, ATLN_Fixed shown_time, ATLN_Fixed animation_time, ATLN_Bool *out_done, ATLN_Fixed *out_delay);
    ATLN_Result (*emit_event)(void *user, int target_id, ATLN_Span event_name);
    unsigned long (*rand_u32)(void *user);
} ATLN_Host;
```

## Value policy

`ATLN_Value` can be:

- fixed number
- bool
- symbol
- string
- opaque expression
- none

The core evaluates numeric fixed literals by itself. Symbols and opaque expressions are sent to `eval_expr` when the VM needs a number, such as for `pause duration`, `time value`, or `repeat count`.

## Interpolation policy

The core does not interpolate actual transform fields. It calls `begin_interpolation`, then polls `poll_interpolation` until done. If no interpolation callback exists, ATL-N falls back to applying final property values immediately.

## Contains policy

`contains:` blocks are compiled into bytecode entry points. The host can create a child ATL-N instance with `atln_instance_init_at_pc` using that entry PC.
