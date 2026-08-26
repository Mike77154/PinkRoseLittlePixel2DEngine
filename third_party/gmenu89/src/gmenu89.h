#ifndef GMENU89_H
#define GMENU89_H

/*
    gmenu89
    Agnostic menu logic library for C89.

    Design goals:
    - C89-compatible public API.
    - No dynamic memory allocation.
    - No floating point. GMENU_FX is fixed point.
    - No renderer, no input backend, no scripting language/parser.
    - The host owns drawing, sound, persistence and game actions.
*/

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GMENU_MAX_MENUS
#define GMENU_MAX_MENUS 64
#endif

#ifndef GMENU_MAX_ITEMS
#define GMENU_MAX_ITEMS 512
#endif

#ifndef GMENU_MAX_CHOICES
#define GMENU_MAX_CHOICES 1024
#endif

#ifndef GMENU_MAX_STACK
#define GMENU_MAX_STACK 32
#endif

#ifndef GMENU_MAX_STYLES
#define GMENU_MAX_STYLES 64
#endif

#ifndef GMENU_MAX_GROUPS
#define GMENU_MAX_GROUPS 32
#endif

#ifndef GMENU_MAX_GROUP_LINKS
#define GMENU_MAX_GROUP_LINKS 512
#endif

#ifndef GMENU_MAX_DRAW_CMDS
#define GMENU_MAX_DRAW_CMDS 2048
#endif

#ifndef GMENU_MAX_EVENTS
#define GMENU_MAX_EVENTS 128
#endif

#ifndef GMENU_TEXT_MAX
#define GMENU_TEXT_MAX 64
#endif

#ifndef GMENU_HELP_MAX
#define GMENU_HELP_MAX 160
#endif

#ifndef GMENU_FX_SHIFT
#define GMENU_FX_SHIFT 8
#endif

#define GMENU_VERSION_MAJOR 1
#define GMENU_VERSION_MINOR 1
#define GMENU_VERSION_PATCH 0

#define GMENU_ID_NONE (-1)
#define GMENU_TRUE 1
#define GMENU_FALSE 0

#define GMENU_FX_ONE ((long)1 << GMENU_FX_SHIFT)
#define GMENU_FX_HALF (GMENU_FX_ONE >> 1)

typedef long GMENU_FX;

enum GMENU_Result {
    GMENU_OK = 0,
    GMENU_ERR_NULL = -1,
    GMENU_ERR_FULL = -2,
    GMENU_ERR_BAD_ID = -3,
    GMENU_ERR_EMPTY = -4,
    GMENU_ERR_DISABLED = -5,
    GMENU_ERR_HIDDEN = -6,
    GMENU_ERR_STACK_FULL = -7,
    GMENU_ERR_STACK_EMPTY = -8,
    GMENU_ERR_NO_SELECTION = -9,
    GMENU_ERR_BAD_RANGE = -10,
    GMENU_ERR_NOT_SELECTABLE = -11
};

enum GMENU_ItemType {
    GMENU_ITEM_NONE = 0,
    GMENU_ITEM_LABEL = 1,
    GMENU_ITEM_SEPARATOR = 2,
    GMENU_ITEM_ACTION = 3,
    GMENU_ITEM_SUBMENU = 4,
    GMENU_ITEM_BACK = 5,
    GMENU_ITEM_TOGGLE = 6,
    GMENU_ITEM_INT_SLIDER = 7,
    GMENU_ITEM_FX_SLIDER = 8,
    GMENU_ITEM_CHOICE = 9,
    GMENU_ITEM_CUSTOM = 10
};

enum GMENU_LayoutKind {
    GMENU_LAYOUT_MANUAL = 0,
    GMENU_LAYOUT_VERTICAL = 1,
    GMENU_LAYOUT_HORIZONTAL = 2,
    GMENU_LAYOUT_GRID = 3,
    GMENU_LAYOUT_STACK = 4,
    GMENU_LAYOUT_TABS = 5,
    GMENU_LAYOUT_RADIAL = 6
};

enum GMENU_Direction {
    GMENU_DIR_UP = 0,
    GMENU_DIR_DOWN = 1,
    GMENU_DIR_LEFT = 2,
    GMENU_DIR_RIGHT = 3
};

