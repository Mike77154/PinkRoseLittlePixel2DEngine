#include "gscreen89.h"

static int gs89_min_int(int a, int b)
{
    if (a < b) {
        return a;
    }
    return b;
}

static int gs89_max_int(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

static int gs89_clamp_int(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static int gs89_fail(GS89_Context *ctx, int code)
{
    if (ctx != 0) {
        ctx->last_error = code;
    }
    return code;
}

static void gs89_copy_chars(char *dst, int cap, const char *src)
{
    int i;
    if (dst == 0 || cap <= 0) {
        return;
    }
    i = 0;
    if (src != 0) {
        while (i < cap - 1 && src[i] != '\0') {
            dst[i] = src[i];
            i = i + 1;
        }
    }
    dst[i] = '\0';
}

static int gs89_chars_same(const char *a, const char *b)
{
    int i;
    if (a == 0 || b == 0) {
        return 0;
    }
    i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i = i + 1;
    }
    if (a[i] == b[i]) {
        return 1;
    }
    return 0;
}

static int gs89_widget_id_ok(int widget_id)
{
    if (widget_id <= 0) {
        return 0;
    }
    if (widget_id > GS89_MAX_WIDGETS) {
        return 0;
    }
    return 1;
}

static int gs89_screen_id_ok(int screen_id)
{
    if (screen_id <= 0) {
        return 0;
    }
    if (screen_id > GS89_MAX_SCREENS) {
        return 0;
    }
    return 1;
}

static int gs89_style_id_ok(int style_id)
{
    if (style_id <= 0) {
        return 0;
    }
    if (style_id > GS89_MAX_STYLES) {
        return 0;
    }
    return 1;
}

static GS89_Screen *gs89_screen_ref_inner(GS89_Context *ctx, int screen_id)
{
    GS89_Screen *s;
    if (ctx == 0 || gs89_screen_id_ok(screen_id) == 0) {
        return 0;
    }
    s = &ctx->screens[screen_id - 1];
    if (s->used == 0) {
        return 0;
    }
    return s;
}

static const GS89_Screen *gs89_screen_get_inner(const GS89_Context *ctx, int screen_id)
{
    const GS89_Screen *s;
    if (ctx == 0 || gs89_screen_id_ok(screen_id) == 0) {
        return 0;
    }
    s = &ctx->screens[screen_id - 1];
    if (s->used == 0) {
        return 0;
    }
    return s;
}

GS89_Widget *gs89_widget_ref(GS89_Context *ctx, int widget_id)
{
    GS89_Widget *w;
    if (ctx == 0 || gs89_widget_id_ok(widget_id) == 0) {
        return 0;
    }
    w = &ctx->widgets[widget_id - 1];
    if (w->used == 0) {
        return 0;
    }
    return w;
}

const GS89_Widget *gs89_widget_get(const GS89_Context *ctx, int widget_id)
{
    const GS89_Widget *w;
    if (ctx == 0 || gs89_widget_id_ok(widget_id) == 0) {
        return 0;
    }
    w = &ctx->widgets[widget_id - 1];
    if (w->used == 0) {
        return 0;
    }
    return w;
}

static GS89_Style *gs89_style_ref_inner(GS89_Context *ctx, int style_id)
{
    GS89_Style *s;
    if (ctx == 0 || gs89_style_id_ok(style_id) == 0) {
        return 0;
    }
    s = &ctx->styles[style_id - 1];
    if (s->used == 0) {
        return 0;
    }
    return s;
}

static const GS89_Style *gs89_style_get_inner(const GS89_Context *ctx, int style_id)
{
    const GS89_Style *s;
    if (ctx == 0 || gs89_style_id_ok(style_id) == 0) {
        return 0;
    }
    s = &ctx->styles[style_id - 1];
    if (s->used == 0) {
        return 0;
    }
    return s;
}

static const GS89_Style *gs89_widget_style(const GS89_Context *ctx, const GS89_Widget *w)
{
    const GS89_Style *s;
    if (ctx == 0) {
        return 0;
    }
    if (w != 0) {
        s = gs89_style_get_inner(ctx, w->style_id);
        if (s != 0) {
            return s;
        }
    }
    return gs89_style_get_inner(ctx, ctx->default_style_id);
}

static int gs89_take_screen_slot(GS89_Context *ctx)
{
    int i;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        if (ctx->screens[i].used == 0) {
            return i + 1;
        }
    }
    return gs89_fail(ctx, GS89_ERR_FULL);
}

static int gs89_take_widget_slot(GS89_Context *ctx)
{
    int i;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    for (i = 0; i < GS89_MAX_WIDGETS; i = i + 1) {
        if (ctx->widgets[i].used == 0) {
            return i + 1;
        }
    }
    return gs89_fail(ctx, GS89_ERR_FULL);
}

static int gs89_take_text_slot(GS89_Context *ctx, const char *text)
{
    int i;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    for (i = 0; i < GS89_MAX_TEXTS; i = i + 1) {
        if (ctx->texts[i].used == 0) {
            ctx->texts[i].used = 1;
            gs89_copy_chars(ctx->texts[i].value, GS89_TEXT_MAX, text);
            return i + 1;
        }
    }
    return gs89_fail(ctx, GS89_ERR_FULL);
}

static void gs89_text_set_slot(GS89_Context *ctx, int text_id, const char *text)
{
    if (ctx == 0) {
        return;
    }
    if (text_id <= 0 || text_id > GS89_MAX_TEXTS) {
        return;
    }
    if (ctx->texts[text_id - 1].used == 0) {
        return;
    }
    gs89_copy_chars(ctx->texts[text_id - 1].value, GS89_TEXT_MAX, text);
}

static int gs89_link_child(GS89_Context *ctx, int parent_id, int child_id)
{
    GS89_Widget *parent;
    GS89_Widget *child;
    GS89_Widget *last;
    parent = gs89_widget_ref(ctx, parent_id);
    child = gs89_widget_ref(ctx, child_id);
    if (parent == 0 || child == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_PARENT);
    }
    child->parent_id = parent_id;
    child->screen_id = parent->screen_id;
    if (parent->last_child_id == 0) {
        parent->first_child_id = child_id;
        parent->last_child_id = child_id;
    } else {
        last = gs89_widget_ref(ctx, parent->last_child_id);
        if (last == 0) {
            return gs89_fail(ctx, GS89_ERR_BAD_PARENT);
        }
        last->next_sibling_id = child_id;
        child->prev_sibling_id = last->id;
        parent->last_child_id = child_id;
    }
    return GS89_OK;
}

