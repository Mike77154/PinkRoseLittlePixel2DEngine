# ATL-N Expression Bridge

ATL uses host expressions in durations, property values, callbacks, transition arguments, warpers, and transform parameters. ATL-N stores these as `ATLN_VALUE_EXPR`, `ATLN_VALUE_SYMBOL`, or `ATLN_VALUE_RAW` and evaluates them through callbacks.

```c
typedef struct ATLN_ExprHost {
    void *user;
    ATLN_Result (*eval)(void *user, ATLN_Span expr,
                        ATLN_Fixed shown_time,
                        ATLN_Fixed anim_time,
                        ATLN_Value *out_value);
    ATLN_Result (*resolve)(void *user, ATLN_Span name,
                           ATLN_Value *out_value);
} ATLN_ExprHost;
```

This lets an embedding host provide:

- a Ren'Py/Python-compatible evaluator
- a tiny custom expression evaluator
- precompiled expression bytecode
- static symbol lookup
- tooling-only validation without execution

The ATL-N core does not embed a language runtime. That keeps the core C89, arena-only, and portable.
