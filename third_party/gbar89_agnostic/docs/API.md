# GBAR89 API Overview

GBAR89 v0.3 is split into four small layers:

```text
GBar89_Meter          Visual/logical meter state
GBar89_RenderOps      Backend callback table
GBar89_CommandBuffer  Fixed command recording/replay
GBar89_Task           Progress/task model for tools and loading screens
```

## Main types

### `GBar89_Meter`

Holds the logical and visual state of a bar:

- rectangle
- range
- current value
- visual value
- lag value
- start/range value
- symmetrical origin
- overlay value
- direction
- mode
- style
- flags
- markers
- layers
- segments
- indeterminate animation phase
- label mode/text/unit

### `GBar89_RenderOps`

Backend callback table. The only required visual callback is:

```c
void (*draw_rect)(void *user, int x, int y, int w, int h,
                  unsigned long rgba);
```

Optional callbacks:

```c
void (*draw_line)(...);
void (*draw_sprite)(...);
void (*draw_triangles)(...);
void (*push_clip)(...);
void (*pop_clip)(...);
void (*draw_text)(void *user, int x, int y, const char *text,
                  unsigned long rgba);
int  (*measure_text)(void *user, const char *text, int *w, int *h);
```

If `draw_line` is missing, simple lines degrade to rectangles. If text callbacks are missing, labels are simply skipped by the renderer, but ASCII formatting still works.

### `GBar89_CommandBuffer`

A fixed-size command buffer. It records draw operations and can replay them into any backend. v0.3 records text commands too.

### `GBar89_Task`

A small task/progress model:

```c
long completed;
long total;
long elapsed_ms;
long eta_ms;
long rate_per_second;
long refresh_interval_ms;
char description[GBAR89_TASK_TEXT_MAX];
char postfix[GBAR89_TASK_TEXT_MAX];
```

Use this for loading screens, asset cooking, export/import tasks, debug tooling, file operations, or terminal/log progress.

## Lifecycle

```c
GBar89_Meter m;

gbar89_init(&m);
gbar89_set_rect(&m, 20, 20, 300, 24);
gbar89_set_range(&m, 0, 100);
gbar89_set_value(&m, 75);
gbar89_set_visual_value(&m, 75);
gbar89_draw(&m, &ops);
```

## Themes

```c
gbar89_apply_theme(&m, GBAR89_THEME_DEFAULT);
gbar89_apply_theme(&m, GBAR89_THEME_HEALTH);
gbar89_apply_theme(&m, GBAR89_THEME_PROGRESS);
gbar89_apply_theme(&m, GBAR89_THEME_TERMINAL);
gbar89_apply_theme(&m, GBAR89_THEME_BOSS);
gbar89_apply_theme(&m, GBAR89_THEME_MONO);
gbar89_apply_theme(&m, GBAR89_THEME_TOXIC);
```

For style-only use:

```c
GBar89_Style style;
gbar89_init_style(&style);
gbar89_apply_style_theme(&style, GBAR89_THEME_BOSS);
```

## Presets

```c
gbar89_preset_health(&m);
gbar89_preset_progress(&m);
gbar89_preset_stamina(&m);
gbar89_preset_boss_layered(&m, 3, 1000);
gbar89_preset_armor_overlay(&m);
gbar89_preset_segmented(&m, 10);
gbar89_preset_task_progress(&m);
```

## Modes

### Normal

```c
gbar89_set_mode(&m, GBAR89_MODE_NORMAL);
```

Draws from the minimum toward the current value.

### Range

```c
gbar89_set_mode(&m, GBAR89_MODE_RANGE);
gbar89_set_start_value(&m, 30);
gbar89_set_start_visual_value(&m, 30);
gbar89_set_value(&m, 70);
gbar89_set_visual_value(&m, 70);
```

Draws the active band between start and value.

### Symmetrical

```c
gbar89_set_range(&m, -100, 100);
gbar89_set_mode(&m, GBAR89_MODE_SYMMETRICAL);
gbar89_set_symmetry_origin(&m, 0);
gbar89_set_value(&m, -45);
```

Draws from an origin to the current value. Useful for temperature, polarity, balance, sanity, alignment, force, etc.

## Directions