static int gs89_make_widget(GS89_Context *ctx, int parent_id, int kind, int x, int y, int w, int h)
{
    int id;
    GS89_Widget *widget;
    GS89_Widget *parent;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    parent = gs89_widget_ref(ctx, parent_id);
    if (parent == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_PARENT);
    }
    id = gs89_take_widget_slot(ctx);
    if (id <= 0) {
        return id;
    }
    widget = &ctx->widgets[id - 1];
    widget->used = 1;
    widget->id = id;
    widget->screen_id = parent->screen_id;
    widget->parent_id = 0;
    widget->first_child_id = 0;
    widget->last_child_id = 0;
    widget->prev_sibling_id = 0;
    widget->next_sibling_id = 0;
    widget->kind = kind;
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    widget->abs_x = x;
    widget->abs_y = y;
    widget->abs_w = w;
    widget->abs_h = h;
    widget->visible = 1;
    widget->enabled = 1;
    widget->focusable = 0;
    widget->hovered = 0;
    widget->down = 0;
    widget->focused = 0;
    widget->selected = 0;
    widget->style_id = ctx->default_style_id;
    widget->text_id = 0;
    widget->image_id = 0;
    widget->image_hover_id = 0;
    widget->image_down_id = 0;
    widget->min_value = 0;
    widget->max_value = 100;
    widget->value = 0;
    widget->step = 1;
    widget->bar_mode = GS89_BAR_LEFT_RIGHT;
    widget->scroll_x = 0;
    widget->scroll_y = 0;
    widget->clip_children = 0;
    widget->spacing = 0;
    widget->pad = 0;
    widget->grid_cols = 1;
    widget->grid_rows = 1;
    widget->action_id[0] = 0;
    widget->action_id[1] = 0;
    widget->action_id[2] = 0;
    widget->action_id[3] = 0;
    widget->action_id[4] = 0;
    widget->action_id[5] = 0;
    widget->action_id[6] = 0;
    widget->action_id[7] = 0;
    if (kind == GS89_WIDGET_BUTTON || kind == GS89_WIDGET_IMAGE_BUTTON || kind == GS89_WIDGET_BAR) {
        widget->focusable = 1;
    }
    if (kind == GS89_WIDGET_VIEWPORT) {
        widget->clip_children = 1;
    }
    if (gs89_link_child(ctx, parent_id, id) != GS89_OK) {
        return gs89_fail(ctx, GS89_ERR_BAD_PARENT);
    }
    ctx->last_error = GS89_OK;
    return id;
}

static int gs89_widget_screen_visible(const GS89_Context *ctx, const GS89_Widget *w)
{
    const GS89_Screen *s;
    if (ctx == 0 || w == 0) {
        return 0;
    }
    s = gs89_screen_get_inner(ctx, w->screen_id);
    if (s == 0) {
        return 0;
    }
    if (s->visible == 0) {
        return 0;
    }
    return 1;
}

static int gs89_widget_can_focus(const GS89_Context *ctx, int widget_id)
{
    const GS89_Widget *w;
    w = gs89_widget_get(ctx, widget_id);
    if (w == 0) {
        return 0;
    }
    if (w->focusable == 0 || w->visible == 0 || w->enabled == 0) {
        return 0;
    }
    if (gs89_widget_screen_visible(ctx, w) == 0) {
        return 0;
    }
    return 1;
}

static int gs89_rect_contains(int x, int y, int rx, int ry, int rw, int rh)
{
    if (rw <= 0 || rh <= 0) {
        return 0;
    }
    if (x < rx || y < ry) {
        return 0;
    }
    if (x >= rx + rw || y >= ry + rh) {
        return 0;
    }
    return 1;
}

static GS89_Rect gs89_rect_intersect(GS89_Rect a, GS89_Rect b)
{
    GS89_Rect r;
    int x2;
    int y2;
    r.x = gs89_max_int(a.x, b.x);
    r.y = gs89_max_int(a.y, b.y);
    x2 = gs89_min_int(a.x + a.w, b.x + b.w);
    y2 = gs89_min_int(a.y + a.h, b.y + b.h);
    r.w = x2 - r.x;
    r.h = y2 - r.y;
    if (r.w < 0) {
        r.w = 0;
    }
    if (r.h < 0) {
        r.h = 0;
    }
    return r;
}

static void gs89_apply_layout(GS89_Context *ctx, GS89_Widget *w)
{
    int child_id;
    int n;
    int cur;
    int usable;
    int cell_w;
    int cell_h;
    int col;
    int row;
    GS89_Widget *child;
    if (ctx == 0 || w == 0) {
        return;
    }
    if (w->kind == GS89_WIDGET_VBOX) {
        cur = w->pad;
        child_id = w->first_child_id;
        while (child_id != 0) {
            child = gs89_widget_ref(ctx, child_id);
            if (child != 0 && child->visible != 0) {
                child->x = w->pad;
                child->y = cur;
                if (child->w <= 0) {
                    child->w = w->w - w->pad - w->pad;
                    if (child->w < 0) {
                        child->w = 0;
                    }
                }
                if (child->h <= 0) {
                    child->h = 20;
                }
                cur = cur + child->h + w->spacing;
            }
            if (child == 0) {
                child_id = 0;
            } else {
                child_id = child->next_sibling_id;
            }
        }
    } else if (w->kind == GS89_WIDGET_HBOX) {
        cur = w->pad;
        child_id = w->first_child_id;
        while (child_id != 0) {
            child = gs89_widget_ref(ctx, child_id);
            if (child != 0 && child->visible != 0) {
                child->x = cur;
                child->y = w->pad;
                if (child->w <= 0) {
                    child->w = 64;
                }
                if (child->h <= 0) {
                    child->h = w->h - w->pad - w->pad;
                    if (child->h < 0) {
                        child->h = 0;
                    }
                }
                cur = cur + child->w + w->spacing;
            }
            if (child == 0) {
                child_id = 0;
            } else {
                child_id = child->next_sibling_id;
            }
        }
    } else if (w->kind == GS89_WIDGET_GRID) {
        if (w->grid_cols <= 0) {
            w->grid_cols = 1;
        }
        if (w->grid_rows <= 0) {
            w->grid_rows = 1;
        }
        usable = w->w - w->pad - w->pad - (w->grid_cols - 1) * w->spacing;
        if (usable < 0) {
            usable = 0;
        }
        cell_w = usable / w->grid_cols;
        usable = w->h - w->pad - w->pad - (w->grid_rows - 1) * w->spacing;
        if (usable < 0) {
            usable = 0;
        }
        cell_h = usable / w->grid_rows;
        n = 0;
        child_id = w->first_child_id;
        while (child_id != 0) {
            child = gs89_widget_ref(ctx, child_id);
            if (child != 0 && child->visible != 0) {
                col = n % w->grid_cols;
                row = n / w->grid_cols;
                child->x = w->pad + col * (cell_w + w->spacing);
                child->y = w->pad + row * (cell_h + w->spacing);
                child->w = cell_w;
                child->h = cell_h;
                n = n + 1;
            }
            if (child == 0) {
                child_id = 0;
            } else {
                child_id = child->next_sibling_id;
            }
        }
    }
}

