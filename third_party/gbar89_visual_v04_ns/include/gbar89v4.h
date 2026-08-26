#ifndef GBAR89V4_H
#define GBAR89V4_H

/*
    GBAR89 - General Bar / Meter Renderer for C89

    Constraints:
    - C89 compatible.
    - No malloc, no free, no realloc.
    - No float or double in the library API or implementation.
    - Fixed-point helpers only.
    - Backend-agnostic: the user provides drawing callbacks.

    v0.2 additions:
    - Fixed command buffer render backend.
    - Real layered/boss bar value mapping.
    - Numeric overlay/shield bar.
    - Visual states and automatic low/critical thresholds.
    - Accessible rect patterns.
    - Masked fills for slanted/hex/diamond/custom-slice bars.
    - Fixed-point easing helpers and integrated value tweening.

    v0.3 additions:
    - Composable 2D effects: outline, shadow, extrusion, gloss, inner shadow.
    - Multiple procedural frames and procedural backgrounds.
    - Pixel-quantized fills and pixel-cell overlays.
    - Independent middle/ghost value band.
    - User-owned normalized vector glyphs repeated as meter units.

    v0.4 additions:
    - Full radial parity: outlines, extrusion, bevel frames, backgrounds and fill FX.
    - Segmented/dashed radial arcs, round/square caps and animated phase.
    - Radial middle band, markers, vector units, grids, ticks and sweep highlights.
    - Vertical rendering parity fixes, including orientation-aware gloss and segments.
*/

