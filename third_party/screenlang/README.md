# ScreenLang DSL Modular C89 v0.5

ScreenLang DSL is a small fixed-storage parser, binder, bytecode compiler, cooker, and callback runtime for a Ren'Py-inspired screen language. It keeps core storage inside fixed-capacity structs and caller-provided buffers. The public umbrella API is `include/screenlang_dsl.h`; per-module wrapper headers live in `include/sldsl/`.

v0.5 keeps the strict portable Ren'Py subset from v0.4 and adds runtime integration hooks: condition callbacks, symbolic action parsing/dispatch, screen variables, a basic style table, a minimal integer layout resolver, and a cooked AST+bytecode binary format.

## Build

```sh
make
make test
./sldsl_cli examples/demo.screen
./sldsl_cli --strict examples/invalid.screen
./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_4.screen
./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --ui-run examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --styles examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --layout examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --cook examples/renpy_subset_v0_5.sld5 --compile-only examples/renpy_subset_v0_5.screen
./sldsl_cli --transpile examples/demo.screen
./sldsl_cli --bytecode examples/demo.screen
./sldsl_cli --run examples/demo.screen
./sldsl_cli --ui-run examples/demo.screen
./sldsl_cli --json examples/demo.screen
./sldsl_cli --bindings examples/demo.screen
./sldsl_cli --decl examples/declarative.screen
./sldsl_cli --serialize examples/demo.sbc --compile-only examples/demo.screen
./sldsl_cli --fuzz 8
```

Strict C89 validation used for the package:

```sh
make clean
make CFLAGS='-std=c89 -O2 -Wall -Wextra -Werror -pedantic -Iinclude -Isrc' test
```

## RenPy Subset v0.5 profile

Enable from C:

```c
SlDslParseOptions options;
sldsl_parse_options_renpy_subset(&options);
```

Enable from CLI:

```sh
./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_5.screen
```

The profile validates a portable, Python-free subset. It is not a full Ren'Py runtime: it parses and validates screens, compiles semantic bytecode, and forwards screens/displayables/properties/actions/conditions to the engine callback layer.

### Supported common displayables

```text
text, frame, window, vbox, hbox, fixed, button, textbutton, imagebutton,
add, bar, null, label, viewport, grid, side, imagemap, hotspot, hotbar,
timer, key, mousearea, dismiss, nearrect, input, vbar, drag, draggroup,
transform, areapicker
```

The extension registry remains available for engine-specific widgets.

### Supported symbolic actions

```text
Start(), Return(...), Jump("label"), Call("label"), Show("screen"),
Hide("screen"), ShowMenu("save"), ShowTransient("screen"),
ToggleScreen("screen"), MainMenu(), Quit(), NullAction(),
SetScreenVariable("name", value), SetScreenVar("name", value),
SetVariable("name", value), ToggleScreenVariable("name"), ToggleVariable("name"),
IncrementScreenVariable("name"), IncrementVariable("name")
```

`SlDslAction` parses action name and arguments. `sldsl_action_dispatch_expr` can apply builtin screen-variable mutations and then call an engine-supplied dispatcher.

### Conditions

Accepted simple conditions remain:

```text
if flag
if not flag
if var == value
if var != value
if var < value
if var <= value
if var > value
if var >= value
```

`ui-run` still treats unknown non-empty conditions as true by default. That behavior is intentional for expandable engines. A host can opt into `SLDSL_UNKNOWN_CONDITION_FALSE` through `SlDslEvalCallbacks.unknown_condition_policy`, but the default path remains unknown-is-true.

### Rejected Python forms

```renpy
$ renpy.notify("hi")
python:
    do_something()
textbutton "Buy" action Function(buy_item)
if inventory[item].durability > 10:
    text "Too complex"
```

See `examples/invalid_python_v0_4.screen`, `examples/invalid_action_v0_4.screen`, and `examples/invalid_condition_v0_4.screen`.