static void gs89_layout_rec(GS89_Context *ctx, int widget_id, int parent_x, int parent_y)
{
    GS89_Widget *w;
    GS89_Widget *child;
    int child_id;
    int base_x;
    int base_y;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0 || w->visible == 0) {
        return;
    }
    w->abs_x = parent_x + w->x;
    w->abs_y = parent_y + w->y;
    w->abs_w = w->w;
    w->abs_h = w->h;
    gs89_apply_layout(ctx, w);
    base_x = w->abs_x;
    base_y = w->abs_y;
    if (w->kind == GS89_WIDGET_VIEWPORT) {
        base_x = base_x - w->scroll_x;
        base_y = base_y - w->scroll_y;
    }
    child_id = w->first_child_id;
    while (child_id != 0) {
        child = gs89_widget_ref(ctx, child_id);
        if (child != 0) {
            gs89_layout_rec(ctx, child_id, base_x, base_y);
            child_id = child->next_sibling_id;
        } else {
            child_id = 0;
        }
    }
}

static int gs89_hit_rec(GS89_Context *ctx, int widget_id, int x, int y, int clip_on, GS89_Rect clip)
{
    GS89_Widget *w;
    GS89_Widget *child;
    GS89_Rect here;
    GS89_Rect next_clip;
    int child_id;
    int hit_id;
    int next_clip_on;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0 || w->visible == 0 || w->enabled == 0) {
        return 0;
    }
    if (clip_on != 0) {
        if (gs89_rect_contains(x, y, clip.x, clip.y, clip.w, clip.h) == 0) {
            return 0;
        }
    }
    here.x = w->abs_x;
    here.y = w->abs_y;
    here.w = w->abs_w;
    here.h = w->abs_h;
    next_clip = clip;
    next_clip_on = clip_on;
    if (w->clip_children != 0) {
        if (next_clip_on != 0) {
            next_clip = gs89_rect_intersect(next_clip, here);
        } else {
            next_clip = here;
            next_clip_on = 1;
        }
    }
    child_id = w->last_child_id;
    while (child_id != 0) {
        child = gs89_widget_ref(ctx, child_id);
        if (child != 0) {
            hit_id = gs89_hit_rec(ctx, child_id, x, y, next_clip_on, next_clip);
            if (hit_id != 0) {
                return hit_id;
            }
            child_id = child->prev_sibling_id;
        } else {
            child_id = 0;
        }
    }
    if (w->focusable != 0) {
        if (gs89_rect_contains(x, y, w->abs_x, w->abs_y, w->abs_w, w->abs_h) != 0) {
            return widget_id;
        }
    }
    return 0;
}

static int gs89_screen_top_modal_layer(const GS89_Context *ctx)
{
    int i;
    int found;
    int layer;
    found = 0;
    layer = -32767;
    if (ctx == 0) {
        return layer;
    }
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        if (ctx->screens[i].used != 0 && ctx->screens[i].visible != 0 && ctx->screens[i].modal != 0) {
            if (found == 0 || ctx->screens[i].layer > layer) {
                found = 1;
                layer = ctx->screens[i].layer;
            }
        }
    }
    return layer;
}

static int gs89_bar_value_from_point(GS89_Widget *w, int x, int y)
{
    long num;
    long den;
    long range;
    long val;
    if (w == 0) {
        return 0;
    }
    range = (long)w->max_value - (long)w->min_value;
    if (range <= 0) {
        return w->min_value;
    }
    if (w->bar_mode == GS89_BAR_BOTTOM_TOP) {
        den = (long)w->abs_h;
        if (den <= 0) {
            return w->min_value;
        }
        num = (long)(w->abs_y + w->abs_h - y);
    } else {
        den = (long)w->abs_w;
        if (den <= 0) {
            return w->min_value;
        }
        num = (long)(x - w->abs_x);
    }
    if (num < 0) {
        num = 0;
    }
    if (num > den) {
        num = den;
    }
    val = (long)w->min_value + (range * num) / den;
    return gs89_clamp_int((int)val, w->min_value, w->max_value);
}

static void gs89_bar_change_from_point(GS89_Context *ctx, int widget_id, int x, int y)
{
    GS89_Widget *w;
    int old_value;
    int new_value;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0) {
        return;
    }
    if (w->kind != GS89_WIDGET_BAR) {
        return;
    }
    old_value = w->value;
    new_value = gs89_bar_value_from_point(w, x, y);
    if (new_value != old_value) {
        w->value = new_value;
        gs89_push_event(ctx, GS89_EVENT_CHANGE, w->screen_id, widget_id, w->action_id[GS89_ACTION_CHANGE], new_value);
    }
}

static void gs89_button_fire(GS89_Context *ctx, int widget_id)
{
    GS89_Widget *w;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0) {
        return;
    }
    if (w->kind == GS89_WIDGET_BUTTON || w->kind == GS89_WIDGET_IMAGE_BUTTON) {
        gs89_push_event(ctx, GS89_EVENT_CLICK, w->screen_id, widget_id, w->action_id[GS89_ACTION_CLICK], w->value);
    }
}

static void gs89_keyboard_bar(GS89_Context *ctx, int widget_id, int dir)
{
    GS89_Widget *w;
    int old_value;
    int next;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0) {
        return;
    }
    if (w->kind != GS89_WIDGET_BAR) {
        return;
    }
    old_value = w->value;
    next = w->value + dir * w->step;
    next = gs89_clamp_int(next, w->min_value, w->max_value);
    if (next != old_value) {
        w->value = next;
        gs89_push_event(ctx, GS89_EVENT_CHANGE, w->screen_id, widget_id, w->action_id[GS89_ACTION_CHANGE], next);
    }
}