enum GMENU_Input {
    GMENU_INPUT_NONE = 0,
    GMENU_INPUT_UP = 1,
    GMENU_INPUT_DOWN = 2,
    GMENU_INPUT_LEFT = 3,
    GMENU_INPUT_RIGHT = 4,
    GMENU_INPUT_ACCEPT = 5,
    GMENU_INPUT_CANCEL = 6,
    GMENU_INPUT_HOME = 7,
    GMENU_INPUT_END = 8,
    GMENU_INPUT_PAGE_UP = 9,
    GMENU_INPUT_PAGE_DOWN = 10,
    GMENU_INPUT_TAB_NEXT = 11,
    GMENU_INPUT_TAB_PREV = 12,
    GMENU_INPUT_POINTER_ACCEPT = 13
};

enum GMENU_EventType {
    GMENU_EVENT_NONE = 0,
    GMENU_EVENT_ACTION = 1,
    GMENU_EVENT_CHANGE = 2,
    GMENU_EVENT_VALUE_CHANGED = 2,
    GMENU_EVENT_MENU_ENTER = 3,
    GMENU_EVENT_MENU_LEAVE = 4,
    GMENU_EVENT_FOCUS = 5,
    GMENU_EVENT_FOCUS_CHANGED = 5,
    GMENU_EVENT_BACK = 6,
    GMENU_EVENT_CANCEL = 7,
    GMENU_EVENT_CUSTOM_ACCEPT = 8,
    GMENU_EVENT_STACK_OVERFLOW = 9,
    GMENU_EVENT_NAVIGATE = 10,
    GMENU_EVENT_HOVER_CHANGED = 11,
    GMENU_EVENT_ACTIVE_CHANGED = 12,
    GMENU_EVENT_PRESS = 13,
    GMENU_EVENT_RELEASE = 14,
    GMENU_EVENT_GROUP_FOCUS = 15,
    GMENU_EVENT_STYLE_CHANGED = 16,
    GMENU_EVENT_FRAME_BEGIN = 17,
    GMENU_EVENT_FRAME_END = 18,
    GMENU_EVENT_VALIDATION_ERROR = 19
};

enum GMENU_DrawType {
    GMENU_DRAW_NONE = 0,
    GMENU_DRAW_MENU = 1,
    GMENU_DRAW_ITEM = 2
};

enum GMENU_DrawCmdType {
    GMENU_DRAW_CMD_NONE = 0,
    GMENU_DRAW_CMD_PANEL = 1,
    GMENU_DRAW_CMD_RECT = 2,
    GMENU_DRAW_CMD_TEXT = 3,
    GMENU_DRAW_CMD_VALUE_TEXT = 4,
    GMENU_DRAW_CMD_ICON = 5,
    GMENU_DRAW_CMD_SLIDER = 6,
    GMENU_DRAW_CMD_CURSOR = 7,
    GMENU_DRAW_CMD_SEPARATOR = 8,
    GMENU_DRAW_CMD_CHECK = 9,
    GMENU_DRAW_CMD_CLIP_BEGIN = 10,
    GMENU_DRAW_CMD_CLIP_END = 11
};

enum GMENU_Align {
    GMENU_ALIGN_START = 0,
    GMENU_ALIGN_CENTER = 1,
    GMENU_ALIGN_END = 2,
    GMENU_ALIGN_STRETCH = 3
};

/* Item flags. */
#define GMENU_ITEM_DISABLED       0x00000001L
#define GMENU_ITEM_HIDDEN         0x00000002L
#define GMENU_ITEM_SELECTABLE     0x00000004L
#define GMENU_ITEM_READONLY       0x00000008L
#define GMENU_ITEM_WRAP_VALUE     0x00000010L
#define GMENU_ITEM_CLOSE_ON_ACCEPT 0x00000020L
#define GMENU_ITEM_DIRTY          0x00000040L

/* Menu flags. */
#define GMENU_MENU_WRAP_CURSOR    0x00000001L
#define GMENU_MENU_SCROLL         0x00000002L
#define GMENU_MENU_REMEMBER       0x00000004L
#define GMENU_MENU_VALUE_FIRST    0x00000008L
#define GMENU_MENU_GRID_COLUMN_MAJOR 0x00000010L

