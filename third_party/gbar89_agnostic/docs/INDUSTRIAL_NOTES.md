# Industrial Upgrade Notes

This note explains what was deliberately borrowed conceptually from mature progress/meter systems while keeping GBAR89 small, C89, renderer-agnostic, and no-malloc.

## LVGL-style widget ideas

Implemented:

- Normal mode.
- Range/start-value mode.
- Symmetrical-origin mode.
- Style/theme separation.
- Layout getters for inner/fill/range rectangles.

Kept GBAR89-specific:

- No object tree.
- No dependency on LVGL draw contexts.
- No built-in animation engine beyond `gbar89_tick`.
- No heap allocation.

## Dear ImGui-style progress overlay ideas

Implemented:

- Simple overlay label modes.
- Optional text measurement callback.
- Optional text draw callback.
- Command-buffer text replay.

Kept GBAR89-specific:

- No immediate-mode UI context.
- No float fraction API in the core.
- No font ownership.
- No renderer/backend dependency.

## Rich/tqdm/terminal-progress ideas

Implemented:

- Task model with description, total, completed, elapsed, ETA, rate, postfix.
- Unknown-total/indeterminate task support.
- Refresh throttling helper.
- ASCII meter/task formatters.
- Elapsed/ETA time formatting.

Kept GBAR89-specific:

- No threads.
- No terminal control sequences in the core.
- No stdout/stderr ownership.
- No dynamic column system; callers can compose output around the formatter.

## Why these boundaries matter

GBAR89 should stay useful in engines, embedded displays, terminals, test harnesses, and custom software renderers. The safest architecture is still:

```text
state/model -> draw commands or ASCII string -> caller-owned backend
```

The upgrade adds industrial behaviors, but avoids turning the core into a large UI framework.