## v0.5 feature map

| Area | Status |
|---|---|
| RenPy subset profile | Kept: strict statement/property validation and Python rejection. |
| Unknown condition fallback | Preserved: unknown non-empty conditions evaluate true by default. |
| Condition callbacks | Added: `condition_begin` / `condition_end` in `SlDslUiCallbacks`. |
| Action parser/dispatcher | Added: `SlDslAction`, `SlDslActionDispatch`, `sldsl_action_parse`, `sldsl_action_dispatch_expr`. |
| Screen variables | Added: fixed table with set/get/apply-default helpers. |
| Style table | Added: `style` collection, parent lookup via `is`/`take`, inherited property lookup. |
| Layout resolver | Added: minimal integer boxes for screen/displayables, vbox/hbox/grid stacking, padding/spacing. |
| Cooked binary | Added: AST+bytecode `.sld5` via `--cook` and `sldsl_cooked_*` APIs. |
| Wrapper headers | Added/kept: `include/sldsl/*.h` for smaller includes. |
| C89 profile | Kept: fixed buffers, no required heap, no float math in core. |

## Runtime integration sketch

```c
SlDslRegistry reg;
SlDslParseOptions opt;
SlDslAst ast;
SlDslProgram program;
SlDslDiagList diags;
SlDslUiCallbacks ui;
SlDslEvalCallbacks eval;

sldsl_registry_init_builtins(&reg);
sldsl_parse_options_renpy_subset(&opt);
sldsl_diag_init(&diags);

if (sldsl_build_program(&reg, source, &opt, &ast, &program, &diags) == SLDSL_OK) {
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
    sldsl_execute_ui(&ast, &ui, my_user, &eval, my_eval_user);
}
```

## Syntax modes

Indented mode remains Ren'Py/Python-like:

```renpy
screen inventory:
    frame xpos 20 ypos 20:
        vbox:
            text "Items"
            textbutton "Use" action Return("use")
```

Declarative mode ignores indentation and uses `end` / `end N` to close blocks:

```renpy
screen inventory:
frame xpos 20 ypos 20:
vbox:
text "Items"
textbutton
"Use" action Return("use")
end 3
```

Use `--indent`, `--decl`, or `--auto` in the CLI, or set `SlDslParseOptions.parse_mode` to `SLDSL_PARSE_INDENTED`, `SLDSL_PARSE_DECLARATIVE`, or `SLDSL_PARSE_AUTO`.

## Main modules

| Module | Files | Job |
|---|---|---|
| API | `sldsl_api.c` | Version, parse defaults, and RenPy subset profile. |
| parser/semantics | `sldsl_parser.c`, `sldsl_semantics.c` | AST parsing and validation. |
| bytecode/runtime | `sldsl_bytecode.c`, `sldsl_vm.c`, `sldsl_execute.c` | Semantic program and callback execution. |
| action/screen vars | `sldsl_action.c` | Symbolic action parsing/dispatch and screen variable table. |
| style/layout | `sldsl_style.c`, `sldsl_layout.c` | Basic style collection and integer layout boxes. |
| cooker | `sldsl_cooker.c` | Cooked AST+bytecode binary. |
| CLI | `sldsl_cli.c` | Command-line tool. |
| public wrapper | `sldsl_public.c`, `include/sldsl/public.h` | Smaller workspace-oriented API. |
| fuzz | `sldsl_fuzz.c` | Deterministic parser smoke fuzz. |

## Win32 CLI

`src/sldsl_io.c` has a native Win32 backend. On Windows it uses `CreateFileA`, `ReadFile`, `WriteFile`, `CloseHandle`, and `GetStdHandle` instead of POSIX `open/read/write`. Build with:

```sh
mingw32-make -f Makefile.win32
```

The core remains fixed-buffer oriented and does not require dynamic allocation. See `docs/WIN32_CLI.md`.