```c
gbar89_set_direction(&m, GBAR89_DIR_LEFT_TO_RIGHT);
gbar89_set_direction(&m, GBAR89_DIR_RIGHT_TO_LEFT);
gbar89_set_direction(&m, GBAR89_DIR_TOP_TO_BOTTOM);
gbar89_set_direction(&m, GBAR89_DIR_BOTTOM_TO_TOP);
gbar89_set_direction(&m, GBAR89_DIR_CENTER_OUT);
gbar89_set_direction(&m, GBAR89_DIR_OUTSIDE_IN);
```

Range/symmetrical mode works best with the linear horizontal/vertical directions.

## Labels

```c
gbar89_set_label_mode(&m, GBAR89_LABEL_PERCENT);
gbar89_set_label_mode(&m, GBAR89_LABEL_VALUE);
gbar89_set_label_mode(&m, GBAR89_LABEL_VALUE_MAX);
gbar89_set_label_mode(&m, GBAR89_LABEL_TASK);
gbar89_set_label_mode(&m, GBAR89_LABEL_CUSTOM);

gbar89_set_label_anchor(&m, GBAR89_LABEL_ANCHOR_CENTER);
gbar89_set_label_anchor(&m, GBAR89_LABEL_ANCHOR_LEFT);
gbar89_set_label_anchor(&m, GBAR89_LABEL_ANCHOR_RIGHT);
gbar89_set_label_anchor(&m, GBAR89_LABEL_ANCHOR_OUTSIDE_RIGHT);

gbar89_set_label_text(&m, "HP");
gbar89_set_unit_text(&m, "hp");
```

The core formats label text; your backend owns the actual font renderer.

## Indeterminate progress

```c
m.flags |= GBAR89_FLAG_INDETERMINATE;
gbar89_set_indeterminate(&m, 0, 350, 300);
gbar89_tick(&m, 16);
```

Parameters are phase `0..999`, speed in percent-1000 units per second, and block width in percent-1000 units.

## Task/progress model

```c
GBar89_Task task;
GBar89_Meter meter;

gbar89_task_init(&task, 1000);
gbar89_task_set_description(&task, "Loading");
gbar89_task_set_postfix(&task, "stage=mesh");
gbar89_task_advance(&task, 64);
gbar89_task_tick(&task, 16);

if (gbar89_task_should_refresh(&task, 16)) {
    gbar89_preset_task_progress(&meter);
    gbar89_meter_from_task(&meter, &task);
    gbar89_draw(&meter, &ops);
}
```

Unknown-total tasks use `total <= 0` and become indeterminate.

## ASCII formatting

```c
char out[160];

gbar89_format_meter_ascii(&m, out, (int)sizeof(out), 24);
gbar89_format_task_ascii(&task, out, (int)sizeof(out), 24);
gbar89_format_time_ms(123000, out, (int)sizeof(out));
```

ASCII output is useful for terminals, logs, unit tests, and CI.

## Damage lag

```c
m.flags |= GBAR89_FLAG_DAMAGE_LAG;
gbar89_set_value(&m, 40);
gbar89_set_visual_value(&m, 40);
gbar89_set_lag_value(&m, 75);
```

## Overlay

```c
m.flags |= GBAR89_FLAG_DRAW_VALUE_OVERLAY;
gbar89_set_overlay_range(&m, 0, 100);
gbar89_set_overlay_value(&m, 35);
gbar89_set_overlay_visual_value(&m, 35);
gbar89_set_overlay_direction(&m, GBAR89_DIR_RIGHT_TO_LEFT);
```

## Boss layers

```c
gbar89_set_range(&m, 0, 3000);
gbar89_set_layers(&m, 3, 1000);
m.flags |= GBAR89_FLAG_LAYERED | GBAR89_FLAG_DRAW_LAYER_PIPS;
gbar89_set_value(&m, 2450);
```

The visible bar displays the current layer progress; pips indicate additional layers above the visible layer.

## Segmented bars

```c
gbar89_set_segments(&m, 12, 3);
m.flags |= GBAR89_FLAG_SEGMENTED;
```

## Layout helpers

```c
GBar89_Rect rect;

gbar89_get_outer_rect(&m, &rect);
gbar89_get_inner_rect(&m, &rect);
gbar89_get_fill_rect(&m, &rect);
gbar89_get_range_rect(&m, &rect);
gbar89_measure(&m, &w, &h);
```

## Validation

```c
long problems;

problems = gbar89_validate_meter(&m);
if (problems != GBAR89_VALIDATE_OK) {
    gbar89_sanitize_meter(&m);
}
```

Validation bits include invalid rects, ranges, padding, markers, layers, segments, patterns, overlay range, direction, state, mode, and label configuration.
