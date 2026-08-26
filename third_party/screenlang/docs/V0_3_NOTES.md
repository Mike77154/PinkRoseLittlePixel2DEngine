# v0.3 notes

This release turns the v0.2 parser/validator/walker into a more useful engine-facing package.

## Implemented

- Kept indentation-based authoring.
- Added declarative `:` + `end` / `end N` mode.
- Added auto parse mode.
- Added diagnostics for lines longer than the configured limit.
- Added symbol binding for screen params, defaults, loop variables, and actions.
- Added semantic bytecode opcodes.
- Added `sldsl_execute_ui` for renderer callbacks.
- Added external evaluator callbacks.
- Added binary program serialization/deserialization.
- Added hot reload compile-then-swap helper.
- Added fixed string interning.
- Added stable node IDs.
- Added compile-only, JSON-like AST dump, bindings dump, fuzz smoke, HUD example, and fake renderer.

## Deliberately still external

- Python expression evaluation.
- Real rendering backend.
- Real action dispatch.
- Save/rollback semantics.

Those belong to the host engine. ScreenLang keeps the source text and calls the host through callbacks.
