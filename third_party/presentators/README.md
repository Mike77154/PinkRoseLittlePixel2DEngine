# presentators

`presentators` is a **C89** presentation and composition layer for taking an already-rendered framebuffer, applying deterministic output policy, compositing fixed-point commands, and presenting into a final backend.

## Iteration 5 goals

This pass pushes the library further toward a serious **universal presentation layer** with three richer upgrades:

- **post-fx parameters** that are portable in the public API and usable today in the `memory` backend
- **a D3D11 shader path with post-fx constant-buffer uploads** and sampler selection bridged from presentation policy
- **more aggressive command execution by tile bins** so large command lists can be replayed tile-local while preserving draw order

## Current state

### Strong today
- Portable core in `src/pr_core.c`
- 16.16 fixed-point math in `src/pr_fixed.c`
- `memory` backend
- `null` backend
- incremental stage composition
- dirty-region and dirty-tile tracking
- tile-aware blit/source composition for large draws
- CPU fixed-point 3D seed in `src/pr_scene3d.c`
- command batching through `PR_CommandBuffer`
- atlas/sprite style composition through `pr_frame_desc_subrect`
- stable command/material batch planning through `pr_command_list_build_batches`

### Compatibility / legacy oriented
- `win32-gdi`
- `win32-opengl-legacy`
- `win32-dx9`

### Modern backend path
- `win32-d3d11`

### Honest scaffold only
- `vulkan-scaffold`

## New public pieces in iteration 5

### Post-fx state

```c
void pr_postfx_desc_default(PR_PostFXDesc *postfx);
int  pr_presenter_set_postfx(PR_Presenter *presenter, const PR_PostFXDesc *postfx);
void pr_presenter_get_postfx(PR_Presenter *presenter, PR_PostFXDesc *out_postfx);
```

With this public type:

```c
typedef struct PR_PostFXDesc {
    int enabled;
    pr_fixed brightness;
    pr_fixed contrast;
    pr_fixed saturation;
    pr_fixed scanline_strength;
    pr_u32 tint_color;
} PR_PostFXDesc;
```

The parameters are fixed-point and backend-friendly. The `memory` backend applies them directly, which keeps the feature testable even off Windows.

### Presentation sampler bridge

`PR_OutputPolicy` now carries:

```c
PR_SamplerMode present_sampler;
```

This lets the final presentation pass force nearest, force linear, or inherit from the existing filter policy. The D3D11 backend uses it to pick the fullscreen-quad sampler.

### Iteration 4 pieces that remain

### Stable batch planning

```c
int pr_command_list_build_batches(const PR_CommandList *list,
                                  PR_CommandBatchDesc *out_batches,
                                  int max_batches,
                                  int *out_total_batches);
```

Supporting public types:

```c
typedef enum PR_CommandMaterialClass {
    PR_MATERIAL_NONE = 0,
    PR_MATERIAL_SOLID_COLOR = 1,
    PR_MATERIAL_TEXTURE_NEAREST = 2,
    PR_MATERIAL_TEXTURE_LINEAR = 3,
    PR_MATERIAL_TEXTURE_NEAREST_MODULATED = 4,
    PR_MATERIAL_TEXTURE_LINEAR_MODULATED = 5
} PR_CommandMaterialClass;

typedef struct PR_CommandBatchDesc {
    PR_CommandKind kind;
    PR_CommandMaterialClass material_class;
    int first_index;
    int count;
} PR_CommandBatchDesc;
```

Batches are **stable runs** of compatible commands. The planner does **not** reorder draw order.

## New internals in iteration 4

### CPU compositor batching

The core compositor now groups compatible consecutive commands into batches and executes batch-specialized paths for:

- clear runs
- solid fill-rect runs
- frame-rect runs
- line runs
- blit runs that share source/filter/modulation material

This keeps rendering deterministic while cutting repeated per-command setup.

### More fast paths

This pass also adds a new **clipped fast-copy path** for tiled composition cases where a source frame is still eligible for direct copy but the draw is being processed tile by tile.

That matters because iteration 3 introduced tile-clipped composition, and this pass lets same-size, nearest, unrotated copies stay on a fast path even inside clipped tile passes.

### D3D11 backend upgrade

New backend source remains:

```text
src/backends/pr_backend_d3d11.c
```

The backend now does this:

- creates a D3D11 device/context
- prefers a DXGI 1.2 swap chain path for HWNDs
- uploads stage bytes into a shader-readable texture
- renders a fullscreen textured quad through a small HLSL shader path
- uses `Present1` dirty rectangles when the modern swap chain is available
- falls back to plain `Present` when the older swap-chain path is the only option

This keeps the library identity intact:

- the **core** still owns fixed-point composition
- the **backend** is a presentation accelerator, not a scene renderer

## Existing iteration 3 features that remain

- tile-aware composition and presentation heuristics
- multi-region dirty tracking
- compose-only mode
- read-only stage view
- sub-rectangle frame/target views
- dynamic command buffer
- fixed-point 3D seed module

## Examples

- `example_memory`
- `example_scene3d`
- `example_incremental`

## Tests

Current suite covers:

- memory backend presentation
- backend probing and API contracts
- incremental keep-stage presentation
- fixed-point 3D depth-tested draw
- compose-only stage access
- command buffer + subrect blit
- multi-region dirty tracking
- tile-size API and dirty-tile tracking
- target subrect views
- stable command/material batch planning
- batched command execution correctness
- D3D11 probe metadata expectations
- present-sampler policy roundtrip
- memory-backend post-fx application
- tile-binned command execution order

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