/* Draw flags are copied from item/menu state and from selection state. */
#define GMENU_DRAW_SELECTED       0x00000001L
#define GMENU_DRAW_DISABLED       0x00000002L
#define GMENU_DRAW_HIDDEN         0x00000004L
#define GMENU_DRAW_HAS_VALUE      0x00000008L
#define GMENU_DRAW_HAS_HELP       0x00000010L
#define GMENU_DRAW_FOCUSED        0x00000020L
#define GMENU_DRAW_ACTIVE         0x00000040L
#define GMENU_DRAW_HOVERED        0x00000080L
#define GMENU_DRAW_PRESSED        0x00000100L
#define GMENU_DRAW_CHECKED        0x00000200L
#define GMENU_DRAW_DIRTY          0x00000400L

/* State bits consumed by renderers, tests and debug tooling. */
#define GMENU_STATE_NORMAL        0x00000000L
#define GMENU_STATE_SELECTED      0x00000001L
#define GMENU_STATE_FOCUSED       0x00000002L
#define GMENU_STATE_ACTIVE        0x00000004L
#define GMENU_STATE_DISABLED      0x00000008L
#define GMENU_STATE_HOVERED       0x00000010L
#define GMENU_STATE_PRESSED       0x00000020L
#define GMENU_STATE_CHECKED       0x00000040L
#define GMENU_STATE_DIRTY         0x00000080L
#define GMENU_STATE_HIDDEN        0x00000100L
#define GMENU_STATE_READONLY      0x00000200L

/* Default style-independent geometry values, in fixed point units. */
#define GMENU_DEFAULT_ITEM_W (160L * GMENU_FX_ONE)
#define GMENU_DEFAULT_ITEM_H (16L * GMENU_FX_ONE)
#define GMENU_DEFAULT_GAP_X  (4L * GMENU_FX_ONE)
#define GMENU_DEFAULT_GAP_Y  (2L * GMENU_FX_ONE)

typedef struct GMENU_Rect {
    GMENU_FX x;
    GMENU_FX y;
    GMENU_FX w;
    GMENU_FX h;
} GMENU_Rect;

typedef struct GMENU_Box {
    GMENU_FX x;
    GMENU_FX y;
    GMENU_FX w;
    GMENU_FX h;
    GMENU_FX margin_l;
    GMENU_FX margin_t;
    GMENU_FX margin_r;
    GMENU_FX margin_b;
    GMENU_FX pad_l;
    GMENU_FX pad_t;
    GMENU_FX pad_r;
    GMENU_FX pad_b;
    GMENU_FX gap_x;
    GMENU_FX gap_y;
} GMENU_Box;

typedef struct GMENU_Style {
    int used;
    int id;
    int stable_id;
    GMENU_FX margin_l;
    GMENU_FX margin_t;
    GMENU_FX margin_r;
    GMENU_FX margin_b;
    GMENU_FX pad_l;
    GMENU_FX pad_t;
    GMENU_FX pad_r;
    GMENU_FX pad_b;
    GMENU_FX gap_x;
    GMENU_FX gap_y;
    int align_x;
    int align_y;
    int color_bg_id;
    int color_text_id;
    int color_value_id;
    int color_border_id;
    int color_accent_id;
    int font_id;
    int icon_id;
    long flags;
    long user_tag;
} GMENU_Style;

typedef struct GMENU_Event {
    int type;
    int menu_id;
    int item_id;
    int action_id;
    int value_i;
    GMENU_FX value_fx;
    int choice_index;
    int choice_value;
    long user_tag;
} GMENU_Event;

typedef struct GMENU_DrawItem {
    int draw_type;
    int menu_id;
    int item_id;
    int item_type;
    long flags;
    long state;
    int style_id;
    int stable_id;
    int group_id;
    int action_id;
    int target_menu;
    int custom_type;
    int order_index;
    int visible_index;
    GMENU_Rect rect;
    char text[GMENU_TEXT_MAX];
    char value_text[GMENU_TEXT_MAX];
    char help[GMENU_HELP_MAX];
    int value_i;
    int min_i;
    int max_i;
    int step_i;
    GMENU_FX value_fx;
    GMENU_FX min_fx;
    GMENU_FX max_fx;
    GMENU_FX step_fx;
    int choice_index;
    int choice_count;
    int choice_value;
    long user_tag;
} GMENU_DrawItem;