static void gs89_draw_self(const GS89_Context *ctx, const GS89_Renderer *r, const GS89_Widget *w)
{
    const GS89_Style *s;
    GS89_Color bg;
    int fill;
    long range;
    long amount;
    int image_id;
    const char *text;
    if (ctx == 0 || r == 0 || w == 0) {
        return;
    }
    s = gs89_widget_style(ctx, w);
    if (s == 0) {
        return;
    }
    bg = s->bg;
    if (w->enabled == 0) {
        bg = s->bg;
    } else if (w->down != 0) {
        bg = s->bg_down;
    } else if (w->hovered != 0 || w->focused != 0) {
        bg = s->bg_hover;
    }
    if (w->kind == GS89_WIDGET_PANEL || w->kind == GS89_WIDGET_WINDOW || w->kind == GS89_WIDGET_BUTTON) {
        if (r->draw_rect != 0) {
            r->draw_rect(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h, bg);
        }
        if (s->border_size > 0 && r->draw_frame != 0) {
            r->draw_frame(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h, s->border);
        }
    }
    if (w->kind == GS89_WIDGET_IMAGE || w->kind == GS89_WIDGET_IMAGE_BUTTON) {
        image_id = w->image_id;
        if (w->down != 0 && w->image_down_id != 0) {
            image_id = w->image_down_id;
        } else if ((w->hovered != 0 || w->focused != 0) && w->image_hover_id != 0) {
            image_id = w->image_hover_id;
        }
        if (r->draw_image != 0) {
            r->draw_image(r->user, image_id, w->abs_x, w->abs_y, w->abs_w, w->abs_h);
        }
        if (w->kind == GS89_WIDGET_IMAGE_BUTTON && s->border_size > 0 && r->draw_frame != 0) {
            r->draw_frame(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h, s->border);
        }
    }
    if (w->kind == GS89_WIDGET_BAR) {
        if (r->draw_rect != 0) {
            r->draw_rect(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h, s->bar_back);
        }
        range = (long)w->max_value - (long)w->min_value;
        if (range <= 0) {
            amount = 0;
        } else {
            amount = (long)w->value - (long)w->min_value;
            amount = gs89_clamp_int((int)amount, 0, (int)range);
        }
        if (w->bar_mode == GS89_BAR_BOTTOM_TOP) {
            if (range <= 0) {
                fill = 0;
            } else {
                fill = (int)(((long)w->abs_h * amount) / range);
            }
            if (r->draw_rect != 0 && fill > 0) {
                r->draw_rect(r->user, w->abs_x, w->abs_y + w->abs_h - fill, w->abs_w, fill, s->bar_fill);
            }
        } else {
            if (range <= 0) {
                fill = 0;
            } else {
                fill = (int)(((long)w->abs_w * amount) / range);
            }
            if (r->draw_rect != 0 && fill > 0) {
                r->draw_rect(r->user, w->abs_x, w->abs_y, fill, w->abs_h, s->bar_fill);
            }
        }
        if (s->border_size > 0 && r->draw_frame != 0) {
            r->draw_frame(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h, s->border);
        }
    }
    if (w->kind == GS89_WIDGET_LABEL || w->kind == GS89_WIDGET_BUTTON || w->kind == GS89_WIDGET_WINDOW) {
        text = gs89_widget_text(ctx, w->id);
        if (text != 0 && text[0] != '\0' && r->draw_text != 0) {
            if (w->enabled != 0) {
                r->draw_text(r->user, w->abs_x + s->pad_left + s->text_dx, w->abs_y + s->pad_top + s->text_dy, text, s->fg);
            } else {
                r->draw_text(r->user, w->abs_x + s->pad_left + s->text_dx, w->abs_y + s->pad_top + s->text_dy, text, s->fg_off);
            }
        }
    }
}

static void gs89_render_rec(GS89_Context *ctx, const GS89_Renderer *r, int widget_id)
{
    GS89_Widget *w;
    GS89_Widget *child;
    int child_id;
    w = gs89_widget_ref(ctx, widget_id);
    if (w == 0 || w->visible == 0) {
        return;
    }
    gs89_draw_self(ctx, r, w);
    if (w->kind == GS89_WIDGET_VIEWPORT && r != 0 && r->clip_begin != 0) {
        r->clip_begin(r->user, w->abs_x, w->abs_y, w->abs_w, w->abs_h);
    }
    child_id = w->first_child_id;
    while (child_id != 0) {
        child = gs89_widget_ref(ctx, child_id);
        if (child != 0) {
            gs89_render_rec(ctx, r, child_id);
            child_id = child->next_sibling_id;
        } else {
            child_id = 0;
        }
    }
    if (w->kind == GS89_WIDGET_VIEWPORT && r != 0 && r->clip_end != 0) {
        r->clip_end(r->user);
    }
}

GS89_Fixed gs89_fx_mul(GS89_Fixed a, GS89_Fixed b)
{
    return (a * b) / GS89_FIXED_ONE;
}

GS89_Fixed gs89_fx_div(GS89_Fixed a, GS89_Fixed b)
{
    if (b == 0) {
        return 0;
    }
    return (a * GS89_FIXED_ONE) / b;
}

GS89_Fixed gs89_fx_lerp(GS89_Fixed a, GS89_Fixed b, GS89_Fixed t)
{
    return a + gs89_fx_mul(b - a, t);
}

void gs89_input_clear(GS89_Input *input)
{
    if (input == 0) {
        return;
    }
    input->mouse_x = 0;
    input->mouse_y = 0;
    input->mouse_down = 0;
    input->mouse_pressed = 0;
    input->mouse_released = 0;
    input->wheel_y = 0;
    input->key_up = 0;
    input->key_down = 0;
    input->key_left = 0;
    input->key_right = 0;
    input->key_accept = 0;
    input->key_cancel = 0;
    input->key_tab = 0;
    input->key_shift = 0;
}

void gs89_clear(GS89_Context *ctx)
{
    int i;
    int j;
    if (ctx == 0) {
        return;
    }
    ctx->screen_w = 0;
    ctx->screen_h = 0;
    ctx->last_error = GS89_OK;
    ctx->default_style_id = 0;
    ctx->hot_widget_id = 0;
    ctx->down_widget_id = 0;
    ctx->focus_widget_id = 0;
    ctx->prev_mouse_down = 0;
    ctx->event_head = 0;
    ctx->event_tail = 0;
    ctx->event_count = 0;
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        ctx->screens[i].used = 0;
        ctx->screens[i].id = 0;
        ctx->screens[i].name[0] = '\0';
        ctx->screens[i].visible = 0;
        ctx->screens[i].modal = 0;
        ctx->screens[i].layer = 0;
        ctx->screens[i].root_widget_id = 0;
    }
    for (i = 0; i < GS89_MAX_WIDGETS; i = i + 1) {
        ctx->widgets[i].used = 0;
        ctx->widgets[i].id = 0;
        ctx->widgets[i].screen_id = 0;
        ctx->widgets[i].parent_id = 0;
        ctx->widgets[i].first_child_id = 0;
        ctx->widgets[i].last_child_id = 0;
        ctx->widgets[i].prev_sibling_id = 0;
        ctx->widgets[i].next_sibling_id = 0;
        ctx->widgets[i].kind = GS89_WIDGET_NONE;
        ctx->widgets[i].x = 0;
        ctx->widgets[i].y = 0;
        ctx->widgets[i].w = 0;
        ctx->widgets[i].h = 0;
        ctx->widgets[i].abs_x = 0;
        ctx->widgets[i].abs_y = 0;
        ctx->widgets[i].abs_w = 0;
        ctx->widgets[i].abs_h = 0;
        ctx->widgets[i].visible = 0;
        ctx->widgets[i].enabled = 0;
        ctx->widgets[i].focusable = 0;
        ctx->widgets[i].hovered = 0;
        ctx->widgets[i].down = 0;
        ctx->widgets[i].focused = 0;
        ctx->widgets[i].selected = 0;
        ctx->widgets[i].style_id = 0;
        ctx->widgets[i].text_id = 0;
        ctx->widgets[i].image_id = 0;
        ctx->widgets[i].image_hover_id = 0;
        ctx->widgets[i].image_down_id = 0;
        ctx->widgets[i].min_value = 0;
        ctx->widgets[i].max_value = 0;
        ctx->widgets[i].value = 0;
        ctx->widgets[i].step = 0;
        ctx->widgets[i].bar_mode = 0;
        ctx->widgets[i].scroll_x = 0;
        ctx->widgets[i].scroll_y = 0;
        ctx->widgets[i].clip_children = 0;
        ctx->widgets[i].spacing = 0;
        ctx->widgets[i].pad = 0;
        ctx->widgets[i].grid_cols = 0;
        ctx->widgets[i].grid_rows = 0;
        for (j = 0; j < GS89_ACTION_COUNT; j = j + 1) {
            ctx->widgets[i].action_id[j] = 0;
        }
    }
    for (i = 0; i < GS89_MAX_STYLES; i = i + 1) {
        ctx->styles[i].used = 0;
        ctx->styles[i].bg = 0;
        ctx->styles[i].bg_hover = 0;
        ctx->styles[i].bg_down = 0;
        ctx->styles[i].fg = 0;
        ctx->styles[i].fg_off = 0;
        ctx->styles[i].border = 0;
        ctx->styles[i].bar_back = 0;
        ctx->styles[i].bar_fill = 0;
        ctx->styles[i].border_size = 0;
        ctx->styles[i].pad_left = 0;
        ctx->styles[i].pad_top = 0;
        ctx->styles[i].pad_right = 0;
        ctx->styles[i].pad_bottom = 0;
        ctx->styles[i].text_dx = 0;
        ctx->styles[i].text_dy = 0;
    }
    for (i = 0; i < GS89_MAX_TEXTS; i = i + 1) {
        ctx->texts[i].used = 0;
        ctx->texts[i].value[0] = '\0';
    }
    for (i = 0; i < GS89_MAX_EVENTS; i = i + 1) {
        ctx->events[i].kind = GS89_EVENT_NONE;
        ctx->events[i].screen_id = 0;
        ctx->events[i].widget_id = 0;
        ctx->events[i].action_id = 0;
        ctx->events[i].value = 0;
    }
}

