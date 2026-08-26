# ScreenLang DSL Modular v0.5 Notes

v0.5 extends the v0.4 RenPy subset with runtime/editor-facing hooks while keeping the same fixed-storage, C89-friendly profile.

## Added

| Area | v0.5 behavior |
|---|---|
| Condition callbacks | `SlDslUiCallbacks.condition_begin` and `condition_end` expose `if`, `elif`, `else`, and `showif` structure with an `active` flag. |
| Unknown condition policy | Default behavior remains truthy: unknown conditions execute in `ui-run`. Embedders may opt into `SLDSL_UNKNOWN_CONDITION_FALSE` / `SLDSL_CONDITION_UNKNOWN_FALSE`. |
| Action callbacks | `SlDslUiCallbacks.action` reports raw symbolic action clauses and `dispatch_action` receives parsed actions when possible. |
| Screen variables | `SlDslScreenVars` stores fixed-capacity screen variables. Built-in dispatch supports `SetScreenVariable`, `ToggleScreenVariable`, and `IncrementScreenVariable` aliases. |
| Style table | `SlDslStyleTable` extracts `style` blocks and style child properties into fixed tables. |
| Layout resolver | `SlDslLayout` resolves simple boxes for `fixed`, `frame`, `window`, `vbox`, `hbox`, `viewport`, text, buttons, bars, and related displayables. |
| Cooked binary | `sldsl_cooked_serialize_binary`, `sldsl_cooked_deserialize_binary`, and `sldsl_cook_source_binary` serialize AST + bytecode into an `SLD5` binary blob. |
| CLI smoke tools | Added `--styles`, `--layout`, and `--cook out.sld5` for editor/cooker workflows. |

## Intentional behavior

`ui-run` still treats unknown symbolic conditions as true. This is deliberate: the default runner is expandable and previews the optimistic branch unless the host provides a stricter evaluator or changes `unknown_condition_policy`.

## Example

```sh
./sldsl_cli --renpy-subset --ui-run examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --styles examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --layout examples/renpy_subset_v0_5.screen
./sldsl_cli --renpy-subset --cook examples/renpy_subset_v0_5.sld5 --compile-only examples/renpy_subset_v0_5.screen
```
