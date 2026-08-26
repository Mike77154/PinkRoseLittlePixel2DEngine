# GBAR89 Agnostic v0.3 Industrial

GBAR89 is a tiny C89-friendly bar/meter renderer for games, tools, embedded UI, retro engines, prototypes, software render tests, and terminal-style progress displays.

The core is deliberately renderer-agnostic: it does not know about SDL, OpenGL, DirectX, terminals, web canvas, fonts, filesystems, or malloc. It emits draw operations through callbacks, or records them into a fixed-size command buffer that can be replayed into any backend.

## Industrial upgrade highlights

This build expands GBAR89 from a HUD bar renderer into a portable meter/progress subsystem:

- C89 public API, no malloc in the core.
- Renderer-agnostic callback interface.
- Fixed command-buffer recording/replay, now including text commands.
- Normal, range, and symmetrical meter modes.
- Start-value/range bars for reload windows, safe zones, temperature ranges, parry windows, charge bands, etc.
- Text label abstraction inspired by immediate-mode progress overlays.
- Task/progress model with `completed`, `total`, `elapsed_ms`, `eta_ms`, `rate_per_second`, `postfix`, and refresh throttling.
- Indeterminate/pulsing progress animation with phase and block size.
- ASCII formatting helpers for terminal/log/debug output.
- Themes for health, boss, progress, terminal, mono, and toxic styles.
- Layout helpers for outer/inner/fill/range rectangles.
- Safer percent calculations for very large ranges.
- Health, progress, stamina, armor overlay, segmented, boss layered, and task-progress presets.
- Value ranges are arbitrary, not only 0-100.
- Fill directions: left-to-right, right-to-left, top-to-bottom, bottom-to-top, center-out, outside-in.
- Damage lag bars, overlay values, layered boss bars, segmented bars, markers, caps, and patterns.
- Validation/sanitize API and self-tests.

## Folder layout

```text
include/gbar89.h                       Public API
src/gbar89.c                           Core implementation
examples/gbar89_health_render_demo.c   Compatibility software-render demo
examples/gbar89_agnostic_showcase.c    Wider feature showcase
examples/gbar89_industrial_features.c  Console/ASCII industrial feature demo
tests/gbar89_selftest.c                Correctness/self-test suite
docs/API.md                            API overview
docs/INDUSTRIAL_NOTES.md               Design notes for the v0.3 upgrade
preview/                               Generated demo images after running examples
```

## Build

```sh
make
make test
```

Manual build example:

```sh
cc -std=c89 -Wall -Wextra -Werror -pedantic \
   -Iinclude src/gbar89.c examples/gbar89_agnostic_showcase.c \
   -o build/gbar89_agnostic_showcase
```

## Run demos

```sh
make run
```

Outputs:

```text
preview/gbar89_health_render.ppm
preview/gbar89_agnostic_showcase.ppm
console ASCII output for range/symmetry/task/indeterminate demos
```

## Minimal HUD usage

```c
#include "gbar89.h"

static void my_draw_rect(void *user, int x, int y, int w, int h,
                         unsigned long rgba)
{
    (void)user;
    /* Draw a rectangle using your renderer. */
}

void draw_hud(void)
{
    GBar89_Meter hp;
    GBar89_RenderOps ops;

    gbar89_preset_health(&hp);
    gbar89_set_rect(&hp, 32, 32, 240, 24);
    gbar89_set_range(&hp, 0, 250);
    gbar89_set_value(&hp, 173);
    gbar89_set_visual_value(&hp, 173);
    gbar89_set_lag_value(&hp, 210);
    gbar89_set_label_mode(&hp, GBAR89_LABEL_VALUE_MAX);
    gbar89_set_unit_text(&hp, "HP");

    ops.user = 0;
    ops.draw_rect = my_draw_rect;
    ops.draw_line = 0;
    ops.draw_sprite = 0;
    ops.draw_triangles = 0;
    ops.push_clip = 0;
    ops.pop_clip = 0;
    ops.draw_text = 0;       /* Optional: backend owns font/text drawing. */
    ops.measure_text = 0;    /* Optional: fallback is approx 6x8 text. */

    gbar89_draw(&hp, &ops);
}
```

## Range bar example

```c
GBar89_Meter reload;

/* Shows only the active band from 30 to 70. */
gbar89_preset_progress(&reload);
gbar89_set_rect(&reload, 40, 70, 260, 18);
gbar89_set_range(&reload, 0, 100);
gbar89_set_mode(&reload, GBAR89_MODE_RANGE);
gbar89_set_start_value(&reload, 30);
gbar89_set_start_visual_value(&reload, 30);
gbar89_set_value(&reload, 70);
gbar89_set_visual_value(&reload, 70);
gbar89_set_label_mode(&reload, GBAR89_LABEL_PERCENT);
```

## Symmetrical meter example

```c
GBar89_Meter temperature;

gbar89_init(&temperature);
gbar89_set_range(&temperature, -100, 100);
gbar89_set_mode(&temperature, GBAR89_MODE_SYMMETRICAL);
gbar89_set_symmetry_origin(&temperature, 0);
gbar89_set_value(&temperature, -35);
gbar89_set_visual_value(&temperature, -35);
```

## Task/progress example

```c
GBar89_Task task;
GBar89_Meter meter;
char line[160];

gbar89_task_init(&task, 1000);
gbar89_task_set_description(&task, "Cooking assets");
gbar89_task_advance(&task, 250);
gbar89_task_tick(&task, 1000);

gbar89_preset_task_progress(&meter);
gbar89_meter_from_task(&meter, &task);

/* Terminal/log/debug output. */
gbar89_format_task_ascii(&task, line, (int)sizeof(line), 24);
/* Example: Cooking assets [######------------------] 25% 250/1000 [00:01<00:03, 250/s] */
```

## Command-buffer usage

```c
GBar89_CommandBuffer buffer;
GBar89_RenderOps record_ops;
GBar89_RenderOps backend_ops;

/* backend_ops is your real renderer. */

gbar89_command_buffer_init(&buffer);
record_ops = gbar89_command_buffer_make_ops(&buffer);
gbar89_draw(&meter, &record_ops);
gbar89_command_buffer_replay(&buffer, &backend_ops);
```

## Design notes

- The core uses `unsigned long` RGBA colors in `0xRRGGBBAA` order.
- `draw_rect` is the only hard requirement for visual drawing.
- `draw_text` and `measure_text` are optional; GBAR89 formats labels, but the backend decides how to draw fonts.
- `push_clip`/`pop_clip` are recommended for clipped diagonal patterns and indeterminate effects.
- ASCII formatters are intentionally separate from rendering so terminal support does not pollute the graphics core.
- The task model is intentionally single-task struct based; multi-task orchestration belongs to the caller, array, ECS, or tool layer.