void gs89_init(GS89_Context *ctx, int screen_w, int screen_h)
{
    GS89_Style *s;
    if (ctx == 0) {
        return;
    }
    gs89_clear(ctx);
    ctx->screen_w = screen_w;
    ctx->screen_h = screen_h;
    ctx->default_style_id = 1;
    s = &ctx->styles[0];
    s->used = 1;
    s->bg = 0x202020UL;
    s->bg_hover = 0x404040UL;
    s->bg_down = 0x101010UL;
    s->fg = 0xFFFFFFUL;
    s->fg_off = 0x808080UL;
    s->border = 0xA0A0A0UL;
    s->bar_back = 0x303030UL;
    s->bar_fill = 0xC0C0C0UL;
    s->border_size = 1;
    s->pad_left = 4;
    s->pad_top = 4;
    s->pad_right = 4;
    s->pad_bottom = 4;
    s->text_dx = 0;
    s->text_dy = 0;
}

const char *gs89_error_text(int code)
{
    if (code == GS89_OK) {
        return "ok";
    }
    if (code == GS89_ERR_NULL) {
        return "null context";
    }
    if (code == GS89_ERR_FULL) {
        return "fixed storage full";
    }
    if (code == GS89_ERR_BAD_ID) {
        return "bad id";
    }
    if (code == GS89_ERR_BAD_PARENT) {
        return "bad parent";
    }
    if (code == GS89_ERR_BAD_RANGE) {
        return "bad range";
    }
    if (code == GS89_ERR_NOT_VISIBLE) {
        return "not visible";
    }
    return "unknown";
}

int gs89_last_error(const GS89_Context *ctx)
{
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    return ctx->last_error;
}

int gs89_style_create(GS89_Context *ctx)
{
    int i;
    GS89_Style *s;
    const GS89_Style *base;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    for (i = 0; i < GS89_MAX_STYLES; i = i + 1) {
        if (ctx->styles[i].used == 0) {
            s = &ctx->styles[i];
            base = gs89_style_get_inner(ctx, ctx->default_style_id);
            if (base != 0) {
                *s = *base;
            }
            s->used = 1;
            ctx->last_error = GS89_OK;
            return i + 1;
        }
    }
    return gs89_fail(ctx, GS89_ERR_FULL);
}