typedef struct GMENU_DrawCmd {
    int type;
    int menu_id;
    int item_id;
    int item_type;
    int action_id;
    int target_menu;
    int custom_type;
    int style_id;
    int stable_id;
    int group_id;
    long flags;
    long state;
    GMENU_Rect rect;
    GMENU_Rect clip;
    char text[GMENU_TEXT_MAX];
    char value_text[GMENU_TEXT_MAX];
    int value_i;
    int min_i;
    int max_i;
    int step_i;
    GMENU_FX value_fx;
    GMENU_FX min_fx;
    GMENU_FX max_fx;
    GMENU_FX step_fx;
    int choice_index;
    int choice_count;
    int choice_value;
    long user_tag;
} GMENU_DrawCmd;

typedef struct GMENU_Menu {
    int used;
    int id;
    int stable_id;
    char name[GMENU_TEXT_MAX];
    long flags;
    int layout;
    int style_id;
    GMENU_Rect rect;
    GMENU_FX item_w;
    GMENU_FX item_h;
    GMENU_FX gap_x;
    GMENU_FX gap_y;
    GMENU_FX pad_x;
    GMENU_FX pad_y;
    int columns;
    int page_size;
    int scroll;
    int first_item;
    int last_item;
    int item_count;
    int selected_item;
    int parent_menu;
    int last_selected_item;
    long user_tag;
} GMENU_Menu;

typedef struct GMENU_Item {
    int used;
    int id;
    int stable_id;
    int menu_id;
    int type;
    char label[GMENU_TEXT_MAX];
    char help[GMENU_HELP_MAX];
    long flags;
    int style_id;
    int group_id;
    int action_id;
    int target_menu;
    int custom_type;
    int next_item;
    int prev_item;
    int order_index;
    GMENU_Rect rect;
    int nav_up;
    int nav_down;
    int nav_left;
    int nav_right;
    int value_i;
    int min_i;
    int max_i;
    int step_i;
    int *bind_i;
    GMENU_FX value_fx;
    GMENU_FX min_fx;
    GMENU_FX max_fx;
    GMENU_FX step_fx;
    GMENU_FX *bind_fx;
    int choice_first;
    int choice_last;
    int choice_count;
    int choice_index;
    long user_tag;
} GMENU_Item;

typedef struct GMENU_Choice {
    int used;
    int id;
    int stable_id;
    int item_id;
    int next_choice;
    char label[GMENU_TEXT_MAX];
    int value;
    long user_tag;
} GMENU_Choice;

typedef struct GMENU_GroupLink {
    int used;
    int id;
    int group_id;
    int item_id;
    int next_link;
    int prev_link;
} GMENU_GroupLink;

typedef struct GMENU_Group {
    int used;
    int id;
    int stable_id;
    int menu_id;
    int first_link;
    int last_link;
    int item_count;
    int focused_item;
    long flags;
    long user_tag;
} GMENU_Group;

typedef struct GMENU_DebugSnapshot {
    int current_menu;
    int selected_item;
    int focused_item;
    int active_item;
    int hover_item;
    int pressed_item;
    int focused_group;
    int stack_count;
    int event_count;
    int menu_count;
    int item_count;
    int choice_count;
    int style_count;
    int group_count;
    int group_link_count;
    int last_result;
    long tick_count;
    long frame_index;
    char current_menu_name[GMENU_TEXT_MAX];
    char selected_item_label[GMENU_TEXT_MAX];
} GMENU_DebugSnapshot;

typedef struct GMENU_ValidationReport {
    int ok;
    int first_error;
    int menu_id;
    int item_id;
    int choice_id;
    int group_id;
    int style_id;
    char message[GMENU_HELP_MAX];
} GMENU_ValidationReport;