#ifdef __cplusplus
extern "C" {
#endif

#define GBAR89V4_VERSION_MAJOR 0
#define GBAR89V4_VERSION_MINOR 4
#define GBAR89V4_VERSION_PATCH 0

#define GBAR89V4_FIX_SHIFT 16
#define GBAR89V4_FIX_ONE   (1L << GBAR89V4_FIX_SHIFT)
#define GBAR89V4_FIX_HALF  (1L << (GBAR89V4_FIX_SHIFT - 1))

#define GBAR89V4_TRIG_SHIFT 10
#define GBAR89V4_TRIG_ONE   (1 << GBAR89V4_TRIG_SHIFT)

#ifndef GBAR89V4_MAX_RADIAL_STEPS
#define GBAR89V4_MAX_RADIAL_STEPS 64
#endif

#ifndef GBAR89V4_MAX_MARKERS
#define GBAR89V4_MAX_MARKERS 16
#endif

#ifndef GBAR89V4_MAX_LAYERS
#define GBAR89V4_MAX_LAYERS 8
#endif

#ifndef GBAR89V4_MAX_MASK_SLICES
#define GBAR89V4_MAX_MASK_SLICES 16
#endif

#ifndef GBAR89V4_MAX_VECTOR_POINTS
#define GBAR89V4_MAX_VECTOR_POINTS 32
#endif

#ifndef GBAR89V4_MAX_COMMANDS
#define GBAR89V4_MAX_COMMANDS 1024
#endif

#ifndef GBAR89V4_MAX_COMMAND_VERTICES
#define GBAR89V4_MAX_COMMAND_VERTICES 8192
#endif

#ifndef GBAR89V4_MAX_COMMAND_INDICES
#define GBAR89V4_MAX_COMMAND_INDICES 32768
#endif

#define GBAR89V4_INVALID_SPRITE (-1)

#define GBAR89V4_FLAG_NONE                0x00000000L
#define GBAR89V4_FLAG_CLAMP_VALUE         0x00000001L
#define GBAR89V4_FLAG_DRAW_BG             0x00000002L
#define GBAR89V4_FLAG_DRAW_BORDER         0x00000004L
#define GBAR89V4_FLAG_DAMAGE_LAG          0x00000008L
#define GBAR89V4_FLAG_SMOOTH_VALUE        0x00000010L
#define GBAR89V4_FLAG_DRAW_MARKERS        0x00000020L
#define GBAR89V4_FLAG_DRAW_OVERLAY        0x00000040L
#define GBAR89V4_FLAG_USE_VISUAL          0x00000080L
#define GBAR89V4_FLAG_INVERT_RATIO        0x00000100L
#define GBAR89V4_FLAG_LAYERED             0x00000200L
#define GBAR89V4_FLAG_DRAW_VALUE_OVERLAY  0x00000400L
#define GBAR89V4_FLAG_DRAW_PATTERN        0x00000800L
#define GBAR89V4_FLAG_USE_MASK            0x00001000L
#define GBAR89V4_FLAG_AUTO_STATE          0x00002000L
#define GBAR89V4_FLAG_STATE_BLINK         0x00004000L
#define GBAR89V4_FLAG_EASE_VALUE          0x00008000L
#define GBAR89V4_FLAG_DRAW_LAYER_PIPS     0x00010000L
#define GBAR89V4_FLAG_DRAW_MID_VALUE      0x00020000L
#define GBAR89V4_FLAG_DRAW_VECTOR_UNITS   0x00040000L
#define GBAR89V4_FLAG_PIXEL_QUANTIZE      0x00080000L

typedef long GBar89V4_Fix;

typedef enum GBar89V4_Result {
    GBAR89V4_OK = 0,
    GBAR89V4_ERR_NULL = -1,
    GBAR89V4_ERR_BAD_RANGE = -2,
    GBAR89V4_ERR_UNSUPPORTED = -3,
    GBAR89V4_ERR_FULL = -4,
    GBAR89V4_ERR_OVERFLOW = -5
} GBar89V4_Result;

typedef enum GBar89V4_Kind {
    GBAR89V4_KIND_LINEAR = 0,
    GBAR89V4_KIND_SEGMENTED = 1,
    GBAR89V4_KIND_SPRITE_CLIP = 2,
    GBAR89V4_KIND_NINESLICE = 3,
    GBAR89V4_KIND_RADIAL_PIE = 4,
    GBAR89V4_KIND_RADIAL_RING = 5
} GBar89V4_Kind;

typedef enum GBar89V4_Direction {
    GBAR89V4_DIR_LEFT_TO_RIGHT = 0,
    GBAR89V4_DIR_RIGHT_TO_LEFT = 1,
    GBAR89V4_DIR_TOP_TO_BOTTOM = 2,
    GBAR89V4_DIR_BOTTOM_TO_TOP = 3,
    GBAR89V4_DIR_CENTER_HORIZONTAL = 4,
    GBAR89V4_DIR_CENTER_VERTICAL = 5
} GBar89V4_Direction;

typedef enum GBar89V4_State {
    GBAR89V4_STATE_NORMAL = 0,
    GBAR89V4_STATE_LOW = 1,
    GBAR89V4_STATE_CRITICAL = 2,
    GBAR89V4_STATE_POISONED = 3,
    GBAR89V4_STATE_REGENERATING = 4,
    GBAR89V4_STATE_SHIELDED = 5,
    GBAR89V4_STATE_OVERHEAT = 6,
    GBAR89V4_STATE_LOCKED = 7,
    GBAR89V4_STATE_BROKEN = 8,
    GBAR89V4_STATE_CUSTOM = 9,
    GBAR89V4_STATE_COUNT = 10
} GBar89V4_State;

typedef enum GBar89V4_PatternKind {
    GBAR89V4_PATTERN_NONE = 0,
    GBAR89V4_PATTERN_VERTICAL_STRIPES = 1,
    GBAR89V4_PATTERN_HORIZONTAL_STRIPES = 2,
    GBAR89V4_PATTERN_CROSSHATCH = 3,
    GBAR89V4_PATTERN_DOTS = 4,
    GBAR89V4_PATTERN_TICKS = 5
} GBar89V4_PatternKind;

typedef enum GBar89V4_MaskKind {
    GBAR89V4_MASK_NONE = 0,
    GBAR89V4_MASK_SLANT_RIGHT = 1,
    GBAR89V4_MASK_SLANT_LEFT = 2,
    GBAR89V4_MASK_HEXAGON = 3,
    GBAR89V4_MASK_DIAMOND = 4,
    GBAR89V4_MASK_CUSTOM_SLICES = 5
} GBar89V4_MaskKind;

typedef enum GBar89V4_FrameKind {
    GBAR89V4_FRAME_SIMPLE = 0,
    GBAR89V4_FRAME_DOUBLE = 1,
    GBAR89V4_FRAME_BEVEL_OUT = 2,
    GBAR89V4_FRAME_BEVEL_IN = 3,
    GBAR89V4_FRAME_BRACKETS = 4,
    GBAR89V4_FRAME_RAIL = 5,
    GBAR89V4_FRAME_PIXEL = 6,
    GBAR89V4_FRAME_NONE = 7
} GBar89V4_FrameKind;

typedef enum GBar89V4_BackgroundKind {
    GBAR89V4_BG_SOLID = 0,
    GBAR89V4_BG_GRID = 1,
    GBAR89V4_BG_CHECKER = 2,
    GBAR89V4_BG_SCANLINES = 3,
    GBAR89V4_BG_DIAGONAL = 4,
    GBAR89V4_BG_DITHER = 5
} GBar89V4_BackgroundKind;

typedef enum GBar89V4_FxFlag {
    GBAR89V4_FX_NONE = 0x0000,
    GBAR89V4_FX_OUTER_OUTLINE = 0x0001,
    GBAR89V4_FX_DROP_SHADOW = 0x0002,
    GBAR89V4_FX_EXTRUDE = 0x0004,
    GBAR89V4_FX_INNER_SHADOW = 0x0008,
    GBAR89V4_FX_GLOSS = 0x0010,
    GBAR89V4_FX_FILL_GRID = 0x0020,
    GBAR89V4_FX_FILL_SCANLINES = 0x0040,
    GBAR89V4_FX_PIXEL_CELLS = 0x0080,
    GBAR89V4_FX_RADIAL_SPOKES = 0x0100,
    GBAR89V4_FX_RADIAL_RINGS = 0x0200,
    GBAR89V4_FX_RADIAL_TICKS = 0x0400,
    GBAR89V4_FX_RADIAL_SWEEP_HIGHLIGHT = 0x0800
} GBar89V4_FxFlag;

typedef enum GBar89V4_RadialCapKind {
    GBAR89V4_RADIAL_CAP_BUTT = 0,
    GBAR89V4_RADIAL_CAP_ROUND = 1,
    GBAR89V4_RADIAL_CAP_SQUARE = 2
} GBar89V4_RadialCapKind;

typedef enum GBar89V4_EaseKind {
    GBAR89V4_EASE_LINEAR = 0,
    GBAR89V4_EASE_IN_QUAD = 1,
    GBAR89V4_EASE_OUT_QUAD = 2,
    GBAR89V4_EASE_IN_OUT_QUAD = 3,
    GBAR89V4_EASE_SMOOTHSTEP = 4,
    GBAR89V4_EASE_OUT_CUBIC = 5
} GBar89V4_EaseKind;

typedef enum GBar89V4_CommandType {
    GBAR89V4_CMD_NONE = 0,
    GBAR89V4_CMD_RECT = 1,
    GBAR89V4_CMD_LINE = 2,
    GBAR89V4_CMD_SPRITE = 3,
    GBAR89V4_CMD_TRIANGLES = 4,
    GBAR89V4_CMD_PUSH_CLIP = 5,
    GBAR89V4_CMD_POP_CLIP = 6
} GBar89V4_CommandType;

typedef struct GBar89V4_Rect {
    int x;
    int y;
    int w;
    int h;
} GBar89V4_Rect;

typedef struct GBar89V4_VectorPoint {
    int x;
    int y;
} GBar89V4_VectorPoint;

typedef struct GBar89V4_Vertex {
    int x;
    int y;
    GBar89V4_Fix u;
    GBar89V4_Fix v;
    unsigned long color;
} GBar89V4_Vertex;

typedef struct GBar89V4_RenderOps {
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
                           const GBar89V4_Vertex *vertices, int vertex_count,
                           const int *indices, int index_count,
                           int sprite_id);

    void (*push_clip)(void *user, int x, int y, int w, int h);
    void (*pop_clip)(void *user);
} GBar89V4_RenderOps;