int gs89_style_copy(GS89_Context *ctx, int source_style_id)
{
    int id;
    GS89_Style *dst;
    const GS89_Style *src;
    src = gs89_style_get_inner(ctx, source_style_id);
    if (src == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    id = gs89_style_create(ctx);
    if (id <= 0) {
        return id;
    }
    dst = gs89_style_ref_inner(ctx, id);
    if (dst == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    *dst = *src;
    dst->used = 1;
    return id;
}

int gs89_style_set_box(GS89_Context *ctx, int style_id, GS89_Color bg, GS89_Color hover, GS89_Color down, GS89_Color border)
{
    GS89_Style *s;
    s = gs89_style_ref_inner(ctx, style_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->bg = bg;
    s->bg_hover = hover;
    s->bg_down = down;
    s->border = border;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_style_set_text(GS89_Context *ctx, int style_id, GS89_Color fg, GS89_Color fg_off, int dx, int dy)
{
    GS89_Style *s;
    s = gs89_style_ref_inner(ctx, style_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->fg = fg;
    s->fg_off = fg_off;
    s->text_dx = dx;
    s->text_dy = dy;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_style_set_padding(GS89_Context *ctx, int style_id, int left, int top, int right, int bottom)
{
    GS89_Style *s;
    s = gs89_style_ref_inner(ctx, style_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->pad_left = left;
    s->pad_top = top;
    s->pad_right = right;
    s->pad_bottom = bottom;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_style_set_bar(GS89_Context *ctx, int style_id, GS89_Color back, GS89_Color fill)
{
    GS89_Style *s;
    s = gs89_style_ref_inner(ctx, style_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->bar_back = back;
    s->bar_fill = fill;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_screen_create(GS89_Context *ctx, const char *name, int layer, int modal)
{
    int screen_id;
    int root_id;
    GS89_Screen *s;
    GS89_Widget *root;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    screen_id = gs89_take_screen_slot(ctx);
    if (screen_id <= 0) {
        return screen_id;
    }
    root_id = gs89_take_widget_slot(ctx);
    if (root_id <= 0) {
        return root_id;
    }
    s = &ctx->screens[screen_id - 1];
    s->used = 1;
    s->id = screen_id;
    gs89_copy_chars(s->name, GS89_NAME_MAX, name);
    s->visible = 0;
    s->modal = modal != 0 ? 1 : 0;
    s->layer = layer;
    s->root_widget_id = root_id;
    root = &ctx->widgets[root_id - 1];
    root->used = 1;
    root->id = root_id;
    root->screen_id = screen_id;
    root->parent_id = 0;
    root->first_child_id = 0;
    root->last_child_id = 0;
    root->prev_sibling_id = 0;
    root->next_sibling_id = 0;
    root->kind = GS89_WIDGET_ROOT;
    root->x = 0;
    root->y = 0;
    root->w = ctx->screen_w;
    root->h = ctx->screen_h;
    root->abs_x = 0;
    root->abs_y = 0;
    root->abs_w = ctx->screen_w;
    root->abs_h = ctx->screen_h;
    root->visible = 1;
    root->enabled = 1;
    root->focusable = 0;
    root->hovered = 0;
    root->down = 0;
    root->focused = 0;
    root->selected = 0;
    root->style_id = ctx->default_style_id;
    root->text_id = 0;
    root->image_id = 0;
    root->image_hover_id = 0;
    root->image_down_id = 0;
    root->min_value = 0;
    root->max_value = 100;
    root->value = 0;
    root->step = 1;
    root->bar_mode = GS89_BAR_LEFT_RIGHT;
    root->scroll_x = 0;
    root->scroll_y = 0;
    root->clip_children = 0;
    root->spacing = 0;
    root->pad = 0;
    root->grid_cols = 1;
    root->grid_rows = 1;
    root->action_id[0] = 0;
    root->action_id[1] = 0;
    root->action_id[2] = 0;
    root->action_id[3] = 0;
    root->action_id[4] = 0;
    root->action_id[5] = 0;
    root->action_id[6] = 0;
    root->action_id[7] = 0;
    ctx->last_error = GS89_OK;
    return screen_id;
}

int gs89_screen_root(const GS89_Context *ctx, int screen_id)
{
    const GS89_Screen *s;
    s = gs89_screen_get_inner(ctx, screen_id);
    if (s == 0) {
        return GS89_INVALID_ID;
    }
    return s->root_widget_id;
}

int gs89_screen_show(GS89_Context *ctx, int screen_id)
{
    GS89_Screen *s;
    s = gs89_screen_ref_inner(ctx, screen_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->visible = 1;
    gs89_push_event(ctx, GS89_EVENT_SHOW, screen_id, s->root_widget_id, 0, 0);
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_screen_hide(GS89_Context *ctx, int screen_id)
{
    GS89_Screen *s;
    const GS89_Widget *w;
    s = gs89_screen_ref_inner(ctx, screen_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->visible = 0;
    w = gs89_widget_get(ctx, ctx->hot_widget_id);
    if (w != 0 && w->screen_id == screen_id) {
        ctx->hot_widget_id = 0;
    }
    w = gs89_widget_get(ctx, ctx->down_widget_id);
    if (w != 0 && w->screen_id == screen_id) {
        ctx->down_widget_id = 0;
    }
    w = gs89_widget_get(ctx, ctx->focus_widget_id);
    if (w != 0 && w->screen_id == screen_id) {
        ctx->focus_widget_id = 0;
    }
    gs89_push_event(ctx, GS89_EVENT_HIDE, screen_id, s->root_widget_id, 0, 0);
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_screen_toggle(GS89_Context *ctx, int screen_id)
{
    GS89_Screen *s;
    s = gs89_screen_ref_inner(ctx, screen_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    if (s->visible != 0) {
        return gs89_screen_hide(ctx, screen_id);
    }
    return gs89_screen_show(ctx, screen_id);
}

int gs89_screen_set_layer(GS89_Context *ctx, int screen_id, int layer)
{
    GS89_Screen *s;
    s = gs89_screen_ref_inner(ctx, screen_id);
    if (s == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    s->layer = layer;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_screen_find(const GS89_Context *ctx, const char *name)
{
    int i;
    if (ctx == 0 || name == 0) {
        return GS89_INVALID_ID;
    }
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        if (ctx->screens[i].used != 0) {
            if (gs89_chars_same(ctx->screens[i].name, name) != 0) {
                return i + 1;
            }
        }
    }
    return GS89_INVALID_ID;
}

int gs89_panel(GS89_Context *ctx, int parent_id, int x, int y, int w, int h)
{
    return gs89_make_widget(ctx, parent_id, GS89_WIDGET_PANEL, x, y, w, h);
}

int gs89_window(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *title)
{
    int id;
    GS89_Widget *widget;
    int text_id;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_WINDOW, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    text_id = gs89_take_text_slot(ctx, title);
    if (text_id <= 0) {
        return text_id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->text_id = text_id;
    }
    return id;
}

int gs89_label(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *text)
{
    int id;
    GS89_Widget *widget;
    int text_id;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_LABEL, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    text_id = gs89_take_text_slot(ctx, text);
    if (text_id <= 0) {
        return text_id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->text_id = text_id;
    }
    return id;
}

int gs89_button(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, const char *text, int action_id)
{
    int id;
    GS89_Widget *widget;
    int text_id;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_BUTTON, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    text_id = gs89_take_text_slot(ctx, text);
    if (text_id <= 0) {
        return text_id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->text_id = text_id;
        widget->action_id[GS89_ACTION_CLICK] = action_id;
        widget->action_id[GS89_ACTION_SUBMIT] = action_id;
    }
    return id;
}

int gs89_image(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int image_id)
{
    int id;
    GS89_Widget *widget;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_IMAGE, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->image_id = image_id;
    }
    return id;
}

int gs89_image_button(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int image_id, int action_id)
{
    int id;
    GS89_Widget *widget;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_IMAGE_BUTTON, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->image_id = image_id;
        widget->action_id[GS89_ACTION_CLICK] = action_id;
        widget->action_id[GS89_ACTION_SUBMIT] = action_id;
    }
    return id;
}

int gs89_bar(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int min_value, int max_value, int value, int action_id)
{
    int id;
    GS89_Widget *widget;
    if (max_value <= min_value) {
        return gs89_fail(ctx, GS89_ERR_BAD_RANGE);
    }
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_BAR, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->min_value = min_value;
        widget->max_value = max_value;
        widget->value = gs89_clamp_int(value, min_value, max_value);
        widget->step = 1;
        widget->action_id[GS89_ACTION_CHANGE] = action_id;
    }
    return id;
}

int gs89_vbox(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int pad, int spacing)
{
    int id;
    GS89_Widget *widget;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_VBOX, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->pad = pad;
        widget->spacing = spacing;
    }
    return id;
}

int gs89_hbox(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int pad, int spacing)
{
    int id;
    GS89_Widget *widget;
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_HBOX, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->pad = pad;
        widget->spacing = spacing;
    }
    return id;
}

int gs89_grid(GS89_Context *ctx, int parent_id, int x, int y, int w, int h, int cols, int rows, int pad, int spacing)
{
    int id;
    GS89_Widget *widget;
    if (cols <= 0 || rows <= 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_RANGE);
    }
    id = gs89_make_widget(ctx, parent_id, GS89_WIDGET_GRID, x, y, w, h);
    if (id <= 0) {
        return id;
    }
    widget = gs89_widget_ref(ctx, id);
    if (widget != 0) {
        widget->grid_cols = cols;
        widget->grid_rows = rows;
        widget->pad = pad;
        widget->spacing = spacing;
    }
    return id;
}

int gs89_viewport(GS89_Context *ctx, int parent_id, int x, int y, int w, int h)
{
    return gs89_make_widget(ctx, parent_id, GS89_WIDGET_VIEWPORT, x, y, w, h);
}

int gs89_widget_set_rect(GS89_Context *ctx, int widget_id, int x, int y, int w, int h)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->x = x;
    widget->y = y;
    widget->w = w;
    widget->h = h;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_text(GS89_Context *ctx, int widget_id, const char *text)
{
    GS89_Widget *widget;
    int text_id;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    if (widget->text_id == 0) {
        text_id = gs89_take_text_slot(ctx, text);
        if (text_id <= 0) {
            return text_id;
        }
        widget->text_id = text_id;
    } else {
        gs89_text_set_slot(ctx, widget->text_id, text);
    }
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_style(GS89_Context *ctx, int widget_id, int style_id)
{
    GS89_Widget *widget;
    if (gs89_style_get_inner(ctx, style_id) == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->style_id = style_id;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_visible(GS89_Context *ctx, int widget_id, int visible)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->visible = visible != 0 ? 1 : 0;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_enabled(GS89_Context *ctx, int widget_id, int enabled)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->enabled = enabled != 0 ? 1 : 0;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_action(GS89_Context *ctx, int widget_id, int slot, int action_id)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    if (slot < 0 || slot >= GS89_ACTION_COUNT) {
        return gs89_fail(ctx, GS89_ERR_BAD_RANGE);
    }
    widget->action_id[slot] = action_id;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_image_states(GS89_Context *ctx, int widget_id, int base_image_id, int hover_image_id, int down_image_id)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->image_id = base_image_id;
    widget->image_hover_id = hover_image_id;
    widget->image_down_id = down_image_id;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_widget_set_scroll(GS89_Context *ctx, int widget_id, int x, int y)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->scroll_x = x;
    widget->scroll_y = y;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_bar_set_value(GS89_Context *ctx, int widget_id, int value)
{
    GS89_Widget *widget;
    widget = gs89_widget_ref(ctx, widget_id);
    if (widget == 0 || widget->kind != GS89_WIDGET_BAR) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    widget->value = gs89_clamp_int(value, widget->min_value, widget->max_value);
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_bar_get_value(const GS89_Context *ctx, int widget_id)
{
    const GS89_Widget *widget;
    widget = gs89_widget_get(ctx, widget_id);
    if (widget == 0 || widget->kind != GS89_WIDGET_BAR) {
        return 0;
    }
    return widget->value;
}

const char *gs89_widget_text(const GS89_Context *ctx, int widget_id)
{
    const GS89_Widget *widget;
    if (ctx == 0) {
        return 0;
    }
    widget = gs89_widget_get(ctx, widget_id);
    if (widget == 0) {
        return 0;
    }
    if (widget->text_id <= 0 || widget->text_id > GS89_MAX_TEXTS) {
        return 0;
    }
    if (ctx->texts[widget->text_id - 1].used == 0) {
        return 0;
    }
    return ctx->texts[widget->text_id - 1].value;
}

void gs89_layout(GS89_Context *ctx)
{
    int i;
    GS89_Widget *root;
    if (ctx == 0) {
        return;
    }
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        if (ctx->screens[i].used != 0) {
            root = gs89_widget_ref(ctx, ctx->screens[i].root_widget_id);
            if (root != 0) {
                root->x = 0;
                root->y = 0;
                root->w = ctx->screen_w;
                root->h = ctx->screen_h;
                gs89_layout_rec(ctx, root->id, 0, 0);
            }
        }
    }
}

int gs89_pick(GS89_Context *ctx, int x, int y)
{
    int i;
    int hit;
    int best_hit;
    int best_layer;
    int min_layer;
    GS89_Screen *s;
    GS89_Rect no_clip;
    if (ctx == 0) {
        return GS89_INVALID_ID;
    }
    gs89_layout(ctx);
    best_hit = 0;
    best_layer = -32767;
    min_layer = gs89_screen_top_modal_layer(ctx);
    no_clip.x = 0;
    no_clip.y = 0;
    no_clip.w = 0;
    no_clip.h = 0;
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        s = &ctx->screens[i];
        if (s->used != 0 && s->visible != 0 && s->layer >= min_layer) {
            hit = gs89_hit_rec(ctx, s->root_widget_id, x, y, 0, no_clip);
            if (hit != 0) {
                if (best_hit == 0 || s->layer > best_layer || (s->layer == best_layer && s->id > gs89_widget_get(ctx, best_hit)->screen_id)) {
                    best_hit = hit;
                    best_layer = s->layer;
                }
            }
        }
    }
    return best_hit;
}

int gs89_focus_set(GS89_Context *ctx, int widget_id)
{
    GS89_Widget *old_widget;
    GS89_Widget *new_widget;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    if (widget_id != 0 && gs89_widget_can_focus(ctx, widget_id) == 0) {
        return gs89_fail(ctx, GS89_ERR_BAD_ID);
    }
    if (ctx->focus_widget_id == widget_id) {
        return GS89_OK;
    }
    old_widget = gs89_widget_ref(ctx, ctx->focus_widget_id);
    if (old_widget != 0) {
        old_widget->focused = 0;
        gs89_push_event(ctx, GS89_EVENT_BLUR, old_widget->screen_id, old_widget->id, old_widget->action_id[GS89_ACTION_BLUR], old_widget->value);
    }
    ctx->focus_widget_id = widget_id;
    new_widget = gs89_widget_ref(ctx, widget_id);
    if (new_widget != 0) {
        new_widget->focused = 1;
        gs89_push_event(ctx, GS89_EVENT_FOCUS, new_widget->screen_id, new_widget->id, new_widget->action_id[GS89_ACTION_FOCUS], new_widget->value);
    }
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_focus_next(GS89_Context *ctx, int dir)
{
    int start;
    int id;
    int pass;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    if (dir == 0) {
        dir = 1;
    }
    start = ctx->focus_widget_id;
    if (start <= 0 || start > GS89_MAX_WIDGETS) {
        if (dir > 0) {
            start = 0;
        } else {
            start = GS89_MAX_WIDGETS + 1;
        }
    }
    if (dir > 0) {
        for (pass = 0; pass < 2; pass = pass + 1) {
            id = start + 1;
            if (pass != 0) {
                id = 1;
            }
            while (id <= GS89_MAX_WIDGETS) {
                if (gs89_widget_can_focus(ctx, id) != 0) {
                    return gs89_focus_set(ctx, id);
                }
                id = id + 1;
                if (pass != 0 && id > start) {
                    break;
                }
            }
        }
    } else {
        for (pass = 0; pass < 2; pass = pass + 1) {
            id = start - 1;
            if (pass != 0) {
                id = GS89_MAX_WIDGETS;
            }
            while (id >= 1) {
                if (gs89_widget_can_focus(ctx, id) != 0) {
                    return gs89_focus_set(ctx, id);
                }
                id = id - 1;
                if (pass != 0 && id < start) {
                    break;
                }
            }
        }
    }
    return gs89_fail(ctx, GS89_ERR_BAD_ID);
}

void gs89_update(GS89_Context *ctx, const GS89_Input *input)
{
    GS89_Input empty;
    GS89_Input in;
    GS89_Widget *old_hot;
    GS89_Widget *new_hot;
    GS89_Widget *down_widget;
    int hit;
    int pressed;
    int released;
    int mouse_down;
    if (ctx == 0) {
        return;
    }
    if (input == 0) {
        gs89_input_clear(&empty);
        input = &empty;
    }
    in = *input;
    mouse_down = in.mouse_down != 0 ? 1 : 0;
    pressed = in.mouse_pressed != 0 ? 1 : 0;
    released = in.mouse_released != 0 ? 1 : 0;
    if (mouse_down != 0 && ctx->prev_mouse_down == 0) {
        pressed = 1;
    }
    if (mouse_down == 0 && ctx->prev_mouse_down != 0) {
        released = 1;
    }
    hit = gs89_pick(ctx, in.mouse_x, in.mouse_y);
    if (hit != ctx->hot_widget_id) {
        old_hot = gs89_widget_ref(ctx, ctx->hot_widget_id);
        if (old_hot != 0) {
            old_hot->hovered = 0;
            gs89_push_event(ctx, GS89_EVENT_UNHOVER, old_hot->screen_id, old_hot->id, old_hot->action_id[GS89_ACTION_UNHOVER], old_hot->value);
        }
        ctx->hot_widget_id = hit;
        new_hot = gs89_widget_ref(ctx, hit);
        if (new_hot != 0) {
            new_hot->hovered = 1;
            gs89_push_event(ctx, GS89_EVENT_HOVER, new_hot->screen_id, new_hot->id, new_hot->action_id[GS89_ACTION_HOVER], new_hot->value);
        }
    }
    if (pressed != 0) {
        ctx->down_widget_id = hit;
        down_widget = gs89_widget_ref(ctx, hit);
        if (down_widget != 0) {
            down_widget->down = 1;
            gs89_focus_set(ctx, down_widget->id);
            if (down_widget->kind == GS89_WIDGET_BAR) {
                gs89_bar_change_from_point(ctx, down_widget->id, in.mouse_x, in.mouse_y);
            }
        }
    }
    down_widget = gs89_widget_ref(ctx, ctx->down_widget_id);
    if (mouse_down != 0 && down_widget != 0 && down_widget->kind == GS89_WIDGET_BAR) {
        gs89_bar_change_from_point(ctx, down_widget->id, in.mouse_x, in.mouse_y);
    }
    if (released != 0) {
        down_widget = gs89_widget_ref(ctx, ctx->down_widget_id);
        if (down_widget != 0) {
            down_widget->down = 0;
            if (down_widget->id == hit) {
                gs89_button_fire(ctx, down_widget->id);
            }
        }
        ctx->down_widget_id = 0;
    }
    if (in.key_tab != 0) {
        if (in.key_shift != 0) {
            gs89_focus_next(ctx, -1);
        } else {
            gs89_focus_next(ctx, 1);
        }
    } else if (in.key_down != 0) {
        gs89_focus_next(ctx, 1);
    } else if (in.key_up != 0) {
        gs89_focus_next(ctx, -1);
    }
    if (in.key_left != 0) {
        gs89_keyboard_bar(ctx, ctx->focus_widget_id, -1);
    }
    if (in.key_right != 0) {
        gs89_keyboard_bar(ctx, ctx->focus_widget_id, 1);
    }
    if (in.key_accept != 0) {
        down_widget = gs89_widget_ref(ctx, ctx->focus_widget_id);
        if (down_widget != 0) {
            gs89_push_event(ctx, GS89_EVENT_SUBMIT, down_widget->screen_id, down_widget->id, down_widget->action_id[GS89_ACTION_SUBMIT], down_widget->value);
            gs89_button_fire(ctx, down_widget->id);
        }
    }
    if (in.key_cancel != 0) {
        down_widget = gs89_widget_ref(ctx, ctx->focus_widget_id);
        if (down_widget != 0) {
            gs89_push_event(ctx, GS89_EVENT_CANCEL, down_widget->screen_id, down_widget->id, down_widget->action_id[GS89_ACTION_CANCEL], down_widget->value);
        } else {
            gs89_push_event(ctx, GS89_EVENT_CANCEL, 0, 0, 0, 0);
        }
    }
    ctx->prev_mouse_down = mouse_down;
}

void gs89_render(GS89_Context *ctx, const GS89_Renderer *renderer)
{
    int rendered[GS89_MAX_SCREENS];
    int i;
    int pass;
    int best_i;
    int best_layer;
    if (ctx == 0 || renderer == 0) {
        return;
    }
    gs89_layout(ctx);
    for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
        rendered[i] = 0;
    }
    for (pass = 0; pass < GS89_MAX_SCREENS; pass = pass + 1) {
        best_i = -1;
        best_layer = 0;
        for (i = 0; i < GS89_MAX_SCREENS; i = i + 1) {
            if (rendered[i] == 0 && ctx->screens[i].used != 0 && ctx->screens[i].visible != 0) {
                if (best_i < 0 || ctx->screens[i].layer < best_layer || (ctx->screens[i].layer == best_layer && i < best_i)) {
                    best_i = i;
                    best_layer = ctx->screens[i].layer;
                }
            }
        }
        if (best_i < 0) {
            break;
        }
        rendered[best_i] = 1;
        gs89_render_rec(ctx, renderer, ctx->screens[best_i].root_widget_id);
    }
}

int gs89_push_event(GS89_Context *ctx, int kind, int screen_id, int widget_id, int action_id, int value)
{
    GS89_Event *ev;
    if (ctx == 0) {
        return GS89_ERR_NULL;
    }
    if (ctx->event_count >= GS89_MAX_EVENTS) {
        return gs89_fail(ctx, GS89_ERR_FULL);
    }
    ev = &ctx->events[ctx->event_tail];
    ev->kind = kind;
    ev->screen_id = screen_id;
    ev->widget_id = widget_id;
    ev->action_id = action_id;
    ev->value = value;
    ctx->event_tail = ctx->event_tail + 1;
    if (ctx->event_tail >= GS89_MAX_EVENTS) {
        ctx->event_tail = 0;
    }
    ctx->event_count = ctx->event_count + 1;
    ctx->last_error = GS89_OK;
    return GS89_OK;
}

int gs89_poll_event(GS89_Context *ctx, GS89_Event *event_out)
{
    GS89_Event *ev;
    if (ctx == 0) {
        return 0;
    }
    if (ctx->event_count <= 0) {
        return 0;
    }
    ev = &ctx->events[ctx->event_head];
    if (event_out != 0) {
        *event_out = *ev;
    }
    ev->kind = GS89_EVENT_NONE;
    ev->screen_id = 0;
    ev->widget_id = 0;
    ev->action_id = 0;
    ev->value = 0;
    ctx->event_head = ctx->event_head + 1;
    if (ctx->event_head >= GS89_MAX_EVENTS) {
        ctx->event_head = 0;
    }
    ctx->event_count = ctx->event_count - 1;
    return 1;
}

void gs89_events_clear(GS89_Context *ctx)
{
    if (ctx == 0) {
        return;
    }
    ctx->event_head = 0;
    ctx->event_tail = 0;
    ctx->event_count = 0;
}
