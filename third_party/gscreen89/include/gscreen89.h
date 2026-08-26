#ifndef GSCREEN89_H
#define GSCREEN89_H

#ifdef __cplusplus
extern "C" {
#endif

#define GS89_VERSION_MAJOR 0
#define GS89_VERSION_MINOR 1
#define GS89_VERSION_PATCH 0

#define GS89_OK 0
#define GS89_ERR_NULL -1
#define GS89_ERR_FULL -2
#define GS89_ERR_BAD_ID -3
#define GS89_ERR_BAD_PARENT -4
#define GS89_ERR_BAD_RANGE -5
#define GS89_ERR_NOT_VISIBLE -6

#ifndef GS89_MAX_SCREENS
#define GS89_MAX_SCREENS 16
#endif

#ifndef GS89_MAX_WIDGETS
#define GS89_MAX_WIDGETS 256
#endif

#ifndef GS89_MAX_STYLES
#define GS89_MAX_STYLES 32
#endif

#ifndef GS89_MAX_TEXTS
#define GS89_MAX_TEXTS 256
#endif

#ifndef GS89_MAX_EVENTS
#define GS89_MAX_EVENTS 64
#endif

#ifndef GS89_NAME_MAX
#define GS89_NAME_MAX 32
#endif

#ifndef GS89_TEXT_MAX
#define GS89_TEXT_MAX 128
#endif

#define GS89_INVALID_ID 0

#define GS89_FIXED_SHIFT 16
#define GS89_FIXED_ONE 65536L

typedef long GS89_Fixed;
typedef unsigned long GS89_Color;

#define GS89_FIXED_FROM_INT(v) ((GS89_Fixed)((long)(v) * GS89_FIXED_ONE))
#define GS89_FIXED_TO_INT(v) ((int)((v) / GS89_FIXED_ONE))

typedef enum GS89_BoolTag {
    GS89_FALSE = 0,
    GS89_TRUE = 1
} GS89_Bool;

typedef enum GS89_WidgetKindTag {
    GS89_WIDGET_NONE = 0,
    GS89_WIDGET_ROOT = 1,
    GS89_WIDGET_PANEL = 2,
    GS89_WIDGET_LABEL = 3,
    GS89_WIDGET_BUTTON = 4,
    GS89_WIDGET_IMAGE = 5,
    GS89_WIDGET_IMAGE_BUTTON = 6,
    GS89_WIDGET_BAR = 7,
    GS89_WIDGET_VBOX = 8,
    GS89_WIDGET_HBOX = 9,
    GS89_WIDGET_GRID = 10,
    GS89_WIDGET_VIEWPORT = 11,
    GS89_WIDGET_WINDOW = 12
} GS89_WidgetKind;

typedef enum GS89_EventKindTag {
    GS89_EVENT_NONE = 0,
    GS89_EVENT_SHOW = 1,
    GS89_EVENT_HIDE = 2,
    GS89_EVENT_CLICK = 3,
    GS89_EVENT_HOVER = 4,
    GS89_EVENT_UNHOVER = 5,
    GS89_EVENT_FOCUS = 6,
    GS89_EVENT_BLUR = 7,
    GS89_EVENT_CHANGE = 8,
    GS89_EVENT_SUBMIT = 9,
    GS89_EVENT_CANCEL = 10
} GS89_EventKind;

typedef enum GS89_ActionSlotTag {
    GS89_ACTION_CLICK = 0,
    GS89_ACTION_HOVER = 1,
    GS89_ACTION_UNHOVER = 2,
    GS89_ACTION_FOCUS = 3,
    GS89_ACTION_BLUR = 4,
    GS89_ACTION_CHANGE = 5,
    GS89_ACTION_SUBMIT = 6,
    GS89_ACTION_CANCEL = 7,
    GS89_ACTION_COUNT = 8
} GS89_ActionSlot;

typedef enum GS89_BarModeTag {
    GS89_BAR_LEFT_RIGHT = 0,
    GS89_BAR_BOTTOM_TOP = 1
} GS89_BarMode;

typedef struct GS89_RectTag {
    int x;
    int y;
    int w;
    int h;
} GS89_Rect;

typedef struct GS89_InputTag {
    int mouse_x;
    int mouse_y;
    int mouse_down;
    int mouse_pressed;
    int mouse_released;
    int wheel_y;
    int key_up;
    int key_down;
    int key_left;
    int key_right;
    int key_accept;
    int key_cancel;
    int key_tab;
    int key_shift;
} GS89_Input;

typedef struct GS89_EventTag {
    int kind;
    int screen_id;
    int widget_id;
    int action_id;
    int value;
} GS89_Event;

typedef struct GS89_StyleTag {
    int used;
    GS89_Color bg;
    GS89_Color bg_hover;
    GS89_Color bg_down;
    GS89_Color fg;
    GS89_Color fg_off;
    GS89_Color border;
    GS89_Color bar_back;
    GS89_Color bar_fill;
    int border_size;
    int pad_left;
    int pad_top;
    int pad_right;
    int pad_bottom;
    int text_dx;
    int text_dy;
} GS89_Style;

typedef struct GS89_TextTag {
    int used;
    char value[GS89_TEXT_MAX];
} GS89_Text;

typedef struct GS89_WidgetTag {
    int used;
    int id;
    int screen_id;
    int parent_id;
    int first_child_id;
    int last_child_id;
    int prev_sibling_id;
    int next_sibling_id;
    int kind;
    int x;
    int y;
    int w;
    int h;
    int abs_x;
    int abs_y;
    int abs_w;
    int abs_h;
    int visible;
    int enabled;
    int focusable;
    int hovered;
    int down;
    int focused;
    int selected;
    int style_id;
    int text_id;
    int image_id;
    int image_hover_id;
    int image_down_id;
    int min_value;
    int max_value;
    int value;
    int step;
    int bar_mode;
    int scroll_x;
    int scroll_y;
    int clip_children;
    int spacing;
    int pad;
    int grid_cols;
    int grid_rows;
    int action_id[GS89_ACTION_COUNT];
} GS89_Widget;

typedef struct GS89_ScreenTag {
    int used;
    int id;
    char name[GS89_NAME_MAX];
    int visible;
    int modal;
    int layer;
    int root_widget_id;
} GS89_Screen;

typedef struct GS89_RendererTag {
    void *user;
    void (*draw_rect)(void *user, int x, int y, int w, int h, GS89_Color color);
    void (*draw_frame)(void *user, int x, int y, int w, int h, GS89_Color color);
    void (*draw_text)(void *user, int x, int y, const char *text, GS89_Color color);
    void (*draw_image)(void *user, int image_id, int x, int y, int w, int h);
    void (*clip_begin)(void *user, int x, int y, int w, int h);
    void (*clip_end)(void *user);
} GS89_Renderer;

typedef struct GS89_ContextTag {
    int screen_w;
    int screen_h;
    int last_error;
    int default_style_id;
    int hot_widget_id;
    int down_widget_id;
    int focus_widget_id;
    int prev_mouse_down;
    GS89_Screen screens[GS89_MAX_SCREENS];
    GS89_Widget widgets[GS89_MAX_WIDGETS];
    GS89_Style styles[GS89_MAX_STYLES];
    GS89_Text texts[GS89_MAX_TEXTS];
    GS89_Event events[GS89_MAX_EVENTS];
    int event_head;
    int event_tail;
    int event_count;
} GS89_Context;

GS89_Fixed gs89_fx_mul(GS89_Fixed a, GS89_Fixed b);
GS89_Fixed gs89_fx_div(GS89_Fixed a, GS89_Fixed b);
GS89_Fixed gs89_fx_lerp(GS89_Fixed a, GS89_Fixed b, GS89_Fixed t);

void gs89_input_clear(GS89_Input *input);
void gs89_init(GS89_Context *ctx, int screen_w, int screen_h);
void gs89_clear(GS89_Context *ctx);
const char *gs89_error_text(int code);
int gs89_last_error(const GS89_Context *ctx);

int gs89_style_create(GS89_Context *ctx);
int gs89_style_copy(GS89_Context *ctx, int source_style_id);
int gs89_style_set_box(GS89_Context *ctx, int style_id, GS89_Color bg, GS89_Color hover, GS89_Color down, GS89_Color border);
int gs89_style_set_text(GS89_Context *ctx, int style_id, GS89_Color fg, GS89_Color fg_off, int dx, int dy);
int gs89_style_set_padding(GS89_Context *ctx, int style_id, int left, int top, int right, int bottom);
int gs89_style_set_bar(GS89_Context *ctx, int style_id, GS89_Color back, GS89_Color fill);

int gs89_screen_create(GS89_Context *ctx, const char *name, int layer, int modal);
int gs89_screen_root(const GS89_Context *ctx, int screen_id);
int gs89_screen_show(GS89_Context *ctx, int screen_id);
int gs89_screen_hide(GS89_Context *ctx, int screen_id);
int gs89_screen_toggle(GS89_Context *ctx, int screen_id);
int gs89_screen_set_layer(GS89_Context *ctx, int screen_id, int layer);
int gs89_screen_find(const GS89_Context *ctx, const char *name);

int gs89_panel(GS89_Context *ctx, int parent_id, int x, int y, int w, int h);
int gs89_window(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *title);
int gs89_label(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *text);
int gs89_button(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *text, int action_id);
int gs89_image(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int image_id);
int gs89_image_button(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int image_id, int action_id);
int gs89_bar(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int min_value, int max_value, int value, int action_id);
int gs89_vbox(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int pad, int spacing);
int gs89_hbox(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int pad, int spacing);
int gs89_grid(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int cols, int rows, int pad, int spacing);
int gs89_viewport(GS89_Context *ctx, int parent_id, int x, int y, int w, int h);

int gs89_widget_set_rect(GS89_Context *ctx, int widget_id, int x, int y, int w, int h);
int gs89_widget_set_text(GS89_Context *ctx, int widget_id, const char *text);
int gs89_widget_set_style(GS89_Context *ctx, int widget_id, int style_id);
int gs89_widget_set_visible(GS89_Context *ctx, int widget_id, int visible);
int gs89_widget_set_enabled(GS89_Context *ctx, int widget_id, int enabled);
int gs89_widget_set_action(GS89_Context *ctx, int widget_id, int slot, int action_id);
int gs89_widget_set_image_states(GS89_Context *ctx, int widget_id, int base_image_id, int hover_image_id, int down_image_id);
int gs89_widget_set_scroll(GS89_Context *ctx, int widget_id, int x, int y);
int gs89_bar_set_value(GS89_Context *ctx, int widget_id, int value);
int gs89_bar_get_value(const GS89_Context *ctx, int widget_id);

const GS89_Widget *gs89_widget_get(const GS89_Context *ctx, int widget_id);
GS89_Widget *gs89_widget_ref(GS89_Context *ctx, int widget_id);
const char *gs89_widget_text(const GS89_Context *ctx, int widget_id);

void gs89_layout(GS89_Context *ctx);
void gs89_update(GS89_Context *ctx, const GS89_Input *input);
void gs89_render(GS89_Context *ctx, const GS89_Renderer *renderer);

int gs89_focus_next(GS89_Context *ctx, int dir);
int gs89_focus_set(GS89_Context *ctx, int widget_id);
int gs89_pick(GS89_Context *ctx, int x, int y);

int gs89_push_event(GS89_Context *ctx, int kind, int screen_id, int widget_id, int action_id, int value);
int gs89_poll_event(GS89_Context *ctx, GS89_Event *event_out);
void gs89_events_clear(GS89_Context *ctx);

#ifdef __cplusplus
}
#endif

#endif