typedef struct GMENU_Context {
    GMENU_Menu menus[GMENU_MAX_MENUS];
    GMENU_Item items[GMENU_MAX_ITEMS];
    GMENU_Choice choices[GMENU_MAX_CHOICES];
    GMENU_Style styles[GMENU_MAX_STYLES];
    GMENU_Group groups[GMENU_MAX_GROUPS];
    GMENU_GroupLink group_links[GMENU_MAX_GROUP_LINKS];
    GMENU_Event events[GMENU_MAX_EVENTS];
    int current_menu;
    int focused_item;
    int active_item;
    int hover_item;
    int pressed_item;
    int focused_group;
    int frame_active;
    int pointer_down;
    GMENU_FX pointer_x;
    GMENU_FX pointer_y;
    long frame_index;
    int stack[GMENU_MAX_STACK];
    int stack_count;
    int event_head;
    int event_tail;
    int event_count;
    int last_result;
    long tick_count;
    void *user_data;
} GMENU_Context;

const char *gmenu_version(void);
void gmenu_init(GMENU_Context *ctx);
void gmenu_reset(GMENU_Context *ctx);
void gmenu_begin_frame(GMENU_Context *ctx);
void gmenu_end_frame(GMENU_Context *ctx);

GMENU_FX gmenu_fx_from_int(int n);
int gmenu_fx_to_int(GMENU_FX v);
GMENU_FX gmenu_fx_mul(GMENU_FX a, GMENU_FX b);
GMENU_FX gmenu_fx_div(GMENU_FX a, GMENU_FX b);
void gmenu_fx_to_text(GMENU_FX v, char *out_text, int out_size, int decimals);

int gmenu_create_menu(GMENU_Context *ctx, const char *name);
int gmenu_delete_menu(GMENU_Context *ctx, int menu_id);
int gmenu_clear_menu(GMENU_Context *ctx, int menu_id);
int gmenu_set_menu_name(GMENU_Context *ctx, int menu_id, const char *name);
int gmenu_set_menu_layout(GMENU_Context *ctx, int menu_id, int layout);
int gmenu_set_menu_rect(GMENU_Context *ctx, int menu_id, GMENU_FX x, GMENU_FX y, GMENU_FX w, GMENU_FX h);
int gmenu_set_menu_cell(GMENU_Context *ctx, int menu_id, GMENU_FX item_w, GMENU_FX item_h, GMENU_FX gap_x, GMENU_FX gap_y);
int gmenu_set_menu_padding(GMENU_Context *ctx, int menu_id, GMENU_FX pad_x, GMENU_FX pad_y);
int gmenu_set_menu_columns(GMENU_Context *ctx, int menu_id, int columns);
int gmenu_set_menu_page_size(GMENU_Context *ctx, int menu_id, int page_size);
int gmenu_set_menu_flags(GMENU_Context *ctx, int menu_id, long flags);
int gmenu_add_menu_flags(GMENU_Context *ctx, int menu_id, long flags);
int gmenu_remove_menu_flags(GMENU_Context *ctx, int menu_id, long flags);
int gmenu_set_menu_user_tag(GMENU_Context *ctx, int menu_id, long user_tag);
int gmenu_set_menu_style(GMENU_Context *ctx, int menu_id, int style_id);
int gmenu_set_menu_box(GMENU_Context *ctx, int menu_id, GMENU_Box box);
int gmenu_set_menu_stable_id(GMENU_Context *ctx, int menu_id, int stable_id);
int gmenu_find_menu_by_stable_id(const GMENU_Context *ctx, int stable_id);

int gmenu_set_current(GMENU_Context *ctx, int menu_id);
int gmenu_push_menu(GMENU_Context *ctx, int menu_id);
int gmenu_pop_menu(GMENU_Context *ctx);
int gmenu_current_menu(const GMENU_Context *ctx);