typedef struct GBar89V4_Command {
    int type;
    int sprite_id;
    unsigned long color;
    GBar89V4_Rect src;
    GBar89V4_Rect dst;
    int x1;
    int y1;
    int x2;
    int y2;
    int vertex_first;
    int vertex_count;
    int index_first;
    int index_count;
} GBar89V4_Command;

typedef struct GBar89V4_CommandBuffer {
    GBar89V4_Command commands[GBAR89V4_MAX_COMMANDS];
    int command_count;

    GBar89V4_Vertex vertices[GBAR89V4_MAX_COMMAND_VERTICES];
    int vertex_count;

    int indices[GBAR89V4_MAX_COMMAND_INDICES];
    int index_count;

    int overflow;
} GBar89V4_CommandBuffer;

typedef struct GBar89V4_MaskSlice {
    int y_percent;
    int h_percent;
    int inset_left;
    int inset_right;
} GBar89V4_MaskSlice;

typedef struct GBar89V4_Style {
    unsigned long color_bg;
    unsigned long color_fill;
    unsigned long color_lag;
    unsigned long color_border;
    unsigned long color_overlay;
    unsigned long color_empty;
    unsigned long color_marker;
    unsigned long color_pattern;
    unsigned long color_mid;
    unsigned long color_outline;
    unsigned long color_highlight;
    unsigned long color_shadow;
    unsigned long color_extrude;
    unsigned long color_gloss;
    unsigned long color_bg_detail;
    unsigned long color_unit_fill;
    unsigned long color_unit_empty;
    unsigned long color_unit_outline;

    unsigned long color_state_fill[GBAR89V4_STATE_COUNT];
    unsigned long color_state_border[GBAR89V4_STATE_COUNT];
    unsigned long color_layer_fill[GBAR89V4_MAX_LAYERS];
    unsigned long color_layer_lag[GBAR89V4_MAX_LAYERS];

    int sprite_bg;
    int sprite_fill;
    int sprite_lag;
    int sprite_overlay;
    int sprite_empty;
    int sprite_full;
    int sprite_partial;

    GBar89V4_Rect src_bg;
    GBar89V4_Rect src_fill;
    GBar89V4_Rect src_lag;
    GBar89V4_Rect src_overlay;
    GBar89V4_Rect src_empty;
    GBar89V4_Rect src_full;
    GBar89V4_Rect src_partial;

    int margin_left;
    int margin_top;
    int margin_right;
    int margin_bottom;

    int padding_left;
    int padding_top;
    int padding_right;
    int padding_bottom;

    int border_size;
    int segment_gap;
    int marker_size;

    int pattern_kind;
    int pattern_step;
    int pattern_size;

    int frame_kind;
    int frame_depth;
    int frame_gap;
    int frame_corner;
    int outline_size;
    int shadow_offset_x;
    int shadow_offset_y;
    int extrude_depth;
    int bg_kind;
    int bg_step;
    int bg_size;
    int pixel_size;
    int gloss_percent;

    int radial_segments;
    int radial_gap_deg;
    int radial_cap_kind;
    int radial_detail_rings;
    int radial_unit_radius_percent;
    int radial_marker_length_percent;
    int radial_phase_deg;

    unsigned long fx_flags;
} GBar89V4_Style;

