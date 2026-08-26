#ifndef GBAR89_H
#define GBAR89_H

/*
    GBAR89 - agnostic C89 game/progress bar renderer.

    Design goals:
      - C89-friendly public API.
      - No malloc in the core.
      - No renderer dependency in the core.
      - Direct callbacks or command-buffer recording/replay.
      - Health, stamina, shield, armor, boss layers, loading/progress bars.
      - Industrial-style range bars, labels, tasks, ETA, refresh throttling.
*/

#ifdef __cplusplus
extern "C" {
#endif

#define GBAR89_VERSION_MAJOR 0
#define GBAR89_VERSION_MINOR 3
#define GBAR89_VERSION_PATCH 0
#define GBAR89_VERSION_STRING "0.3.0-industrial"

#ifndef GBAR89_MAX_MARKERS
#define GBAR89_MAX_MARKERS 32
#endif
#ifndef GBAR89_COMMAND_BUFFER_MAX_COMMANDS
#define GBAR89_COMMAND_BUFFER_MAX_COMMANDS 1024
#endif
#ifndef GBAR89_COMMAND_BUFFER_MAX_VERTICES
#define GBAR89_COMMAND_BUFFER_MAX_VERTICES 2048
#endif
#ifndef GBAR89_COMMAND_BUFFER_MAX_INDICES
#define GBAR89_COMMAND_BUFFER_MAX_INDICES 4096
#endif
#ifndef GBAR89_COMMAND_BUFFER_MAX_TEXT
#define GBAR89_COMMAND_BUFFER_MAX_TEXT 4096
#endif
#ifndef GBAR89_LABEL_TEXT_MAX
#define GBAR89_LABEL_TEXT_MAX 96
#endif
#ifndef GBAR89_UNIT_TEXT_MAX
#define GBAR89_UNIT_TEXT_MAX 16
#endif
#ifndef GBAR89_TASK_TEXT_MAX
#define GBAR89_TASK_TEXT_MAX 64
#endif

#define GBAR89_RGBA(r, g, b, a) \
    ((((unsigned long)(r) & 255UL) << 24) | \
     (((unsigned long)(g) & 255UL) << 16) | \
     (((unsigned long)(b) & 255UL) << 8)  | \
     ((unsigned long)(a) & 255UL))
#define GBAR89_RGB(r, g, b) GBAR89_RGBA((r), (g), (b), 255)

/* Draw flags. */
#define GBAR89_FLAG_DRAW_BACKGROUND     0x00000001L
#define GBAR89_FLAG_DRAW_BORDER         0x00000002L
#define GBAR89_FLAG_DRAW_FILL           0x00000004L
#define GBAR89_FLAG_DRAW_MARKERS        0x00000008L
#define GBAR89_FLAG_DRAW_PATTERN        0x00000010L
#define GBAR89_FLAG_DAMAGE_LAG          0x00000020L
#define GBAR89_FLAG_AUTO_STATE          0x00000040L
#define GBAR89_FLAG_DRAW_VALUE_OVERLAY  0x00000080L
#define GBAR89_FLAG_LAYERED             0x00000100L
#define GBAR89_FLAG_DRAW_LAYER_PIPS     0x00000200L
#define GBAR89_FLAG_SEGMENTED           0x00000400L
#define GBAR89_FLAG_DRAW_CAPS           0x00000800L
#define GBAR89_FLAG_INDETERMINATE       0x00001000L
#define GBAR89_FLAG_DRAW_LABEL          0x00002000L
#define GBAR89_FLAG_CLIP_FILL           0x00004000L
#define GBAR89_FLAG_DEFAULTS \
    (GBAR89_FLAG_DRAW_BACKGROUND | GBAR89_FLAG_DRAW_BORDER | \
     GBAR89_FLAG_DRAW_FILL)

/* Modes. Inspired by mature UI bar widgets: normal, range, symmetrical. */
#define GBAR89_MODE_NORMAL      0
#define GBAR89_MODE_RANGE       1
#define GBAR89_MODE_SYMMETRICAL 2

/* Directions. */
#define GBAR89_DIR_LEFT_TO_RIGHT 0
#define GBAR89_DIR_RIGHT_TO_LEFT 1
#define GBAR89_DIR_TOP_TO_BOTTOM 2
#define GBAR89_DIR_BOTTOM_TO_TOP 3
#define GBAR89_DIR_CENTER_OUT    4
#define GBAR89_DIR_OUTSIDE_IN    5

/* States. */
#define GBAR89_STATE_NORMAL   0
#define GBAR89_STATE_FINE     0
#define GBAR89_STATE_CAUTION  1
#define GBAR89_STATE_DANGER   2
#define GBAR89_STATE_POISONED 3
#define GBAR89_STATE_FROZEN   4
#define GBAR89_STATE_BURNING  5
#define GBAR89_STATE_SHIELDED 6
#define GBAR89_STATE_CUSTOM   7

/* Patterns. HORIZONTAL_STRIPES is intentionally the largest valid id. */
#define GBAR89_PATTERN_NONE               0
#define GBAR89_PATTERN_TICKS              1
#define GBAR89_PATTERN_VERTICAL_STRIPES   2
#define GBAR89_PATTERN_DOTS               3
#define GBAR89_PATTERN_DIAGONAL           4
#define GBAR89_PATTERN_CROSSHATCH         5
#define GBAR89_PATTERN_HORIZONTAL_STRIPES 6

/* Label modes. The backend draws text; the core only formats it. */
#define GBAR89_LABEL_NONE        0
#define GBAR89_LABEL_PERCENT     1
#define GBAR89_LABEL_VALUE       2
#define GBAR89_LABEL_VALUE_MAX   3
#define GBAR89_LABEL_TASK        4
#define GBAR89_LABEL_CUSTOM      5

/* Label anchors. Coordinates are top-left unless measure_text is supplied. */
#define GBAR89_LABEL_ANCHOR_LEFT          0
#define GBAR89_LABEL_ANCHOR_CENTER        1
#define GBAR89_LABEL_ANCHOR_RIGHT         2
#define GBAR89_LABEL_ANCHOR_OUTSIDE_RIGHT 3

/* Theme ids. */
#define GBAR89_THEME_DEFAULT    0
#define GBAR89_THEME_HEALTH     1
#define GBAR89_THEME_PROGRESS   2
#define GBAR89_THEME_TERMINAL   3
#define GBAR89_THEME_BOSS       4
#define GBAR89_THEME_MONO       5
#define GBAR89_THEME_TOXIC      6

/* Task flags. */
#define GBAR89_TASK_FLAG_STARTED       0x00000001L
#define GBAR89_TASK_FLAG_FINISHED      0x00000002L
#define GBAR89_TASK_FLAG_INDETERMINATE 0x00000004L
#define GBAR89_TASK_FLAG_VISIBLE       0x00000008L
#define GBAR89_TASK_FLAG_DISABLED      0x00000010L

/* Validation bits. */
#define GBAR89_VALIDATE_OK            0x00000000L
#define GBAR89_VALIDATE_NULL          0x00000001L
#define GBAR89_VALIDATE_RECT          0x00000002L
#define GBAR89_VALIDATE_RANGE         0x00000004L
#define GBAR89_VALIDATE_PADDING       0x00000008L
#define GBAR89_VALIDATE_MARKERS       0x00000010L
#define GBAR89_VALIDATE_LAYERS        0x00000020L
#define GBAR89_VALIDATE_SEGMENTS      0x00000040L
#define GBAR89_VALIDATE_PATTERN       0x00000080L
#define GBAR89_VALIDATE_OVERLAY_RANGE 0x00000100L
#define GBAR89_VALIDATE_DIRECTION     0x00000200L
#define GBAR89_VALIDATE_STATE         0x00000400L
#define GBAR89_VALIDATE_MODE          0x00000800L
#define GBAR89_VALIDATE_LABEL         0x00001000L

/* Formatter return values. */
#define GBAR89_FORMAT_OK        1
#define GBAR89_FORMAT_TRUNCATED 0

/* Public rectangle helper used by layout/getter APIs. */
typedef struct GBar89_Rect {
    int x;
    int y;
    int w;
    int h;
} GBar89_Rect;

typedef struct GBar89_Vertex {
    int x;
    int y;
    long u;
    long v;
    unsigned long color;
} GBar89_Vertex;

typedef struct GBar89_RenderOps {
    void *user;
    void (*draw_rect)(void *user, int x, int y, int w, int h,
                      unsigned long rgba);
    void (*draw_line)(void *user, int x1, int y1, int x2, int y2,
                      unsigned long rgba);
    void (*draw_sprite)(void *user, int sprite_id,
                        int sx, int sy, int sw, int sh,
                        int dx, int dy, int dw, int dh,
                        unsigned long tint_rgba);
    void (*draw_triangles)(void *user,
                           const GBar89_Vertex *vertices,
                           int vertex_count,
                           const int *indices,
                           int index_count,
                           int sprite_id);
    void (*push_clip)(void *user, int x, int y, int w, int h);
    void (*pop_clip)(void *user);
    void (*draw_text)(void *user, int x, int y, const char *text,
                      unsigned long rgba);
    int (*measure_text)(void *user, const char *text, int *w, int *h);
} GBar89_RenderOps;

typedef struct GBar89_Style {
    int border_size;
    int marker_size;
    int pip_size;
    int cap_size;
    int segment_gap;
    int padding_left;
    int padding_top;
    int padding_right;
    int padding_bottom;
    int label_padding;
    int label_shadow_offset;

    unsigned long background_color;
    unsigned long track_color;
    unsigned long border_color;
    unsigned long fill_color;
    unsigned long fill_high_color;
    unsigned long fill_mid_color;
    unsigned long fill_low_color;
    unsigned long poison_color;
    unsigned long frozen_color;
    unsigned long burning_color;
    unsigned long shielded_color;
    unsigned long custom_color;
    unsigned long lag_color;
    unsigned long overlay_color;
    unsigned long marker_color;
    unsigned long pattern_color;
    unsigned long pip_color;
    unsigned long cap_color;
    unsigned long label_color;
    unsigned long label_shadow_color;
    unsigned long finished_color;
    unsigned long pulse_color;
} GBar89_Style;

typedef struct GBar89_Meter {
    int x;
    int y;
    int w;
    int h;

    long min_value;
    long max_value;
    long value;
    long visual_value;
    long lag_value;
    long start_value;
    long start_visual_value;
    long symmetry_origin;

    long overlay_min_value;
    long overlay_max_value;
    long overlay_value;
    long overlay_visual_value;

    int direction;
    int overlay_direction;
    int state;
    int mode;
    long flags;

    int pattern_id;
    int pattern_step;
    int pattern_size;

    int marker_count;
    long markers[GBAR89_MAX_MARKERS];

    int layer_count;
    long layer_size;
    int segment_count;

    long visual_speed_per_second;
    long lag_speed_per_second;
    long overlay_speed_per_second;
    long start_speed_per_second;

    long indeterminate_phase;
    long indeterminate_speed_per_second;
    int indeterminate_block_percent;

    int label_mode;
    int label_anchor;
    char label_text[GBAR89_LABEL_TEXT_MAX];
    char unit_text[GBAR89_UNIT_TEXT_MAX];

    GBar89_Style style;
} GBar89_Meter;

typedef struct GBar89_Task {
    long id;
    long completed;
    long total;
    long initial;
    long elapsed_ms;
    long eta_ms;
    long rate_per_second;
    long refresh_interval_ms;
    long refresh_accum_ms;
    long flags;
    char description[GBAR89_TASK_TEXT_MAX];
    char postfix[GBAR89_TASK_TEXT_MAX];
} GBar89_Task;

typedef struct GBar89_Command {
    int type;
    int args[12];
    unsigned long rgba;
    int vertex_offset;
    int vertex_count;
    int index_offset;
    int index_count;
    int text_offset;
    int text_length;
} GBar89_Command;

typedef struct GBar89_CommandBuffer {
    GBar89_Command commands[GBAR89_COMMAND_BUFFER_MAX_COMMANDS];
    GBar89_Vertex vertices[GBAR89_COMMAND_BUFFER_MAX_VERTICES];
    int indices[GBAR89_COMMAND_BUFFER_MAX_INDICES];
    char text[GBAR89_COMMAND_BUFFER_MAX_TEXT];
    int command_count;
    int vertex_count;
    int index_count;
    int text_count;
    int overflow;
} GBar89_CommandBuffer;

void gbar89_init(GBar89_Meter *m);
void gbar89_init_style(GBar89_Style *s);
void gbar89_apply_theme(GBar89_Meter *m, int theme_id);
void gbar89_apply_style_theme(GBar89_Style *s, int theme_id);
void gbar89_set_rect(GBar89_Meter *m, int x, int y, int w, int h);
void gbar89_set_range(GBar89_Meter *m, long min_value, long max_value);
void gbar89_set_value(GBar89_Meter *m, long value);
void gbar89_set_visual_value(GBar89_Meter *m, long value);
void gbar89_set_lag_value(GBar89_Meter *m, long value);
void gbar89_set_start_value(GBar89_Meter *m, long value);
void gbar89_set_start_visual_value(GBar89_Meter *m, long value);
void gbar89_set_symmetry_origin(GBar89_Meter *m, long value);
void gbar89_set_mode(GBar89_Meter *m, int mode);
void gbar89_set_direction(GBar89_Meter *m, int direction);
void gbar89_set_state(GBar89_Meter *m, int state);
void gbar89_set_pattern(GBar89_Meter *m, int pattern_id,
                        int pattern_step, int pattern_size);
void gbar89_set_segments(GBar89_Meter *m, int segment_count, int gap);
void gbar89_set_layers(GBar89_Meter *m, int layer_count, long layer_size);
void gbar89_set_speeds(GBar89_Meter *m, long visual_speed_per_second,
                       long lag_speed_per_second,
                       long overlay_speed_per_second);
void gbar89_set_start_speed(GBar89_Meter *m, long start_speed_per_second);
void gbar89_set_indeterminate(GBar89_Meter *m, long phase1000,
                              long speed1000_per_second,
                              int block_percent1000);
void gbar89_set_label_mode(GBar89_Meter *m, int label_mode);
void gbar89_set_label_anchor(GBar89_Meter *m, int label_anchor);
void gbar89_set_label_text(GBar89_Meter *m, const char *text);
void gbar89_set_unit_text(GBar89_Meter *m, const char *text);
void gbar89_clear_markers(GBar89_Meter *m);
int gbar89_add_marker(GBar89_Meter *m, long value);
void gbar89_set_overlay_range(GBar89_Meter *m,
                              long min_value, long max_value);
void gbar89_set_overlay_value(GBar89_Meter *m, long value);
void gbar89_set_overlay_visual_value(GBar89_Meter *m, long value);
void gbar89_set_overlay_direction(GBar89_Meter *m, int direction);

long gbar89_clamp_long(long value, long low, long high);
long gbar89_clamp_value(const GBar89_Meter *m, long value);
long gbar89_percent1000(long value, long min_value, long max_value);
int gbar89_auto_state_for_value(long value, long min_value, long max_value);
long gbar89_validate_meter(const GBar89_Meter *m);
long gbar89_sanitize_meter(GBar89_Meter *m);
void gbar89_tick(GBar89_Meter *m, long dt_ms);
void gbar89_draw(const GBar89_Meter *m, const GBar89_RenderOps *ops);

int gbar89_get_outer_rect(const GBar89_Meter *m, GBar89_Rect *out_rect);
int gbar89_get_inner_rect(const GBar89_Meter *m, GBar89_Rect *out_rect);
int gbar89_get_fill_rect(const GBar89_Meter *m, GBar89_Rect *out_rect);
int gbar89_get_range_rect(const GBar89_Meter *m, GBar89_Rect *out_rect);
void gbar89_measure(const GBar89_Meter *m, int *out_w, int *out_h);

void gbar89_preset_health(GBar89_Meter *m);
void gbar89_preset_progress(GBar89_Meter *m);
void gbar89_preset_stamina(GBar89_Meter *m);
void gbar89_preset_boss_layered(GBar89_Meter *m, int layers,
                                long layer_size);
void gbar89_preset_armor_overlay(GBar89_Meter *m);
void gbar89_preset_segmented(GBar89_Meter *m, int segments);
void gbar89_preset_task_progress(GBar89_Meter *m);

void gbar89_task_init(GBar89_Task *task, long total);
void gbar89_task_set_description(GBar89_Task *task, const char *text);
void gbar89_task_set_postfix(GBar89_Task *task, const char *text);
void gbar89_task_set_total(GBar89_Task *task, long total);
void gbar89_task_set_completed(GBar89_Task *task, long completed);
void gbar89_task_advance(GBar89_Task *task, long amount);
void gbar89_task_tick(GBar89_Task *task, long dt_ms);
int gbar89_task_should_refresh(GBar89_Task *task, long dt_ms);
long gbar89_task_percent1000(const GBar89_Task *task);
void gbar89_meter_from_task(GBar89_Meter *meter, const GBar89_Task *task);
int gbar89_format_task_ascii(const GBar89_Task *task, char *out,
                             int out_size, int bar_width);
int gbar89_format_meter_ascii(const GBar89_Meter *meter, char *out,
                              int out_size, int bar_width);
int gbar89_format_time_ms(long ms, char *out, int out_size);

void gbar89_command_buffer_init(GBar89_CommandBuffer *buffer);
GBar89_RenderOps gbar89_command_buffer_make_ops(GBar89_CommandBuffer *buffer);
void gbar89_command_buffer_replay(const GBar89_CommandBuffer *buffer,
                                  const GBar89_RenderOps *ops);
int gbar89_command_buffer_overflowed(const GBar89_CommandBuffer *buffer);

/* Friendly aliases for the newer naming style. */
#define gbar89_style_default gbar89_init_style
#define gbar89_validate gbar89_validate_meter
#define gbar89_sanitize gbar89_sanitize_meter
#define gbar89_set_anim gbar89_set_speeds
#define gbar89_get_percent_10000(min_value, max_value, value) \
    (gbar89_percent1000((value), (min_value), (max_value)) * 10L)
#define gbar89_set_range_mode(m, enabled) \
    gbar89_set_mode((m), (enabled) ? GBAR89_MODE_RANGE : GBAR89_MODE_NORMAL)
#define gbar89_set_symmetrical_mode(m, enabled) \
    gbar89_set_mode((m), (enabled) ? GBAR89_MODE_SYMMETRICAL : GBAR89_MODE_NORMAL)

#ifdef __cplusplus
}
#endif

#endif