int gmenu_add_item(GMENU_Context *ctx, int menu_id, int type, const char *label);
int gmenu_add_label(GMENU_Context *ctx, int menu_id, const char *label);
int gmenu_add_separator(GMENU_Context *ctx, int menu_id, const char *label);
int gmenu_add_action(GMENU_Context *ctx, int menu_id, const char *label, int action_id);
int gmenu_add_submenu(GMENU_Context *ctx, int menu_id, const char *label, int target_menu);
int gmenu_add_back(GMENU_Context *ctx, int menu_id, const char *label);
int gmenu_add_toggle(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int initial_value);
int gmenu_add_int_slider(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int min_value, int max_value, int step_value, int initial_value);
int gmenu_add_fx_slider(GMENU_Context *ctx, int menu_id, const char *label, GMENU_FX *bind_value, GMENU_FX min_value, GMENU_FX max_value, GMENU_FX step_value, GMENU_FX initial_value);
int gmenu_add_choice(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int initial_index);
int gmenu_add_custom(GMENU_Context *ctx, int menu_id, const char *label, int custom_type, int action_id);
int gmenu_choice_add(GMENU_Context *ctx, int item_id, const char *label, int value);

int gmenu_delete_item(GMENU_Context *ctx, int item_id);
int gmenu_set_item_text(GMENU_Context *ctx, int item_id, const char *label);
int gmenu_set_item_help(GMENU_Context *ctx, int item_id, const char *help);
int gmenu_set_item_flags(GMENU_Context *ctx, int item_id, long flags);
int gmenu_add_item_flags(GMENU_Context *ctx, int item_id, long flags);
int gmenu_remove_item_flags(GMENU_Context *ctx, int item_id, long flags);
int gmenu_set_item_rect(GMENU_Context *ctx, int item_id, GMENU_FX x, GMENU_FX y, GMENU_FX w, GMENU_FX h);
int gmenu_set_item_nav(GMENU_Context *ctx, int item_id, int up_item, int down_item, int left_item, int right_item);
int gmenu_set_item_action(GMENU_Context *ctx, int item_id, int action_id);
int gmenu_set_item_target_menu(GMENU_Context *ctx, int item_id, int target_menu);
int gmenu_set_item_custom_type(GMENU_Context *ctx, int item_id, int custom_type);
int gmenu_set_item_user_tag(GMENU_Context *ctx, int item_id, long user_tag);
int gmenu_set_item_style(GMENU_Context *ctx, int item_id, int style_id);
int gmenu_set_item_stable_id(GMENU_Context *ctx, int item_id, int stable_id);
int gmenu_find_item_by_stable_id(const GMENU_Context *ctx, int menu_id, int stable_id);
long gmenu_item_state(const GMENU_Context *ctx, int item_id);
int gmenu_item_bind_int(GMENU_Context *ctx, int item_id, int *bind_value);
int gmenu_item_bind_fx(GMENU_Context *ctx, int item_id, GMENU_FX *bind_value);
int gmenu_set_item_int(GMENU_Context *ctx, int item_id, int value);
int gmenu_get_item_int(const GMENU_Context *ctx, int item_id, int *out_value);
int gmenu_set_item_fx(GMENU_Context *ctx, int item_id, GMENU_FX value);
int gmenu_get_item_fx(const GMENU_Context *ctx, int item_id, GMENU_FX *out_value);

int gmenu_select_item(GMENU_Context *ctx, int menu_id, int item_id);
int gmenu_selected_item(const GMENU_Context *ctx, int menu_id);
int gmenu_first_item(const GMENU_Context *ctx, int menu_id);
int gmenu_next_item(const GMENU_Context *ctx, int item_id);
int gmenu_item_count(const GMENU_Context *ctx, int menu_id);
int gmenu_is_item_selectable(const GMENU_Context *ctx, int item_id);

int gmenu_move(GMENU_Context *ctx, int direction);
int gmenu_up(GMENU_Context *ctx);
int gmenu_down(GMENU_Context *ctx);
int gmenu_left(GMENU_Context *ctx);
int gmenu_right(GMENU_Context *ctx);
int gmenu_home(GMENU_Context *ctx);
int gmenu_end(GMENU_Context *ctx);
int gmenu_page_up(GMENU_Context *ctx);
int gmenu_page_down(GMENU_Context *ctx);
int gmenu_accept(GMENU_Context *ctx);
int gmenu_cancel(GMENU_Context *ctx);
int gmenu_handle(GMENU_Context *ctx, int input);
int gmenu_input_action(GMENU_Context *ctx, int action);
int gmenu_input_pointer_move(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y);
int gmenu_input_pointer_press(GMENU_Context *ctx, int button);
int gmenu_input_pointer_release(GMENU_Context *ctx, int button);
int gmenu_tick(GMENU_Context *ctx, GMENU_FX dt);

