# API overview

ScreenLang DSL exposes one umbrella header:

```c
#include "screenlang_dsl.h"
```

Small wrapper headers are also available under `include/sldsl/` for projects that prefer narrower includes.

## Parse/validate

```c
SlDslRegistry registry;
SlDslAst ast;
SlDslDiagList diags;
SlDslParseOptions options;

sldsl_registry_init_builtins(&registry);
sldsl_parse_options_default(&options);
options.parse_mode = SLDSL_PARSE_AUTO;
sldsl_diag_init(&diags);
sldsl_parse_source(&registry, source, "demo.screen", &options, &ast, &diags);
```

`SLDSL_PARSE_INDENTED` keeps Python/RenPy-like indentation. `SLDSL_PARSE_DECLARATIVE` uses `end` / `end N`. `SLDSL_PARSE_AUTO` selects declarative when explicit `end` lines are present.

For the strict portable RenPy subset profile:

```c
sldsl_parse_options_renpy_subset(&options);
sldsl_parse_source(&registry, source, "hud.screen", &options, &ast, &diags);
```

The subset profile enables strict unknown statement/property checks, disables raw/Python lines, validates portable symbolic actions, and restricts conditions to simple flag/comparison expressions.

## Build a semantic program

```c
SlDslProgram program;

if (sldsl_build_program(&registry, source, &options, &ast, &program, &diags) == SLDSL_OK) {
    /* AST + semantic bytecode are ready. */
}
```

The bytecode contains semantic opcodes such as `SCREEN_BEGIN`, `DISPLAYABLE_BEGIN`, `PROP_SET`, `IF_BEGIN`, `FOR_BEGIN`, `USE`, `DEFAULT`, and `ACTION`.

## Semantic UI execution

For engine integration, use the AST executor with callbacks:

```c
SlDslUiCallbacks ui;
SlDslEvalCallbacks eval;

sldsl_zero(&ui, (int)sizeof(ui));
sldsl_zero(&eval, (int)sizeof(eval));

eval.unknown_condition_policy = SLDSL_UNKNOWN_CONDITION_TRUE;
ui.screen_begin = my_screen_begin;
ui.displayable_begin = my_displayable_begin;
ui.property = my_property;
ui.action = my_action;
ui.condition_begin = my_condition_begin;
ui.condition_end = my_condition_end;
ui.dispatch_action = my_dispatch_action;

sldsl_execute_ui(&ast, &ui, ui_user, &eval, eval_user);
```

v0.5 adds `condition_begin` / `condition_end` so editors and renderers can see `if`, `elif`, `else`, and `showif` structure. Unknown non-empty conditions remain true by default; hosts can still provide `eval.eval_bool` or opt into `SLDSL_UNKNOWN_CONDITION_FALSE`.

## Symbolic actions and screen variables

```c
SlDslScreenVars vars;
SlDslActionDispatch dispatch;

sldsl_screen_vars_init(&vars);
sldsl_zero(&dispatch, (int)sizeof(dispatch));
dispatch.screen_vars = &vars;
dispatch.update_screen_vars = 1;
dispatch.dispatch = my_native_action_dispatch;

sldsl_action_dispatch_expr(&dispatch, &ast, node_index, "textbutton",
                           "[SetScreenVariable(\"page\", \"stats\"), ToggleScreenVariable(\"blink\")] ");
```

`SlDslAction` stores the action name, raw args, and split positional/keyword argument values. The built-in dispatcher handles fixed-storage screen-variable mutations and forwards engine-owned actions to the host callback.

## Style table

```c
SlDslStyleTable styles;

sldsl_style_table_init(&styles);
sldsl_style_table_build(&ast, &styles, &diags);

/* Looks through local properties and inherited parent styles. */
const char *color = sldsl_style_table_get(&styles, "danger_text", "color", "#ffffff");
```

Style declarations are collected from `style` blocks. Parent links are read from `is` / `take` clauses.

## Layout preview

```c
SlDslLayoutOptions layout_options;
SlDslLayout layout;

sldsl_layout_options_default(&layout_options);
layout_options.root_w = 640;
layout_options.root_h = 480;

sldsl_layout_init(&layout);
sldsl_layout_resolve(&ast, 0, &layout_options, &layout);
```

The resolver is intentionally minimal and integer-only. It produces preview boxes for screens/displayables, `vbox`, `hbox`, `grid`, fixed/frame/window-style containers, text, buttons, and bars. Real rendering, clipping, font metrics, transforms, and interaction hit-testing remain engine-owned.

## Cooked AST + bytecode binary

```c
unsigned char buffer[65536];
int size;

sldsl_cooked_serialize_binary(&ast, &program, buffer, (int)sizeof(buffer), &size);
sldsl_cooked_deserialize_binary(buffer, size, &ast2, &program2);
```

The v0.5 cooked format uses the `SLD5` magic and stores AST nodes, clauses, and semantic bytecode in one blob.

## Program-only binary bytecode

```c
unsigned char buffer[16 + SLDSL_MAX_INSTRUCTIONS * 16];
int size;

sldsl_program_serialize_binary(&program, buffer, (int)sizeof(buffer), &size);
sldsl_program_deserialize_binary(buffer, size, &program);
```

This older `.sbc` path remains available when only the semantic program is needed.

## Smaller public wrapper

`include/sldsl/public.h` exposes a workspace-oriented facade that avoids exposing the large AST/registry/program structs to simple consumers:

```c
int bytes = sldsl_public_workspace_size();
/* allocate or reserve a suitably aligned workspace buffer */
sldsl_public_compile(workspace, bytes, source, SLDSL_PUBLIC_PARSE_AUTO, emit_diags, user);
sldsl_public_dump_ast(workspace, emit, user);
```