typedef struct GBar89V4_Meter {
    int kind;
    int direction;
    long flags;

    long min_value;
    long max_value;
    long value;
    long visual_value;
    long lag_value;

    long smooth_speed;
    long lag_speed;

    long overlay_min_value;
    long overlay_max_value;
    long overlay_value;
    long overlay_visual_value;
    long overlay_speed;
    int overlay_direction;

    long mid_value;
    long mid_visual_value;
    long mid_speed;
    int mid_direction;

    GBar89V4_Rect rect;
    GBar89V4_Style style;

    int segments;

    int radial_start_deg;
    int radial_sweep_deg;
    int radial_inner_percent;
    int radial_steps;

    int layer_count;
    long layer_size;

    int marker_count;
    long markers[GBAR89V4_MAX_MARKERS];

    int state;
    GBar89V4_Fix low_ratio;
    GBar89V4_Fix critical_ratio;
    GBar89V4_Fix state_timer;
    GBar89V4_Fix blink_period;

    int mask_kind;
    int mask_amount;
    int mask_steps;
    int mask_slice_count;
    GBar89V4_MaskSlice mask_slices[GBAR89V4_MAX_MASK_SLICES];

    int ease_kind;
    GBar89V4_Fix ease_duration;
    GBar89V4_Fix ease_elapsed;
    long ease_start_value;
    long ease_target_value;
    int ease_active;

    const GBar89V4_VectorPoint *unit_points;
    int unit_point_count;
    int unit_closed;
    int unit_filled;
    int unit_count;
    int unit_padding;
    int unit_scale_percent;
} GBar89V4_Meter;