int gmenu_style_create(GMENU_Context *ctx);
int gmenu_style_set_box(GMENU_Context *ctx, int style_id, GMENU_Box box);
int gmenu_style_set_align(GMENU_Context *ctx, int style_id, int align_x, int align_y);
int gmenu_style_set_colors(GMENU_Context *ctx, int style_id, int bg, int text, int value, int border, int accent);
int gmenu_style_set_font(GMENU_Context *ctx, int style_id, int font_id);
int gmenu_style_set_icon(GMENU_Context *ctx, int style_id, int icon_id);
int gmenu_style_set_flags(GMENU_Context *ctx, int style_id, long flags);
int gmenu_style_set_user_tag(GMENU_Context *ctx, int style_id, long user_tag);
int gmenu_style_set_stable_id(GMENU_Context *ctx, int style_id, int stable_id);
int gmenu_find_style_by_stable_id(const GMENU_Context *ctx, int stable_id);
const GMENU_Style *gmenu_get_style(const GMENU_Context *ctx, int style_id);

int gmenu_group_create(GMENU_Context *ctx, int menu_id);
int gmenu_group_add_item(GMENU_Context *ctx, int group_id, int item_id);
int gmenu_group_focus(GMENU_Context *ctx, int group_id);
int gmenu_group_next(GMENU_Context *ctx);
int gmenu_group_prev(GMENU_Context *ctx);
int gmenu_group_set_user_tag(GMENU_Context *ctx, int group_id, long user_tag);
int gmenu_group_set_stable_id(GMENU_Context *ctx, int group_id, int stable_id);
int gmenu_find_group_by_stable_id(const GMENU_Context *ctx, int stable_id);
int gmenu_group_focused_item(const GMENU_Context *ctx, int group_id);
int gmenu_group_count_items(const GMENU_Context *ctx, int group_id);
const GMENU_Group *gmenu_get_group(const GMENU_Context *ctx, int group_id);

void gmenu_flush_events(GMENU_Context *ctx);
int gmenu_poll_event(GMENU_Context *ctx, GMENU_Event *out_event);

int gmenu_get_item_rect(const GMENU_Context *ctx, int item_id, GMENU_Rect *out_rect);
int gmenu_build_draw_list(const GMENU_Context *ctx, GMENU_DrawItem *out_items, int max_items);
int gmenu_build_draw_list_for_menu(const GMENU_Context *ctx, int menu_id, GMENU_DrawItem *out_items, int max_items);
int gmenu_build_draw_cmds(const GMENU_Context *ctx, GMENU_DrawCmd *out_cmds, int max_cmds);
int gmenu_build_draw_cmds_for_menu(const GMENU_Context *ctx, int menu_id, GMENU_DrawCmd *out_cmds, int max_cmds);
int gmenu_pick_item(const GMENU_Context *ctx, GMENU_FX x, GMENU_FX y);
int gmenu_pointer_move(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y);
int gmenu_pointer_press(GMENU_Context *ctx, int button);
int gmenu_pointer_release(GMENU_Context *ctx, int button);
int gmenu_pointer_accept(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y);

int gmenu_validate(const GMENU_Context *ctx);
int gmenu_validate_report(const GMENU_Context *ctx, GMENU_ValidationReport *out_report);
void gmenu_debug_snapshot(const GMENU_Context *ctx, GMENU_DebugSnapshot *out_snapshot);

const GMENU_Menu *gmenu_get_menu(const GMENU_Context *ctx, int menu_id);
const GMENU_Item *gmenu_get_item(const GMENU_Context *ctx, int item_id);
const GMENU_Choice *gmenu_get_choice_by_index(const GMENU_Context *ctx, int item_id, int choice_index);
const char *gmenu_item_label(const GMENU_Context *ctx, int item_id);
const char *gmenu_menu_name(const GMENU_Context *ctx, int menu_id);

#ifdef __cplusplus
}
#endif

#endif
