# ATL-N / Ren'Py ATL Compatibility Map

The target is Ren'Py ATL compatibility with an agnostic host model.

## Supported in this expanded base

| Ren'Py ATL feature | ATL-N status |
|---|---|
| `transform name:` | Parsed, compiled, runnable. |
| `transform name(params):` | Parameters captured; `atln_params` can parse/bind/curry signatures. |
| `image name:` ATL block | Parsed as unit kind `IMAGE`; runnable by name. |
| `show name:` / `scene name:` ATL block | Parsed as unit kind `SHOW` / `SCENE`; runnable by name. |
| Indented ATL blocks | Supported. |
| Non-indented ATL blocks | Supported through braces/semicolons and loose top-level bodies. |
| Property statement | Multi-property line supported. |
| Number/pause statement | `pause x` and bare number supported. |
| Interpolation | Inline and block form supported. |
| Dynamic `warp expr duration ...` | Parsed; host can evaluate warper expression. |
| Built-in warper names | Ren'Py base names and Penner-name table implemented as fixed-point functions. |
| `knot` spline syntax | Parsed/stored; `atln_spline` supplies deterministic interpolation helpers. |
| `clockwise/counterclockwise circles` | Parsed/stored; circular helper available. |
| `pass` | Compiled to no-op. |
| `repeat` / `repeat count` | Compiled as local block repeat. |
| `block:` | Supported. |
| Consecutive `parallel:` | Greedily grouped by parser; fork/join runtime. |
| Consecutive `choice:` | Greedily grouped by parser; weighted selection runtime. |
| `animation` | Runtime flag switches intent to animation timebase. |
| `on event:` | Event handlers compiled; external `send_event` dispatches. |
| `on hover, idle:` | Multiple events share one handler block. |
| Displayable statement | String/expression/name statements are passed to host. |
| `displayable with transition` | Parsed and passed to host. |
| Transform expression statement | Passed to host `transform_expr`. |
| `contains child` | Passed to host as child set. |
| `contains:` block | Compiled as child-entry PC and passed to host. |
| Consecutive `contains:` | `atln_contains` provides Fixed-style grouping helpers. |
| `function name` | Host callback with `st`/`at` fixed-point timebases. |
| `time value` | Fixed-point gate relative to current block frame. |
| `event name` | Dispatches into handlers or host event callback. |
| Replacing transforms | `atln_replace` provides chain matching and property-bank inheritance helpers. |
| Prediction | `atln_predict` traverses values/bytecode and calls host prediction hooks. |
| ATL transitions | `atln_transition` supports `old_widget`/`new_widget` argument capture/state. |
| Matrix and 3D state | `atln_matrix` and `atln_render` provide transform/color matrices and render intent. |

## Intentional host boundaries

| Area | ATL-N boundary |
|---|---|
| Full Python expression behavior | The core captures expression spans and calls a host evaluator. |
| Actual rendering | The core emits render intent; host owns surfaces, GPU, scene graph, and model backend. |
| Asset prediction | The core traverses; host decides what to load or prewarm. |
| Custom Ren'Py objects | The core passes symbolic values; host maps them to native objects. |

## Extension model

Host engines can add properties and warpers through `ATLN_ExtensionTable` while keeping strict Ren'Py mode available.

```c
const char *extra_props[] = { "camera_shake", "portrait_mouth" };
const char *extra_warpers[] = { "overshoot_hard" };
ATLN_ExtensionTable ext;
ext.properties = extra_props;
ext.property_count = 2;
ext.warpers = extra_warpers;
ext.warper_count = 1;
```