/* Fixed-point helpers. */
GBar89V4_Fix gbar89v4_fix_from_int(int v);
int gbar89v4_fix_to_int(GBar89V4_Fix v);
GBar89V4_Fix gbar89v4_fix_mul(GBar89V4_Fix a, GBar89V4_Fix b);
GBar89V4_Fix gbar89v4_fix_div(GBar89V4_Fix a, GBar89V4_Fix b);
GBar89V4_Fix gbar89v4_fix_clamp01(GBar89V4_Fix v);
long gbar89v4_lerp_long(long a, long b, GBar89V4_Fix t);
GBar89V4_Fix gbar89v4_ease(int ease_kind, GBar89V4_Fix t);

/* Initialization and configuration. */
void gbar89v4_style_default(GBar89V4_Style *style);
void gbar89v4_init(GBar89V4_Meter *meter);
void gbar89v4_set_rect(GBar89V4_Meter *meter, int x, int y, int w, int h);
void gbar89v4_set_range(GBar89V4_Meter *meter, long min_value, long max_value);
void gbar89v4_set_value(GBar89V4_Meter *meter, long value);
void gbar89v4_set_kind(GBar89V4_Meter *meter, int kind);
void gbar89v4_set_direction(GBar89V4_Meter *meter, int direction);
void gbar89v4_set_segments(GBar89V4_Meter *meter, int segments, int gap);
void gbar89v4_set_speeds(GBar89V4_Meter *meter, long smooth_speed, long lag_speed);
void gbar89v4_set_radial(GBar89V4_Meter *meter, int start_deg, int sweep_deg,
                       int inner_percent, int steps);
void gbar89v4_set_radial_style(GBar89V4_Meter *meter, int segments,
                             int gap_deg, int cap_kind,
                             int detail_rings, int unit_radius_percent);
void gbar89v4_set_radial_phase(GBar89V4_Meter *meter, int phase_deg);
void gbar89v4_set_nineslice(GBar89V4_Meter *meter,
                          int left, int top, int right, int bottom);
int gbar89v4_add_marker(GBar89V4_Meter *meter, long value);

/* Command buffer backend: fixed storage, no heap. */
void gbar89v4_command_buffer_init(GBar89V4_CommandBuffer *buffer);
GBar89V4_RenderOps gbar89v4_command_buffer_make_ops(GBar89V4_CommandBuffer *buffer);
void gbar89v4_command_buffer_replay(const GBar89V4_CommandBuffer *buffer,
                                  const GBar89V4_RenderOps *ops);
int gbar89v4_command_buffer_overflowed(const GBar89V4_CommandBuffer *buffer);

/* Layers / boss bars. */
void gbar89v4_set_layers(GBar89V4_Meter *meter, int layer_count, long layer_size);
void gbar89v4_set_layer_color(GBar89V4_Meter *meter, int layer_index,
                            unsigned long fill_rgba,
                            unsigned long lag_rgba);
int gbar89v4_layer_index_from_value(const GBar89V4_Meter *meter, long value);
long gbar89v4_layer_value_from_value(const GBar89V4_Meter *meter, long value);
GBar89V4_Fix gbar89v4_layer_ratio_from_value(const GBar89V4_Meter *meter,
                                         long value);
int gbar89v4_layer_count_filled(const GBar89V4_Meter *meter, long value);

/* Numeric overlay / shield bar. */
void gbar89v4_set_overlay_range(GBar89V4_Meter *meter,
                              long min_value, long max_value);
void gbar89v4_set_overlay_value(GBar89V4_Meter *meter, long value);
void gbar89v4_set_overlay_direction(GBar89V4_Meter *meter, int direction);
GBar89V4_Fix gbar89v4_overlay_ratio(const GBar89V4_Meter *meter);

/* Independent middle / ghost value band. */
void gbar89v4_set_mid_value(GBar89V4_Meter *meter, long value);
void gbar89v4_set_mid_speed(GBar89V4_Meter *meter, long speed);
void gbar89v4_set_mid_direction(GBar89V4_Meter *meter, int direction);
GBar89V4_Fix gbar89v4_mid_ratio(const GBar89V4_Meter *meter);

/* Composable 2D styling operations. */
void gbar89v4_set_frame(GBar89V4_Meter *meter, int frame_kind,
                      int depth, int gap, int corner_length);
void gbar89v4_set_outline(GBar89V4_Meter *meter, int size,
                        unsigned long color_rgba);
void gbar89v4_set_background(GBar89V4_Meter *meter, int bg_kind,
                           int step, int size,
                           unsigned long detail_rgba);
void gbar89v4_set_fx_flags(GBar89V4_Meter *meter, unsigned long fx_flags);
void gbar89v4_set_pixel_size(GBar89V4_Meter *meter, int pixel_size);

/* User-owned normalized vector glyph (coordinates 0..1000). */
void gbar89v4_set_unit_vector(GBar89V4_Meter *meter,
                            const GBar89V4_VectorPoint *points,
                            int point_count, int closed, int filled,
                            int unit_count, int padding,
                            int scale_percent);

/* States. */
void gbar89v4_set_state(GBar89V4_Meter *meter, int state);
void gbar89v4_set_state_thresholds(GBar89V4_Meter *meter,
                                 GBar89V4_Fix low_ratio,
                                 GBar89V4_Fix critical_ratio);
void gbar89v4_set_state_color(GBar89V4_Meter *meter, int state,
                            unsigned long fill_rgba,
                            unsigned long border_rgba);
int gbar89v4_get_state(const GBar89V4_Meter *meter);

/* Patterns and masks. */
void gbar89v4_set_pattern(GBar89V4_Meter *meter, int pattern_kind,
                        int step, int size);
void gbar89v4_set_mask(GBar89V4_Meter *meter, int mask_kind,
                     int amount_px, int steps);
void gbar89v4_clear_mask_slices(GBar89V4_Meter *meter);
int gbar89v4_add_mask_slice(GBar89V4_Meter *meter, int y_percent,
                          int h_percent, int inset_left,
                          int inset_right);

/* Easing animation. */
void gbar89v4_set_easing(GBar89V4_Meter *meter, int ease_kind,
                       GBar89V4_Fix duration_seconds);

/* Evaluation and update. */
long gbar89v4_clamp_value(const GBar89V4_Meter *meter, long value);
GBar89V4_Fix gbar89v4_ratio_from_value(const GBar89V4_Meter *meter, long value);
GBar89V4_Fix gbar89v4_display_ratio_from_value(const GBar89V4_Meter *meter,
                                           long value);
GBar89V4_Fix gbar89v4_current_ratio(const GBar89V4_Meter *meter);
int gbar89v4_ratio_to_pixels(GBar89V4_Fix ratio, int pixels);
void gbar89v4_tick(GBar89V4_Meter *meter, GBar89V4_Fix dt_seconds);

/* Drawing. */
void gbar89v4_draw(const GBar89V4_Meter *meter, const GBar89V4_RenderOps *ops);

/* Small integer trigonometry for fixed radial generation. */
int gbar89v4_sin_deg(int deg);
int gbar89v4_cos_deg(int deg);

#ifdef __cplusplus
}
#endif

#endif
