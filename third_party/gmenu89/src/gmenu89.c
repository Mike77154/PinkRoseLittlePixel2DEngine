#include "gmenu89.h"
#include <string.h>

static const int gmenu_radial_cos16[16] = { 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98, 0, 98, 181, 237 };
static const int gmenu_radial_sin16[16] = { 0, 98, 181, 237, 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98 };

static void gmenu_zero_memory(void *ptr, size_t size)
{
    unsigned char *p;
    size_t i;

    p = (unsigned char *)ptr;
    i = 0U;
    while (i < size) {
        p[i] = 0U;
        i++;
    }
}

static void gmenu_copy_text(char *dst, int dst_size, const char *src)
{
    int i;

    if (dst == (char *)0 || dst_size <= 0) {
        return;
    }

    if (src == (const char *)0) {
        dst[0] = '\0';
        return;
    }

    i = 0;
    while (i < dst_size - 1 && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int gmenu_valid_menu(const GMENU_Context *ctx, int menu_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (menu_id < 0 || menu_id >= GMENU_MAX_MENUS) {
        return GMENU_FALSE;
    }
    if (!ctx->menus[menu_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static int gmenu_valid_item(const GMENU_Context *ctx, int item_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (item_id < 0 || item_id >= GMENU_MAX_ITEMS) {
        return GMENU_FALSE;
    }
    if (!ctx->items[item_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static int gmenu_valid_choice(const GMENU_Context *ctx, int choice_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (choice_id < 0 || choice_id >= GMENU_MAX_CHOICES) {
        return GMENU_FALSE;
    }
    if (!ctx->choices[choice_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static int gmenu_valid_style(const GMENU_Context *ctx, int style_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (style_id < 0 || style_id >= GMENU_MAX_STYLES) {
        return GMENU_FALSE;
    }
    if (!ctx->styles[style_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static int gmenu_valid_group(const GMENU_Context *ctx, int group_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (group_id < 0 || group_id >= GMENU_MAX_GROUPS) {
        return GMENU_FALSE;
    }
    if (!ctx->groups[group_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static int gmenu_valid_group_link(const GMENU_Context *ctx, int link_id)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_FALSE;
    }
    if (link_id < 0 || link_id >= GMENU_MAX_GROUP_LINKS) {
        return GMENU_FALSE;
    }
    if (!ctx->group_links[link_id].used) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static GMENU_Menu *gmenu_menu_mut(GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return (GMENU_Menu *)0;
    }
    return &ctx->menus[menu_id];
}

static GMENU_Item *gmenu_item_mut(GMENU_Context *ctx, int item_id)
{
    if (!gmenu_valid_item(ctx, item_id)) {
        return (GMENU_Item *)0;
    }
    return &ctx->items[item_id];
}

static long gmenu_default_item_flags(int type)
{
    long flags;

    flags = 0L;
    if (type == GMENU_ITEM_ACTION ||
        type == GMENU_ITEM_SUBMENU ||
        type == GMENU_ITEM_BACK ||
        type == GMENU_ITEM_TOGGLE ||
        type == GMENU_ITEM_INT_SLIDER ||
        type == GMENU_ITEM_FX_SLIDER ||
        type == GMENU_ITEM_CHOICE ||
        type == GMENU_ITEM_CUSTOM) {
        flags |= GMENU_ITEM_SELECTABLE;
    }

    if (type == GMENU_ITEM_TOGGLE || type == GMENU_ITEM_CHOICE) {
        flags |= GMENU_ITEM_WRAP_VALUE;
    }

    return flags;
}

static void gmenu_set_default_menu(GMENU_Menu *menu, int id)
{
    if (menu == (GMENU_Menu *)0) {
        return;
    }

    gmenu_zero_memory(menu, sizeof(GMENU_Menu));
    menu->used = GMENU_TRUE;
    menu->id = id;
    menu->stable_id = GMENU_ID_NONE;
    menu->style_id = GMENU_ID_NONE;
    menu->flags = GMENU_MENU_WRAP_CURSOR | GMENU_MENU_SCROLL | GMENU_MENU_VALUE_FIRST;
    menu->layout = GMENU_LAYOUT_VERTICAL;
    menu->rect.x = 0L;
    menu->rect.y = 0L;
    menu->rect.w = GMENU_DEFAULT_ITEM_W;
    menu->rect.h = GMENU_DEFAULT_ITEM_H * 8L;
    menu->item_w = GMENU_DEFAULT_ITEM_W;
    menu->item_h = GMENU_DEFAULT_ITEM_H;
    menu->gap_x = GMENU_DEFAULT_GAP_X;
    menu->gap_y = GMENU_DEFAULT_GAP_Y;
    menu->pad_x = 0L;
    menu->pad_y = 0L;
    menu->columns = 1;
    menu->page_size = 0;
    menu->scroll = 0;
    menu->first_item = GMENU_ID_NONE;
    menu->last_item = GMENU_ID_NONE;
    menu->selected_item = GMENU_ID_NONE;
    menu->parent_menu = GMENU_ID_NONE;
    menu->last_selected_item = GMENU_ID_NONE;
}

static int gmenu_alloc_menu(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_MENUS) {
        if (!ctx->menus[i].used) {
            gmenu_set_default_menu(&ctx->menus[i], i);
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_alloc_item(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_ITEMS) {
        if (!ctx->items[i].used) {
            gmenu_zero_memory(&ctx->items[i], sizeof(GMENU_Item));
            ctx->items[i].used = GMENU_TRUE;
            ctx->items[i].id = i;
            ctx->items[i].stable_id = GMENU_ID_NONE;
            ctx->items[i].style_id = GMENU_ID_NONE;
            ctx->items[i].group_id = GMENU_ID_NONE;
            ctx->items[i].menu_id = GMENU_ID_NONE;
            ctx->items[i].target_menu = GMENU_ID_NONE;
            ctx->items[i].next_item = GMENU_ID_NONE;
            ctx->items[i].prev_item = GMENU_ID_NONE;
            ctx->items[i].nav_up = GMENU_ID_NONE;
            ctx->items[i].nav_down = GMENU_ID_NONE;
            ctx->items[i].nav_left = GMENU_ID_NONE;
            ctx->items[i].nav_right = GMENU_ID_NONE;
            ctx->items[i].choice_first = GMENU_ID_NONE;
            ctx->items[i].choice_last = GMENU_ID_NONE;
            ctx->items[i].min_i = 0;
            ctx->items[i].max_i = 1;
            ctx->items[i].step_i = 1;
            ctx->items[i].min_fx = 0L;
            ctx->items[i].max_fx = GMENU_FX_ONE;
            ctx->items[i].step_fx = GMENU_FX_ONE;
            ctx->items[i].rect.x = 0L;
            ctx->items[i].rect.y = 0L;
            ctx->items[i].rect.w = GMENU_DEFAULT_ITEM_W;
            ctx->items[i].rect.h = GMENU_DEFAULT_ITEM_H;
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_alloc_choice(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_CHOICES) {
        if (!ctx->choices[i].used) {
            gmenu_zero_memory(&ctx->choices[i], sizeof(GMENU_Choice));
            ctx->choices[i].used = GMENU_TRUE;
            ctx->choices[i].id = i;
            ctx->choices[i].stable_id = GMENU_ID_NONE;
            ctx->choices[i].item_id = GMENU_ID_NONE;
            ctx->choices[i].next_choice = GMENU_ID_NONE;
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_alloc_style(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_STYLES) {
        if (!ctx->styles[i].used) {
            gmenu_zero_memory(&ctx->styles[i], sizeof(GMENU_Style));
            ctx->styles[i].used = GMENU_TRUE;
            ctx->styles[i].id = i;
            ctx->styles[i].stable_id = GMENU_ID_NONE;
            ctx->styles[i].align_x = GMENU_ALIGN_START;
            ctx->styles[i].align_y = GMENU_ALIGN_CENTER;
            ctx->styles[i].gap_x = GMENU_DEFAULT_GAP_X;
            ctx->styles[i].gap_y = GMENU_DEFAULT_GAP_Y;
            ctx->styles[i].color_bg_id = GMENU_ID_NONE;
            ctx->styles[i].color_text_id = GMENU_ID_NONE;
            ctx->styles[i].color_value_id = GMENU_ID_NONE;
            ctx->styles[i].color_border_id = GMENU_ID_NONE;
            ctx->styles[i].color_accent_id = GMENU_ID_NONE;
            ctx->styles[i].font_id = GMENU_ID_NONE;
            ctx->styles[i].icon_id = GMENU_ID_NONE;
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_alloc_group(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_GROUPS) {
        if (!ctx->groups[i].used) {
            gmenu_zero_memory(&ctx->groups[i], sizeof(GMENU_Group));
            ctx->groups[i].used = GMENU_TRUE;
            ctx->groups[i].id = i;
            ctx->groups[i].stable_id = GMENU_ID_NONE;
            ctx->groups[i].menu_id = GMENU_ID_NONE;
            ctx->groups[i].first_link = GMENU_ID_NONE;
            ctx->groups[i].last_link = GMENU_ID_NONE;
            ctx->groups[i].focused_item = GMENU_ID_NONE;
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_alloc_group_link(GMENU_Context *ctx)
{
    int i;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    i = 0;
    while (i < GMENU_MAX_GROUP_LINKS) {
        if (!ctx->group_links[i].used) {
            gmenu_zero_memory(&ctx->group_links[i], sizeof(GMENU_GroupLink));
            ctx->group_links[i].used = GMENU_TRUE;
            ctx->group_links[i].id = i;
            ctx->group_links[i].group_id = GMENU_ID_NONE;
            ctx->group_links[i].item_id = GMENU_ID_NONE;
            ctx->group_links[i].next_link = GMENU_ID_NONE;
            ctx->group_links[i].prev_link = GMENU_ID_NONE;
            return i;
        }
        i++;
    }

    return GMENU_ERR_FULL;
}

static int gmenu_clamp_int(int value, int min_value, int max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

static GMENU_FX gmenu_clamp_fx(GMENU_FX value, GMENU_FX min_value, GMENU_FX max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

static int gmenu_get_item_int_value(const GMENU_Item *item)
{
    if (item == (const GMENU_Item *)0) {
        return 0;
    }
    if (item->bind_i != (int *)0) {
        return *item->bind_i;
    }
    return item->value_i;
}

static void gmenu_set_item_int_value(GMENU_Item *item, int value)
{
    if (item == (GMENU_Item *)0) {
        return;
    }
    item->value_i = value;
    if (item->bind_i != (int *)0) {
        *item->bind_i = value;
    }
}

static GMENU_FX gmenu_get_item_fx_value(const GMENU_Item *item)
{
    if (item == (const GMENU_Item *)0) {
        return 0L;
    }
    if (item->bind_fx != (GMENU_FX *)0) {
        return *item->bind_fx;
    }
    return item->value_fx;
}

static void gmenu_set_item_fx_value(GMENU_Item *item, GMENU_FX value)
{
    if (item == (GMENU_Item *)0) {
        return;
    }
    item->value_fx = value;
    if (item->bind_fx != (GMENU_FX *)0) {
        *item->bind_fx = value;
    }
}

static void gmenu_long_to_text(long value, char *out_text, int out_size)
{
    char tmp[32];
    int count;
    int i;
    int negative;
    unsigned long uvalue;

    if (out_text == (char *)0 || out_size <= 0) {
        return;
    }

    if (value == 0L) {
        if (out_size > 1) {
            out_text[0] = '0';
            out_text[1] = '\0';
        } else {
            out_text[0] = '\0';
        }
        return;
    }

    negative = GMENU_FALSE;
    if (value < 0L) {
        negative = GMENU_TRUE;
        uvalue = (unsigned long)(-(value + 1L)) + 1UL;
    } else {
        uvalue = (unsigned long)value;
    }

    count = 0;
    while (uvalue > 0UL && count < (int)sizeof(tmp)) {
        tmp[count] = (char)('0' + (char)(uvalue % 10UL));
        uvalue = uvalue / 10UL;
        count++;
    }

    i = 0;
    if (negative && i < out_size - 1) {
        out_text[i] = '-';
        i++;
    }

    while (count > 0 && i < out_size - 1) {
        count--;
        out_text[i] = tmp[count];
        i++;
    }
    out_text[i] = '\0';
}

static void gmenu_append_char(char *out_text, int out_size, int *io_pos, char c)
{
    if (out_text == (char *)0 || io_pos == (int *)0 || out_size <= 0) {
        return;
    }
    if (*io_pos < out_size - 1) {
        out_text[*io_pos] = c;
        *io_pos = *io_pos + 1;
        out_text[*io_pos] = '\0';
    }
}

static void gmenu_append_text(char *out_text, int out_size, int *io_pos, const char *text)
{
    int i;

    if (text == (const char *)0) {
        return;
    }

    i = 0;
    while (text[i] != '\0') {
        gmenu_append_char(out_text, out_size, io_pos, text[i]);
        i++;
    }
}

static void gmenu_make_value_text(const GMENU_Context *ctx, const GMENU_Item *item, char *out_text, int out_size)
{
    const GMENU_Choice *choice;
    int value;

    if (out_text == (char *)0 || out_size <= 0) {
        return;
    }
    out_text[0] = '\0';

    if (item == (const GMENU_Item *)0) {
        return;
    }

    if (item->type == GMENU_ITEM_TOGGLE) {
        value = gmenu_get_item_int_value(item);
        if (value == 0) {
            gmenu_copy_text(out_text, out_size, "0");
        } else {
            gmenu_copy_text(out_text, out_size, "1");
        }
    } else if (item->type == GMENU_ITEM_INT_SLIDER) {
        value = gmenu_get_item_int_value(item);
        gmenu_long_to_text((long)value, out_text, out_size);
    } else if (item->type == GMENU_ITEM_FX_SLIDER) {
        gmenu_fx_to_text(gmenu_get_item_fx_value(item), out_text, out_size, 2);
    } else if (item->type == GMENU_ITEM_CHOICE) {
        choice = gmenu_get_choice_by_index(ctx, item->id, item->choice_index);
        if (choice != (const GMENU_Choice *)0) {
            gmenu_copy_text(out_text, out_size, choice->label);
        } else {
            gmenu_long_to_text((long)item->choice_index, out_text, out_size);
        }
    }
}

static int gmenu_item_selectable_raw(const GMENU_Item *item)
{
    if (item == (const GMENU_Item *)0) {
        return GMENU_FALSE;
    }
    if (!item->used) {
        return GMENU_FALSE;
    }
    if ((item->flags & GMENU_ITEM_HIDDEN) != 0L) {
        return GMENU_FALSE;
    }
    if ((item->flags & GMENU_ITEM_DISABLED) != 0L) {
        return GMENU_FALSE;
    }
    if ((item->flags & GMENU_ITEM_SELECTABLE) != 0L) {
        return GMENU_TRUE;
    }
    return GMENU_FALSE;
}

static int gmenu_push_event(GMENU_Context *ctx, int type, int menu_id, int item_id)
{
    GMENU_Event *ev;
    GMENU_Item *item;
    const GMENU_Choice *choice;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    if (ctx->event_count >= GMENU_MAX_EVENTS) {
        ctx->last_result = GMENU_ERR_FULL;
        return GMENU_ERR_FULL;
    }

    ev = &ctx->events[ctx->event_tail];
    gmenu_zero_memory(ev, sizeof(GMENU_Event));
    ev->type = type;
    ev->menu_id = menu_id;
    ev->item_id = item_id;
    ev->action_id = 0;
    ev->choice_index = 0;
    ev->choice_value = 0;
    ev->user_tag = 0L;

    if (gmenu_valid_item(ctx, item_id)) {
        item = &ctx->items[item_id];
        ev->action_id = item->action_id;
        ev->value_i = gmenu_get_item_int_value(item);
        ev->value_fx = gmenu_get_item_fx_value(item);
        ev->choice_index = item->choice_index;
        ev->user_tag = item->user_tag;
        if (item->type == GMENU_ITEM_CHOICE) {
            choice = gmenu_get_choice_by_index(ctx, item_id, item->choice_index);
            if (choice != (const GMENU_Choice *)0) {
                ev->choice_value = choice->value;
            }
        }
    } else if (gmenu_valid_menu(ctx, menu_id)) {
        ev->user_tag = ctx->menus[menu_id].user_tag;
    }

    ctx->event_tail++;
    if (ctx->event_tail >= GMENU_MAX_EVENTS) {
        ctx->event_tail = 0;
    }
    ctx->event_count++;
    return GMENU_OK;
}

static int gmenu_visible_ordinal_of_item(const GMENU_Context *ctx, const GMENU_Menu *menu, int item_id)
{
    int index;
    int cur;
    const GMENU_Item *item;

    if (ctx == (const GMENU_Context *)0 || menu == (const GMENU_Menu *)0) {
        return GMENU_ID_NONE;
    }

    index = 0;
    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if ((item->flags & GMENU_ITEM_HIDDEN) == 0L) {
            if (cur == item_id) {
                return index;
            }
            index++;
        }
        cur = item->next_item;
    }

    return GMENU_ID_NONE;
}

static int gmenu_selectable_ordinal_of_item(const GMENU_Context *ctx, const GMENU_Menu *menu, int item_id)
{
    int index;
    int cur;
    const GMENU_Item *item;

    if (ctx == (const GMENU_Context *)0 || menu == (const GMENU_Menu *)0) {
        return GMENU_ID_NONE;
    }

    index = 0;
    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if (gmenu_item_selectable_raw(item)) {
            if (cur == item_id) {
                return index;
            }
            index++;
        }
        cur = item->next_item;
    }

    return GMENU_ID_NONE;
}

static int gmenu_selectable_count(const GMENU_Context *ctx, const GMENU_Menu *menu)
{
    int count;
    int cur;
    const GMENU_Item *item;

    if (ctx == (const GMENU_Context *)0 || menu == (const GMENU_Menu *)0) {
        return 0;
    }

    count = 0;
    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if (gmenu_item_selectable_raw(item)) {
            count++;
        }
        cur = item->next_item;
    }
    return count;
}

static int gmenu_visible_count(const GMENU_Context *ctx, const GMENU_Menu *menu)
{
    int count;
    int cur;
    const GMENU_Item *item;

    if (ctx == (const GMENU_Context *)0 || menu == (const GMENU_Menu *)0) {
        return 0;
    }

    count = 0;
    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if ((item->flags & GMENU_ITEM_HIDDEN) == 0L) {
            count++;
        }
        cur = item->next_item;
    }
    return count;
}

static int gmenu_item_by_selectable_ordinal(const GMENU_Context *ctx, const GMENU_Menu *menu, int wanted)
{
    int index;
    int cur;
    const GMENU_Item *item;

    if (ctx == (const GMENU_Context *)0 || menu == (const GMENU_Menu *)0) {
        return GMENU_ID_NONE;
    }

    index = 0;
    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if (gmenu_item_selectable_raw(item)) {
            if (index == wanted) {
                return cur;
            }
            index++;
        }
        cur = item->next_item;
    }

    return GMENU_ID_NONE;
}

static int gmenu_first_selectable_item(const GMENU_Context *ctx, const GMENU_Menu *menu)
{
    return gmenu_item_by_selectable_ordinal(ctx, menu, 0);
}

static int gmenu_last_selectable_item(const GMENU_Context *ctx, const GMENU_Menu *menu)
{
    int count;

    count = gmenu_selectable_count(ctx, menu);
    if (count <= 0) {
        return GMENU_ID_NONE;
    }
    return gmenu_item_by_selectable_ordinal(ctx, menu, count - 1);
}

static void gmenu_ensure_scroll(GMENU_Context *ctx, int menu_id)
{
    GMENU_Menu *menu;
    int ord;

    if (!gmenu_valid_menu(ctx, menu_id)) {
        return;
    }

    menu = &ctx->menus[menu_id];
    if ((menu->flags & GMENU_MENU_SCROLL) == 0L) {
        return;
    }
    if (menu->page_size <= 0) {
        menu->scroll = 0;
        return;
    }
    if (!gmenu_valid_item(ctx, menu->selected_item)) {
        return;
    }

    ord = gmenu_visible_ordinal_of_item(ctx, menu, menu->selected_item);
    if (ord < 0) {
        return;
    }
    if (ord < menu->scroll) {
        menu->scroll = ord;
    }
    if (ord >= menu->scroll + menu->page_size) {
        menu->scroll = ord - menu->page_size + 1;
    }
    if (menu->scroll < 0) {
        menu->scroll = 0;
    }
}

static int gmenu_ensure_selection(GMENU_Context *ctx, int menu_id)
{
    GMENU_Menu *menu;
    int first;

    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    menu = &ctx->menus[menu_id];
    if (gmenu_valid_item(ctx, menu->selected_item)) {
        if (gmenu_item_selectable_raw(&ctx->items[menu->selected_item])) {
            gmenu_ensure_scroll(ctx, menu_id);
            return GMENU_OK;
        }
    }

    if ((menu->flags & GMENU_MENU_REMEMBER) != 0L) {
        if (gmenu_valid_item(ctx, menu->last_selected_item)) {
            if (gmenu_item_selectable_raw(&ctx->items[menu->last_selected_item])) {
                menu->selected_item = menu->last_selected_item;
                gmenu_ensure_scroll(ctx, menu_id);
                return GMENU_OK;
            }
        }
    }

    first = gmenu_first_selectable_item(ctx, menu);
    menu->selected_item = first;
    menu->last_selected_item = first;
    gmenu_ensure_scroll(ctx, menu_id);

    if (first == GMENU_ID_NONE) {
        return GMENU_ERR_EMPTY;
    }
    return GMENU_OK;
}

static int gmenu_select_item_no_event(GMENU_Context *ctx, int menu_id, int item_id)
{
    GMENU_Menu *menu;

    if (!gmenu_valid_menu(ctx, menu_id) || !gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }

    menu = &ctx->menus[menu_id];
    if (ctx->items[item_id].menu_id != menu_id) {
        return GMENU_ERR_BAD_ID;
    }
    if (!gmenu_item_selectable_raw(&ctx->items[item_id])) {
        return GMENU_ERR_NOT_SELECTABLE;
    }

    menu->selected_item = item_id;
    menu->last_selected_item = item_id;
    ctx->focused_item = item_id;
    if (ctx->items[item_id].group_id != GMENU_ID_NONE) {
        ctx->focused_group = ctx->items[item_id].group_id;
        if (gmenu_valid_group(ctx, ctx->focused_group)) {
            ctx->groups[ctx->focused_group].focused_item = item_id;
        }
    }
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

static int gmenu_select_item_with_event(GMENU_Context *ctx, int menu_id, int item_id)
{
    int old_item;
    int r;

    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    old_item = ctx->menus[menu_id].selected_item;
    r = gmenu_select_item_no_event(ctx, menu_id, item_id);
    if (r == GMENU_OK && old_item != item_id) {
        gmenu_push_event(ctx, GMENU_EVENT_FOCUS, menu_id, item_id);
    }
    return r;
}

static int gmenu_find_nav_target(const GMENU_Context *ctx, const GMENU_Item *item, int direction)
{
    int target;

    if (ctx == (const GMENU_Context *)0 || item == (const GMENU_Item *)0) {
        return GMENU_ID_NONE;
    }

    target = GMENU_ID_NONE;
    if (direction == GMENU_DIR_UP) {
        target = item->nav_up;
    } else if (direction == GMENU_DIR_DOWN) {
        target = item->nav_down;
    } else if (direction == GMENU_DIR_LEFT) {
        target = item->nav_left;
    } else if (direction == GMENU_DIR_RIGHT) {
        target = item->nav_right;
    }

    if (gmenu_valid_item(ctx, target)) {
        if (gmenu_item_selectable_raw(&ctx->items[target])) {
            return target;
        }
    }

    return GMENU_ID_NONE;
}

static int gmenu_nav_delta_for_layout(const GMENU_Menu *menu, int direction)
{
    int columns;

    if (menu == (const GMENU_Menu *)0) {
        return 0;
    }

    columns = menu->columns;
    if (columns <= 0) {
        columns = 1;
    }

    if (menu->layout == GMENU_LAYOUT_VERTICAL || menu->layout == GMENU_LAYOUT_STACK) {
        if (direction == GMENU_DIR_UP) {
            return -1;
        }
        if (direction == GMENU_DIR_DOWN) {
            return 1;
        }
        return 0;
    }

    if (menu->layout == GMENU_LAYOUT_HORIZONTAL || menu->layout == GMENU_LAYOUT_TABS) {
        if (direction == GMENU_DIR_LEFT) {
            return -1;
        }
        if (direction == GMENU_DIR_RIGHT) {
            return 1;
        }
        return 0;
    }

    if (menu->layout == GMENU_LAYOUT_GRID) {
        if (direction == GMENU_DIR_LEFT) {
            return -1;
        }
        if (direction == GMENU_DIR_RIGHT) {
            return 1;
        }
        if (direction == GMENU_DIR_UP) {
            return -columns;
        }
        if (direction == GMENU_DIR_DOWN) {
            return columns;
        }
        return 0;
    }

    if (menu->layout == GMENU_LAYOUT_RADIAL) {
        if (direction == GMENU_DIR_UP || direction == GMENU_DIR_LEFT) {
            return -1;
        }
        if (direction == GMENU_DIR_DOWN || direction == GMENU_DIR_RIGHT) {
            return 1;
        }
        return 0;
    }

    if (direction == GMENU_DIR_UP || direction == GMENU_DIR_LEFT) {
        return -1;
    }
    if (direction == GMENU_DIR_DOWN || direction == GMENU_DIR_RIGHT) {
        return 1;
    }

    return 0;
}

static int gmenu_adjust_item(GMENU_Context *ctx, GMENU_Item *item, int direction)
{
    int sign;
    int value_i;
    int old_i;
    int step_i;
    GMENU_FX value_fx;
    GMENU_FX old_fx;
    GMENU_FX step_fx;
    int changed;
    const GMENU_Choice *choice;

    if (ctx == (GMENU_Context *)0 || item == (GMENU_Item *)0) {
        return GMENU_ERR_NULL;
    }

    if ((item->flags & GMENU_ITEM_DISABLED) != 0L) {
        return GMENU_ERR_DISABLED;
    }
    if ((item->flags & GMENU_ITEM_HIDDEN) != 0L) {
        return GMENU_ERR_HIDDEN;
    }
    if ((item->flags & GMENU_ITEM_READONLY) != 0L) {
        return GMENU_ERR_DISABLED;
    }

    sign = 0;
    if (direction == GMENU_DIR_LEFT || direction == GMENU_DIR_UP) {
        sign = -1;
    } else if (direction == GMENU_DIR_RIGHT || direction == GMENU_DIR_DOWN) {
        sign = 1;
    }

    if (sign == 0) {
        return GMENU_ERR_BAD_RANGE;
    }

    changed = GMENU_FALSE;

    if (item->type == GMENU_ITEM_TOGGLE) {
        old_i = gmenu_get_item_int_value(item);
        value_i = old_i == 0 ? 1 : 0;
        gmenu_set_item_int_value(item, value_i);
        changed = old_i != value_i;
    } else if (item->type == GMENU_ITEM_INT_SLIDER) {
        old_i = gmenu_get_item_int_value(item);
        step_i = item->step_i;
        if (step_i == 0) {
            step_i = 1;
        }
        if (step_i < 0) {
            step_i = -step_i;
        }
        value_i = old_i + (step_i * sign);
        if ((item->flags & GMENU_ITEM_WRAP_VALUE) != 0L) {
            if (value_i > item->max_i) {
                value_i = item->min_i;
            }
            if (value_i < item->min_i) {
                value_i = item->max_i;
            }
        } else {
            value_i = gmenu_clamp_int(value_i, item->min_i, item->max_i);
        }
        gmenu_set_item_int_value(item, value_i);
        changed = old_i != value_i;
    } else if (item->type == GMENU_ITEM_FX_SLIDER) {
        old_fx = gmenu_get_item_fx_value(item);
        step_fx = item->step_fx;
        if (step_fx == 0L) {
            step_fx = GMENU_FX_ONE;
        }
        if (step_fx < 0L) {
            step_fx = -step_fx;
        }
        if (sign < 0) {
            value_fx = old_fx - step_fx;
        } else {
            value_fx = old_fx + step_fx;
        }
        if ((item->flags & GMENU_ITEM_WRAP_VALUE) != 0L) {
            if (value_fx > item->max_fx) {
                value_fx = item->min_fx;
            }
            if (value_fx < item->min_fx) {
                value_fx = item->max_fx;
            }
        } else {
            value_fx = gmenu_clamp_fx(value_fx, item->min_fx, item->max_fx);
        }
        gmenu_set_item_fx_value(item, value_fx);
        changed = old_fx != value_fx;
    } else if (item->type == GMENU_ITEM_CHOICE) {
        if (item->choice_count <= 0) {
            return GMENU_ERR_EMPTY;
        }
        old_i = item->choice_index;
        value_i = old_i + sign;
        if ((item->flags & GMENU_ITEM_WRAP_VALUE) != 0L) {
            if (value_i < 0) {
                value_i = item->choice_count - 1;
            }
            if (value_i >= item->choice_count) {
                value_i = 0;
            }
        } else {
            value_i = gmenu_clamp_int(value_i, 0, item->choice_count - 1);
        }
        item->choice_index = value_i;
        choice = gmenu_get_choice_by_index(ctx, item->id, item->choice_index);
        if (choice != (const GMENU_Choice *)0) {
            gmenu_set_item_int_value(item, choice->value);
        }
        changed = old_i != value_i;
    } else {
        return GMENU_ERR_BAD_ID;
    }

    if (changed) {
        item->flags |= GMENU_ITEM_DIRTY;
        gmenu_push_event(ctx, GMENU_EVENT_CHANGE, item->menu_id, item->id);
        return GMENU_OK;
    }

    return GMENU_ERR_BAD_RANGE;
}

static int gmenu_compute_rect_for_slot(const GMENU_Context *ctx, int menu_id, int item_id, int visible_slot, GMENU_Rect *out_rect)
{
    const GMENU_Menu *menu;
    const GMENU_Item *item;
    int col;
    int row;
    int columns;
    int rows;
    int visible_total;
    int radial_index;
    GMENU_FX cx;
    GMENU_FX cy;
    GMENU_FX radius_x;
    GMENU_FX radius_y;

    if (out_rect == (GMENU_Rect *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, menu_id) || !gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }

    menu = &ctx->menus[menu_id];
    item = &ctx->items[item_id];

    if (menu->layout == GMENU_LAYOUT_MANUAL) {
        *out_rect = item->rect;
        return GMENU_OK;
    }

    if (menu->layout == GMENU_LAYOUT_RADIAL) {
        visible_total = gmenu_visible_count(ctx, menu);
        if (visible_total <= 0) {
            visible_total = 1;
        }
        radial_index = (visible_slot * 16) / visible_total;
        if (radial_index < 0) {
            radial_index = 0;
        }
        if (radial_index > 15) {
            radial_index = radial_index % 16;
        }
        cx = menu->rect.x + (menu->rect.w / 2L);
        cy = menu->rect.y + (menu->rect.h / 2L);
        radius_x = (menu->rect.w - menu->item_w) / 2L;
        radius_y = (menu->rect.h - menu->item_h) / 2L;
        if (radius_x < 0L) {
            radius_x = 0L;
        }
        if (radius_y < 0L) {
            radius_y = 0L;
        }
        out_rect->x = cx + ((radius_x * (GMENU_FX)gmenu_radial_cos16[radial_index]) / 256L) - (menu->item_w / 2L);
        out_rect->y = cy + ((radius_y * (GMENU_FX)gmenu_radial_sin16[radial_index]) / 256L) - (menu->item_h / 2L);
        out_rect->w = menu->item_w;
        out_rect->h = menu->item_h;
        return GMENU_OK;
    }

    columns = menu->columns;
    if (columns <= 0) {
        columns = 1;
    }

    col = 0;
    row = 0;

    if (menu->layout == GMENU_LAYOUT_VERTICAL || menu->layout == GMENU_LAYOUT_STACK) {
        row = visible_slot;
        col = 0;
    } else if (menu->layout == GMENU_LAYOUT_HORIZONTAL || menu->layout == GMENU_LAYOUT_TABS) {
        row = 0;
        col = visible_slot;
    } else {
        if ((menu->flags & GMENU_MENU_GRID_COLUMN_MAJOR) != 0L && menu->page_size > 0) {
            rows = menu->page_size / columns;
            if (rows <= 0) {
                rows = 1;
            }
            col = visible_slot / rows;
            row = visible_slot % rows;
        } else {
            col = visible_slot % columns;
            row = visible_slot / columns;
        }
    }

    out_rect->x = menu->rect.x + menu->pad_x + ((menu->item_w + menu->gap_x) * (GMENU_FX)col);
    out_rect->y = menu->rect.y + menu->pad_y + ((menu->item_h + menu->gap_y) * (GMENU_FX)row);
    out_rect->w = menu->item_w;
    out_rect->h = menu->item_h;
    if (menu->layout == GMENU_LAYOUT_STACK && menu->rect.w > (menu->pad_x * 2L)) {
        out_rect->w = menu->rect.w - (menu->pad_x * 2L);
    }
    return GMENU_OK;
}

static int gmenu_compute_item_rect_internal(const GMENU_Context *ctx, int item_id, GMENU_Rect *out_rect)
{
    const GMENU_Menu *menu;
    const GMENU_Item *item;
    int visible_index;
    int slot;

    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }

    item = &ctx->items[item_id];
    if (!gmenu_valid_menu(ctx, item->menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    menu = &ctx->menus[item->menu_id];
    visible_index = gmenu_visible_ordinal_of_item(ctx, menu, item_id);
    if (visible_index < 0) {
        return GMENU_ERR_HIDDEN;
    }
    slot = visible_index;
    if ((menu->flags & GMENU_MENU_SCROLL) != 0L && menu->page_size > 0) {
        slot = visible_index - menu->scroll;
    }
    return gmenu_compute_rect_for_slot(ctx, item->menu_id, item_id, slot, out_rect);
}

static int gmenu_rect_contains(const GMENU_Rect *rect, GMENU_FX x, GMENU_FX y)
{
    if (rect == (const GMENU_Rect *)0) {
        return GMENU_FALSE;
    }
    if (x < rect->x) {
        return GMENU_FALSE;
    }
    if (y < rect->y) {
        return GMENU_FALSE;
    }
    if (x >= rect->x + rect->w) {
        return GMENU_FALSE;
    }
    if (y >= rect->y + rect->h) {
        return GMENU_FALSE;
    }
    return GMENU_TRUE;
}

static long gmenu_item_state_internal(const GMENU_Context *ctx, int item_id)
{
    const GMENU_Item *item;
    const GMENU_Menu *menu;
    long state;
    int value_i;

    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_STATE_HIDDEN;
    }

    item = &ctx->items[item_id];
    state = GMENU_STATE_NORMAL;
    if (gmenu_valid_menu(ctx, item->menu_id)) {
        menu = &ctx->menus[item->menu_id];
        if (menu->selected_item == item_id) {
            state |= GMENU_STATE_SELECTED;
        }
    }
    if (ctx->focused_item == item_id) {
        state |= GMENU_STATE_FOCUSED;
    }
    if (ctx->active_item == item_id) {
        state |= GMENU_STATE_ACTIVE;
    }
    if (ctx->hover_item == item_id) {
        state |= GMENU_STATE_HOVERED;
    }
    if (ctx->pressed_item == item_id) {
        state |= GMENU_STATE_PRESSED;
    }
    if ((item->flags & GMENU_ITEM_DISABLED) != 0L) {
        state |= GMENU_STATE_DISABLED;
    }
    if ((item->flags & GMENU_ITEM_HIDDEN) != 0L) {
        state |= GMENU_STATE_HIDDEN;
    }
    if ((item->flags & GMENU_ITEM_READONLY) != 0L) {
        state |= GMENU_STATE_READONLY;
    }
    if ((item->flags & GMENU_ITEM_DIRTY) != 0L) {
        state |= GMENU_STATE_DIRTY;
    }
    if (item->type == GMENU_ITEM_TOGGLE) {
        value_i = gmenu_get_item_int_value(item);
        if (value_i != 0) {
            state |= GMENU_STATE_CHECKED;
        }
    }
    return state;
}

static void gmenu_fill_draw_item(const GMENU_Context *ctx, const GMENU_Menu *menu, const GMENU_Item *item, int visible_slot, int visible_index, GMENU_DrawItem *out_item)
{
    long draw_flags;
    long state;
    const GMENU_Choice *choice;

    gmenu_zero_memory(out_item, sizeof(GMENU_DrawItem));
    out_item->draw_type = GMENU_DRAW_ITEM;
    out_item->menu_id = menu->id;
    out_item->item_id = item->id;
    out_item->item_type = item->type;
    state = gmenu_item_state_internal(ctx, item->id);
    out_item->state = state;
    out_item->style_id = item->style_id != GMENU_ID_NONE ? item->style_id : menu->style_id;
    out_item->stable_id = item->stable_id;
    out_item->group_id = item->group_id;
    out_item->action_id = item->action_id;
    out_item->target_menu = item->target_menu;
    out_item->custom_type = item->custom_type;
    out_item->order_index = item->order_index;
    out_item->visible_index = visible_index;
    out_item->user_tag = item->user_tag;
    out_item->value_i = gmenu_get_item_int_value(item);
    out_item->min_i = item->min_i;
    out_item->max_i = item->max_i;
    out_item->step_i = item->step_i;
    out_item->value_fx = gmenu_get_item_fx_value(item);
    out_item->min_fx = item->min_fx;
    out_item->max_fx = item->max_fx;
    out_item->step_fx = item->step_fx;
    out_item->choice_index = item->choice_index;
    out_item->choice_count = item->choice_count;
    out_item->choice_value = 0;
    if (item->type == GMENU_ITEM_CHOICE) {
        choice = gmenu_get_choice_by_index(ctx, item->id, item->choice_index);
        if (choice != (const GMENU_Choice *)0) {
            out_item->choice_value = choice->value;
        }
    }

    gmenu_copy_text(out_item->text, GMENU_TEXT_MAX, item->label);
    gmenu_copy_text(out_item->help, GMENU_HELP_MAX, item->help);
    gmenu_make_value_text(ctx, item, out_item->value_text, GMENU_TEXT_MAX);

    draw_flags = 0L;
    if ((state & GMENU_STATE_SELECTED) != 0L) {
        draw_flags |= GMENU_DRAW_SELECTED;
    }
    if ((state & GMENU_STATE_DISABLED) != 0L) {
        draw_flags |= GMENU_DRAW_DISABLED;
    }
    if ((state & GMENU_STATE_HIDDEN) != 0L) {
        draw_flags |= GMENU_DRAW_HIDDEN;
    }
    if ((state & GMENU_STATE_FOCUSED) != 0L) {
        draw_flags |= GMENU_DRAW_FOCUSED;
    }
    if ((state & GMENU_STATE_ACTIVE) != 0L) {
        draw_flags |= GMENU_DRAW_ACTIVE;
    }
    if ((state & GMENU_STATE_HOVERED) != 0L) {
        draw_flags |= GMENU_DRAW_HOVERED;
    }
    if ((state & GMENU_STATE_PRESSED) != 0L) {
        draw_flags |= GMENU_DRAW_PRESSED;
    }
    if ((state & GMENU_STATE_CHECKED) != 0L) {
        draw_flags |= GMENU_DRAW_CHECKED;
    }
    if ((state & GMENU_STATE_DIRTY) != 0L) {
        draw_flags |= GMENU_DRAW_DIRTY;
    }
    if (out_item->value_text[0] != '\0') {
        draw_flags |= GMENU_DRAW_HAS_VALUE;
    }
    if (out_item->help[0] != '\0') {
        draw_flags |= GMENU_DRAW_HAS_HELP;
    }
    out_item->flags = draw_flags;

    gmenu_compute_rect_for_slot(ctx, menu->id, item->id, visible_slot, &out_item->rect);
}

const char *gmenu_version(void)
{
    return "gmenu89 1.1.0-pro";
}

void gmenu_init(GMENU_Context *ctx)
{
    if (ctx == (GMENU_Context *)0) {
        return;
    }
    gmenu_zero_memory(ctx, sizeof(GMENU_Context));
    ctx->current_menu = GMENU_ID_NONE;
    ctx->focused_item = GMENU_ID_NONE;
    ctx->active_item = GMENU_ID_NONE;
    ctx->hover_item = GMENU_ID_NONE;
    ctx->pressed_item = GMENU_ID_NONE;
    ctx->focused_group = GMENU_ID_NONE;
    ctx->last_result = GMENU_OK;
}

void gmenu_reset(GMENU_Context *ctx)
{
    gmenu_init(ctx);
}

void gmenu_begin_frame(GMENU_Context *ctx)
{
    if (ctx == (GMENU_Context *)0) {
        return;
    }
    ctx->frame_active = GMENU_TRUE;
    ctx->frame_index++;
    ctx->pressed_item = GMENU_ID_NONE;
    gmenu_push_event(ctx, GMENU_EVENT_FRAME_BEGIN, ctx->current_menu, GMENU_ID_NONE);
}

void gmenu_end_frame(GMENU_Context *ctx)
{
    if (ctx == (GMENU_Context *)0) {
        return;
    }
    ctx->frame_active = GMENU_FALSE;
    gmenu_push_event(ctx, GMENU_EVENT_FRAME_END, ctx->current_menu, GMENU_ID_NONE);
}

GMENU_FX gmenu_fx_from_int(int n)
{
    return ((GMENU_FX)n) * GMENU_FX_ONE;
}

int gmenu_fx_to_int(GMENU_FX v)
{
    return (int)(v / GMENU_FX_ONE);
}

GMENU_FX gmenu_fx_mul(GMENU_FX a, GMENU_FX b)
{
    return (a * b) / GMENU_FX_ONE;
}

GMENU_FX gmenu_fx_div(GMENU_FX a, GMENU_FX b)
{
    if (b == 0L) {
        return 0L;
    }
    return (a * GMENU_FX_ONE) / b;
}

void gmenu_fx_to_text(GMENU_FX v, char *out_text, int out_size, int decimals)
{
    char int_text[32];
    char frac_text[16];
    long value;
    long whole;
    long frac;
    long scale;
    long frac_scaled;
    int pos;
    int i;
    int negative;

    if (out_text == (char *)0 || out_size <= 0) {
        return;
    }
    out_text[0] = '\0';

    if (decimals < 0) {
        decimals = 0;
    }
    if (decimals > 6) {
        decimals = 6;
    }

    negative = GMENU_FALSE;
    value = v;
    if (value < 0L) {
        negative = GMENU_TRUE;
        value = -value;
    }

    whole = value / GMENU_FX_ONE;
    frac = value % GMENU_FX_ONE;

    scale = 1L;
    i = 0;
    while (i < decimals) {
        scale = scale * 10L;
        i++;
    }

    frac_scaled = 0L;
    if (decimals > 0) {
        frac_scaled = (frac * scale) / GMENU_FX_ONE;
    }

    pos = 0;
    if (negative) {
        gmenu_append_char(out_text, out_size, &pos, '-');
    }
    gmenu_long_to_text(whole, int_text, (int)sizeof(int_text));
    gmenu_append_text(out_text, out_size, &pos, int_text);

    if (decimals > 0) {
        gmenu_append_char(out_text, out_size, &pos, '.');
        gmenu_long_to_text(frac_scaled, frac_text, (int)sizeof(frac_text));
        i = (int)strlen(frac_text);
        while (i < decimals) {
            gmenu_append_char(out_text, out_size, &pos, '0');
            i++;
        }
        gmenu_append_text(out_text, out_size, &pos, frac_text);
    }
}

int gmenu_create_menu(GMENU_Context *ctx, const char *name)
{
    int id;

    id = gmenu_alloc_menu(ctx);
    if (id < 0) {
        if (ctx != (GMENU_Context *)0) {
            ctx->last_result = id;
        }
        return id;
    }

    gmenu_copy_text(ctx->menus[id].name, GMENU_TEXT_MAX, name);
    ctx->last_result = GMENU_OK;
    if (ctx->current_menu == GMENU_ID_NONE) {
        ctx->current_menu = id;
    }
    return id;
}

int gmenu_clear_menu(GMENU_Context *ctx, int menu_id)
{
    GMENU_Menu *menu;
    int cur;
    int next;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }

    cur = menu->first_item;
    while (gmenu_valid_item(ctx, cur)) {
        next = ctx->items[cur].next_item;
        gmenu_delete_item(ctx, cur);
        cur = next;
    }

    menu->first_item = GMENU_ID_NONE;
    menu->last_item = GMENU_ID_NONE;
    menu->item_count = 0;
    menu->selected_item = GMENU_ID_NONE;
    menu->last_selected_item = GMENU_ID_NONE;
    menu->scroll = 0;
    return GMENU_OK;
}

int gmenu_delete_menu(GMENU_Context *ctx, int menu_id)
{
    int i;

    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    gmenu_clear_menu(ctx, menu_id);
    gmenu_zero_memory(&ctx->menus[menu_id], sizeof(GMENU_Menu));

    if (ctx->current_menu == menu_id) {
        ctx->current_menu = GMENU_ID_NONE;
        i = 0;
        while (i < GMENU_MAX_MENUS) {
            if (ctx->menus[i].used) {
                ctx->current_menu = i;
                break;
            }
            i++;
        }
    }

    i = 0;
    while (i < ctx->stack_count) {
        if (ctx->stack[i] == menu_id) {
            ctx->stack[i] = GMENU_ID_NONE;
        }
        i++;
    }

    return GMENU_OK;
}

int gmenu_set_menu_name(GMENU_Context *ctx, int menu_id, const char *name)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    gmenu_copy_text(menu->name, GMENU_TEXT_MAX, name);
    return GMENU_OK;
}

int gmenu_set_menu_layout(GMENU_Context *ctx, int menu_id, int layout)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (layout < GMENU_LAYOUT_MANUAL || layout > GMENU_LAYOUT_RADIAL) {
        return GMENU_ERR_BAD_RANGE;
    }
    menu->layout = layout;
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

int gmenu_set_menu_rect(GMENU_Context *ctx, int menu_id, GMENU_FX x, GMENU_FX y, GMENU_FX w, GMENU_FX h)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->rect.x = x;
    menu->rect.y = y;
    menu->rect.w = w;
    menu->rect.h = h;
    return GMENU_OK;
}

int gmenu_set_menu_cell(GMENU_Context *ctx, int menu_id, GMENU_FX item_w, GMENU_FX item_h, GMENU_FX gap_x, GMENU_FX gap_y)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->item_w = item_w;
    menu->item_h = item_h;
    menu->gap_x = gap_x;
    menu->gap_y = gap_y;
    return GMENU_OK;
}

int gmenu_set_menu_padding(GMENU_Context *ctx, int menu_id, GMENU_FX pad_x, GMENU_FX pad_y)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->pad_x = pad_x;
    menu->pad_y = pad_y;
    return GMENU_OK;
}

int gmenu_set_menu_columns(GMENU_Context *ctx, int menu_id, int columns)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (columns <= 0) {
        columns = 1;
    }
    menu->columns = columns;
    return GMENU_OK;
}

int gmenu_set_menu_page_size(GMENU_Context *ctx, int menu_id, int page_size)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (page_size < 0) {
        page_size = 0;
    }
    menu->page_size = page_size;
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

int gmenu_set_menu_flags(GMENU_Context *ctx, int menu_id, long flags)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->flags = flags;
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

int gmenu_add_menu_flags(GMENU_Context *ctx, int menu_id, long flags)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->flags |= flags;
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

int gmenu_remove_menu_flags(GMENU_Context *ctx, int menu_id, long flags)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->flags &= ~flags;
    gmenu_ensure_scroll(ctx, menu_id);
    return GMENU_OK;
}

int gmenu_set_menu_user_tag(GMENU_Context *ctx, int menu_id, long user_tag)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->user_tag = user_tag;
    return GMENU_OK;
}

int gmenu_set_current(GMENU_Context *ctx, int menu_id)
{
    int old_menu;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    old_menu = ctx->current_menu;
    if (old_menu != GMENU_ID_NONE && old_menu != menu_id) {
        gmenu_push_event(ctx, GMENU_EVENT_MENU_LEAVE, old_menu, GMENU_ID_NONE);
    }
    ctx->current_menu = menu_id;
    gmenu_ensure_selection(ctx, menu_id);
    if (gmenu_valid_menu(ctx, menu_id)) {
        ctx->focused_item = ctx->menus[menu_id].selected_item;
    }
    if (old_menu != menu_id) {
        gmenu_push_event(ctx, GMENU_EVENT_MENU_ENTER, menu_id, GMENU_ID_NONE);
    }
    return GMENU_OK;
}

int gmenu_push_menu(GMENU_Context *ctx, int menu_id)
{
    int old_menu;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    old_menu = ctx->current_menu;
    if (old_menu != GMENU_ID_NONE) {
        if (ctx->stack_count >= GMENU_MAX_STACK) {
            gmenu_push_event(ctx, GMENU_EVENT_STACK_OVERFLOW, old_menu, GMENU_ID_NONE);
            return GMENU_ERR_STACK_FULL;
        }
        ctx->stack[ctx->stack_count] = old_menu;
        ctx->stack_count++;
        ctx->menus[menu_id].parent_menu = old_menu;
        gmenu_push_event(ctx, GMENU_EVENT_MENU_LEAVE, old_menu, GMENU_ID_NONE);
    }

    ctx->current_menu = menu_id;
    gmenu_ensure_selection(ctx, menu_id);
    if (gmenu_valid_menu(ctx, menu_id)) {
        ctx->focused_item = ctx->menus[menu_id].selected_item;
    }
    gmenu_push_event(ctx, GMENU_EVENT_MENU_ENTER, menu_id, GMENU_ID_NONE);
    return GMENU_OK;
}

int gmenu_pop_menu(GMENU_Context *ctx)
{
    int old_menu;
    int new_menu;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (ctx->stack_count <= 0) {
        return GMENU_ERR_STACK_EMPTY;
    }

    old_menu = ctx->current_menu;
    ctx->stack_count--;
    new_menu = ctx->stack[ctx->stack_count];
    ctx->stack[ctx->stack_count] = GMENU_ID_NONE;

    if (!gmenu_valid_menu(ctx, new_menu)) {
        return GMENU_ERR_BAD_ID;
    }

    if (gmenu_valid_menu(ctx, old_menu)) {
        gmenu_push_event(ctx, GMENU_EVENT_MENU_LEAVE, old_menu, GMENU_ID_NONE);
    }
    ctx->current_menu = new_menu;
    gmenu_ensure_selection(ctx, new_menu);
    if (gmenu_valid_menu(ctx, new_menu)) {
        ctx->focused_item = ctx->menus[new_menu].selected_item;
    }
    gmenu_push_event(ctx, GMENU_EVENT_BACK, new_menu, GMENU_ID_NONE);
    gmenu_push_event(ctx, GMENU_EVENT_MENU_ENTER, new_menu, GMENU_ID_NONE);
    return GMENU_OK;
}

int gmenu_current_menu(const GMENU_Context *ctx)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    return ctx->current_menu;
}

int gmenu_add_item(GMENU_Context *ctx, int menu_id, int type, const char *label)
{
    GMENU_Menu *menu;
    GMENU_Item *item;
    int item_id;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }

    item_id = gmenu_alloc_item(ctx);
    if (item_id < 0) {
        return item_id;
    }

    item = &ctx->items[item_id];
    item->menu_id = menu_id;
    item->type = type;
    item->flags = gmenu_default_item_flags(type);
    item->order_index = menu->item_count;
    gmenu_copy_text(item->label, GMENU_TEXT_MAX, label);

    if (menu->last_item == GMENU_ID_NONE) {
        menu->first_item = item_id;
        menu->last_item = item_id;
    } else {
        ctx->items[menu->last_item].next_item = item_id;
        item->prev_item = menu->last_item;
        menu->last_item = item_id;
    }

    menu->item_count++;
    if (menu->selected_item == GMENU_ID_NONE && gmenu_item_selectable_raw(item)) {
        menu->selected_item = item_id;
        menu->last_selected_item = item_id;
    }
    gmenu_ensure_scroll(ctx, menu_id);
    return item_id;
}

int gmenu_add_label(GMENU_Context *ctx, int menu_id, const char *label)
{
    return gmenu_add_item(ctx, menu_id, GMENU_ITEM_LABEL, label);
}

int gmenu_add_separator(GMENU_Context *ctx, int menu_id, const char *label)
{
    return gmenu_add_item(ctx, menu_id, GMENU_ITEM_SEPARATOR, label);
}

int gmenu_add_action(GMENU_Context *ctx, int menu_id, const char *label, int action_id)
{
    int item_id;

    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_ACTION, label);
    if (item_id >= 0) {
        ctx->items[item_id].action_id = action_id;
    }
    return item_id;
}

int gmenu_add_submenu(GMENU_Context *ctx, int menu_id, const char *label, int target_menu)
{
    int item_id;

    if (!gmenu_valid_menu(ctx, target_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_SUBMENU, label);
    if (item_id >= 0) {
        ctx->items[item_id].target_menu = target_menu;
        ctx->menus[target_menu].parent_menu = menu_id;
    }
    return item_id;
}

int gmenu_add_back(GMENU_Context *ctx, int menu_id, const char *label)
{
    return gmenu_add_item(ctx, menu_id, GMENU_ITEM_BACK, label);
}

int gmenu_add_toggle(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int initial_value)
{
    int item_id;
    GMENU_Item *item;

    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_TOGGLE, label);
    if (item_id < 0) {
        return item_id;
    }
    item = &ctx->items[item_id];
    item->min_i = 0;
    item->max_i = 1;
    item->step_i = 1;
    item->bind_i = bind_value;
    if (initial_value != 0) {
        initial_value = 1;
    }
    gmenu_set_item_int_value(item, initial_value);
    return item_id;
}

int gmenu_add_int_slider(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int min_value, int max_value, int step_value, int initial_value)
{
    int item_id;
    GMENU_Item *item;

    if (max_value < min_value) {
        return GMENU_ERR_BAD_RANGE;
    }
    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_INT_SLIDER, label);
    if (item_id < 0) {
        return item_id;
    }
    item = &ctx->items[item_id];
    item->min_i = min_value;
    item->max_i = max_value;
    if (step_value == 0) {
        step_value = 1;
    }
    if (step_value < 0) {
        step_value = -step_value;
    }
    item->step_i = step_value;
    item->bind_i = bind_value;
    gmenu_set_item_int_value(item, gmenu_clamp_int(initial_value, min_value, max_value));
    return item_id;
}

int gmenu_add_fx_slider(GMENU_Context *ctx, int menu_id, const char *label, GMENU_FX *bind_value, GMENU_FX min_value, GMENU_FX max_value, GMENU_FX step_value, GMENU_FX initial_value)
{
    int item_id;
    GMENU_Item *item;

    if (max_value < min_value) {
        return GMENU_ERR_BAD_RANGE;
    }
    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_FX_SLIDER, label);
    if (item_id < 0) {
        return item_id;
    }
    item = &ctx->items[item_id];
    item->min_fx = min_value;
    item->max_fx = max_value;
    if (step_value == 0L) {
        step_value = GMENU_FX_ONE;
    }
    if (step_value < 0L) {
        step_value = -step_value;
    }
    item->step_fx = step_value;
    item->bind_fx = bind_value;
    gmenu_set_item_fx_value(item, gmenu_clamp_fx(initial_value, min_value, max_value));
    return item_id;
}

int gmenu_add_choice(GMENU_Context *ctx, int menu_id, const char *label, int *bind_value, int initial_index)
{
    int item_id;
    GMENU_Item *item;

    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_CHOICE, label);
    if (item_id < 0) {
        return item_id;
    }
    item = &ctx->items[item_id];
    item->bind_i = bind_value;
    item->choice_index = initial_index;
    if (item->choice_index < 0) {
        item->choice_index = 0;
    }
    return item_id;
}

int gmenu_add_custom(GMENU_Context *ctx, int menu_id, const char *label, int custom_type, int action_id)
{
    int item_id;

    item_id = gmenu_add_item(ctx, menu_id, GMENU_ITEM_CUSTOM, label);
    if (item_id >= 0) {
        ctx->items[item_id].custom_type = custom_type;
        ctx->items[item_id].action_id = action_id;
    }
    return item_id;
}

int gmenu_choice_add(GMENU_Context *ctx, int item_id, const char *label, int value)
{
    GMENU_Item *item;
    GMENU_Choice *choice;
    int choice_id;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (item->type != GMENU_ITEM_CHOICE) {
        return GMENU_ERR_BAD_ID;
    }

    choice_id = gmenu_alloc_choice(ctx);
    if (choice_id < 0) {
        return choice_id;
    }

    choice = &ctx->choices[choice_id];
    choice->item_id = item_id;
    choice->value = value;
    gmenu_copy_text(choice->label, GMENU_TEXT_MAX, label);

    if (item->choice_last == GMENU_ID_NONE) {
        item->choice_first = choice_id;
        item->choice_last = choice_id;
    } else {
        ctx->choices[item->choice_last].next_choice = choice_id;
        item->choice_last = choice_id;
    }
    item->choice_count++;

    if (item->choice_index >= item->choice_count) {
        item->choice_index = item->choice_count - 1;
    }
    if (item->choice_index < 0) {
        item->choice_index = 0;
    }
    if (item->choice_count == 1) {
        gmenu_set_item_int_value(item, value);
    } else {
        const GMENU_Choice *selected;
        selected = gmenu_get_choice_by_index(ctx, item_id, item->choice_index);
        if (selected != (const GMENU_Choice *)0) {
            gmenu_set_item_int_value(item, selected->value);
        }
    }

    return choice_id;
}

int gmenu_delete_item(GMENU_Context *ctx, int item_id)
{
    GMENU_Item *item;
    GMENU_Menu *menu;
    int choice_id;
    int next_choice;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu = gmenu_menu_mut(ctx, item->menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }

    if (item->prev_item != GMENU_ID_NONE && gmenu_valid_item(ctx, item->prev_item)) {
        ctx->items[item->prev_item].next_item = item->next_item;
    } else {
        menu->first_item = item->next_item;
    }

    if (item->next_item != GMENU_ID_NONE && gmenu_valid_item(ctx, item->next_item)) {
        ctx->items[item->next_item].prev_item = item->prev_item;
    } else {
        menu->last_item = item->prev_item;
    }

    choice_id = item->choice_first;
    while (gmenu_valid_choice(ctx, choice_id)) {
        next_choice = ctx->choices[choice_id].next_choice;
        gmenu_zero_memory(&ctx->choices[choice_id], sizeof(GMENU_Choice));
        choice_id = next_choice;
    }

    if (menu->selected_item == item_id) {
        menu->selected_item = GMENU_ID_NONE;
    }
    if (menu->last_selected_item == item_id) {
        menu->last_selected_item = GMENU_ID_NONE;
    }
    if (menu->item_count > 0) {
        menu->item_count--;
    }

    gmenu_zero_memory(item, sizeof(GMENU_Item));
    gmenu_ensure_selection(ctx, menu->id);
    return GMENU_OK;
}

int gmenu_set_item_text(GMENU_Context *ctx, int item_id, const char *label)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    gmenu_copy_text(item->label, GMENU_TEXT_MAX, label);
    return GMENU_OK;
}

int gmenu_set_item_help(GMENU_Context *ctx, int item_id, const char *help)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    gmenu_copy_text(item->help, GMENU_HELP_MAX, help);
    return GMENU_OK;
}

int gmenu_set_item_flags(GMENU_Context *ctx, int item_id, long flags)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->flags = flags;
    if (gmenu_valid_menu(ctx, item->menu_id)) {
        gmenu_ensure_selection(ctx, item->menu_id);
    }
    return GMENU_OK;
}

int gmenu_add_item_flags(GMENU_Context *ctx, int item_id, long flags)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->flags |= flags;
    if (gmenu_valid_menu(ctx, item->menu_id)) {
        gmenu_ensure_selection(ctx, item->menu_id);
    }
    return GMENU_OK;
}

int gmenu_remove_item_flags(GMENU_Context *ctx, int item_id, long flags)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->flags &= ~flags;
    if (gmenu_valid_menu(ctx, item->menu_id)) {
        gmenu_ensure_selection(ctx, item->menu_id);
    }
    return GMENU_OK;
}

int gmenu_set_item_rect(GMENU_Context *ctx, int item_id, GMENU_FX x, GMENU_FX y, GMENU_FX w, GMENU_FX h)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->rect.x = x;
    item->rect.y = y;
    item->rect.w = w;
    item->rect.h = h;
    return GMENU_OK;
}

int gmenu_set_item_nav(GMENU_Context *ctx, int item_id, int up_item, int down_item, int left_item, int right_item)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->nav_up = up_item;
    item->nav_down = down_item;
    item->nav_left = left_item;
    item->nav_right = right_item;
    return GMENU_OK;
}

int gmenu_set_item_action(GMENU_Context *ctx, int item_id, int action_id)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->action_id = action_id;
    return GMENU_OK;
}

int gmenu_set_item_target_menu(GMENU_Context *ctx, int item_id, int target_menu)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (target_menu != GMENU_ID_NONE && !gmenu_valid_menu(ctx, target_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    item->target_menu = target_menu;
    return GMENU_OK;
}

int gmenu_set_item_custom_type(GMENU_Context *ctx, int item_id, int custom_type)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->custom_type = custom_type;
    return GMENU_OK;
}

int gmenu_set_item_user_tag(GMENU_Context *ctx, int item_id, long user_tag)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->user_tag = user_tag;
    return GMENU_OK;
}

int gmenu_item_bind_int(GMENU_Context *ctx, int item_id, int *bind_value)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->bind_i = bind_value;
    if (bind_value != (int *)0) {
        item->value_i = *bind_value;
    }
    return GMENU_OK;
}

int gmenu_item_bind_fx(GMENU_Context *ctx, int item_id, GMENU_FX *bind_value)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->bind_fx = bind_value;
    if (bind_value != (GMENU_FX *)0) {
        item->value_fx = *bind_value;
    }
    return GMENU_OK;
}

int gmenu_set_item_int(GMENU_Context *ctx, int item_id, int value)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (item->type == GMENU_ITEM_TOGGLE) {
        value = value == 0 ? 0 : 1;
    }
    if (item->type == GMENU_ITEM_INT_SLIDER) {
        value = gmenu_clamp_int(value, item->min_i, item->max_i);
    }
    gmenu_set_item_int_value(item, value);
    return GMENU_OK;
}

int gmenu_get_item_int(const GMENU_Context *ctx, int item_id, int *out_value)
{
    if (out_value == (int *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }
    *out_value = gmenu_get_item_int_value(&ctx->items[item_id]);
    return GMENU_OK;
}

int gmenu_set_item_fx(GMENU_Context *ctx, int item_id, GMENU_FX value)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (item->type == GMENU_ITEM_FX_SLIDER) {
        value = gmenu_clamp_fx(value, item->min_fx, item->max_fx);
    }
    gmenu_set_item_fx_value(item, value);
    return GMENU_OK;
}

int gmenu_get_item_fx(const GMENU_Context *ctx, int item_id, GMENU_FX *out_value)
{
    if (out_value == (GMENU_FX *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }
    *out_value = gmenu_get_item_fx_value(&ctx->items[item_id]);
    return GMENU_OK;
}

int gmenu_select_item(GMENU_Context *ctx, int menu_id, int item_id)
{
    return gmenu_select_item_with_event(ctx, menu_id, item_id);
}

int gmenu_selected_item(const GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ID_NONE;
    }
    return ctx->menus[menu_id].selected_item;
}

int gmenu_first_item(const GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ID_NONE;
    }
    return ctx->menus[menu_id].first_item;
}

int gmenu_next_item(const GMENU_Context *ctx, int item_id)
{
    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_ID_NONE;
    }
    return ctx->items[item_id].next_item;
}

int gmenu_item_count(const GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return 0;
    }
    return ctx->menus[menu_id].item_count;
}

int gmenu_is_item_selectable(const GMENU_Context *ctx, int item_id)
{
    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_FALSE;
    }
    return gmenu_item_selectable_raw(&ctx->items[item_id]);
}

int gmenu_move(GMENU_Context *ctx, int direction)
{
    GMENU_Menu *menu;
    GMENU_Item *item;
    int r;
    int selected;
    int target;
    int count;
    int ord;
    int delta;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }

    r = gmenu_ensure_selection(ctx, ctx->current_menu);
    if (r != GMENU_OK) {
        return r;
    }

    menu = &ctx->menus[ctx->current_menu];
    selected = menu->selected_item;
    if (!gmenu_valid_item(ctx, selected)) {
        return GMENU_ERR_NO_SELECTION;
    }
    item = &ctx->items[selected];

    if ((menu->flags & GMENU_MENU_VALUE_FIRST) != 0L) {
        if (direction == GMENU_DIR_LEFT || direction == GMENU_DIR_RIGHT) {
            r = gmenu_adjust_item(ctx, item, direction);
            if (r == GMENU_OK) {
                return GMENU_OK;
            }
        }
    }

    target = gmenu_find_nav_target(ctx, item, direction);
    if (target != GMENU_ID_NONE) {
        return gmenu_select_item_with_event(ctx, menu->id, target);
    }

    delta = gmenu_nav_delta_for_layout(menu, direction);
    if (delta == 0) {
        return GMENU_ERR_BAD_RANGE;
    }

    count = gmenu_selectable_count(ctx, menu);
    if (count <= 0) {
        return GMENU_ERR_EMPTY;
    }

    ord = gmenu_selectable_ordinal_of_item(ctx, menu, selected);
    if (ord < 0) {
        return GMENU_ERR_NO_SELECTION;
    }
    ord += delta;

    if ((menu->flags & GMENU_MENU_WRAP_CURSOR) != 0L) {
        while (ord < 0) {
            ord += count;
        }
        while (ord >= count) {
            ord -= count;
        }
    } else {
        if (ord < 0) {
            ord = 0;
        }
        if (ord >= count) {
            ord = count - 1;
        }
    }

    target = gmenu_item_by_selectable_ordinal(ctx, menu, ord);
    if (target == GMENU_ID_NONE) {
        return GMENU_ERR_BAD_ID;
    }
    return gmenu_select_item_with_event(ctx, menu->id, target);
}

int gmenu_up(GMENU_Context *ctx)
{
    return gmenu_move(ctx, GMENU_DIR_UP);
}

int gmenu_down(GMENU_Context *ctx)
{
    return gmenu_move(ctx, GMENU_DIR_DOWN);
}

int gmenu_left(GMENU_Context *ctx)
{
    return gmenu_move(ctx, GMENU_DIR_LEFT);
}

int gmenu_right(GMENU_Context *ctx)
{
    return gmenu_move(ctx, GMENU_DIR_RIGHT);
}

int gmenu_home(GMENU_Context *ctx)
{
    GMENU_Menu *menu;
    int target;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    menu = &ctx->menus[ctx->current_menu];
    target = gmenu_first_selectable_item(ctx, menu);
    if (target == GMENU_ID_NONE) {
        return GMENU_ERR_EMPTY;
    }
    return gmenu_select_item_with_event(ctx, menu->id, target);
}

int gmenu_end(GMENU_Context *ctx)
{
    GMENU_Menu *menu;
    int target;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    menu = &ctx->menus[ctx->current_menu];
    target = gmenu_last_selectable_item(ctx, menu);
    if (target == GMENU_ID_NONE) {
        return GMENU_ERR_EMPTY;
    }
    return gmenu_select_item_with_event(ctx, menu->id, target);
}

int gmenu_page_up(GMENU_Context *ctx)
{
    GMENU_Menu *menu;
    int count;
    int ord;
    int step;
    int target;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    menu = &ctx->menus[ctx->current_menu];
    if (gmenu_ensure_selection(ctx, menu->id) != GMENU_OK) {
        return GMENU_ERR_EMPTY;
    }
    count = gmenu_selectable_count(ctx, menu);
    ord = gmenu_selectable_ordinal_of_item(ctx, menu, menu->selected_item);
    step = menu->page_size;
    if (step <= 0) {
        step = menu->columns;
    }
    if (step <= 0) {
        step = 1;
    }
    ord -= step;
    if (ord < 0) {
        ord = 0;
    }
    if (ord >= count) {
        ord = count - 1;
    }
    target = gmenu_item_by_selectable_ordinal(ctx, menu, ord);
    return gmenu_select_item_with_event(ctx, menu->id, target);
}

int gmenu_page_down(GMENU_Context *ctx)
{
    GMENU_Menu *menu;
    int count;
    int ord;
    int step;
    int target;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }
    menu = &ctx->menus[ctx->current_menu];
    if (gmenu_ensure_selection(ctx, menu->id) != GMENU_OK) {
        return GMENU_ERR_EMPTY;
    }
    count = gmenu_selectable_count(ctx, menu);
    ord = gmenu_selectable_ordinal_of_item(ctx, menu, menu->selected_item);
    step = menu->page_size;
    if (step <= 0) {
        step = menu->columns;
    }
    if (step <= 0) {
        step = 1;
    }
    ord += step;
    if (ord < 0) {
        ord = 0;
    }
    if (ord >= count) {
        ord = count - 1;
    }
    target = gmenu_item_by_selectable_ordinal(ctx, menu, ord);
    return gmenu_select_item_with_event(ctx, menu->id, target);
}

int gmenu_accept(GMENU_Context *ctx)
{
    GMENU_Menu *menu;
    GMENU_Item *item;
    int r;
    int action_id;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ERR_BAD_ID;
    }

    r = gmenu_ensure_selection(ctx, ctx->current_menu);
    if (r != GMENU_OK) {
        return r;
    }

    menu = &ctx->menus[ctx->current_menu];
    if (!gmenu_valid_item(ctx, menu->selected_item)) {
        return GMENU_ERR_NO_SELECTION;
    }

    item = &ctx->items[menu->selected_item];
    if (!gmenu_item_selectable_raw(item)) {
        return GMENU_ERR_NOT_SELECTABLE;
    }

    action_id = item->action_id;

    if (item->type == GMENU_ITEM_ACTION) {
        gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
        if ((item->flags & GMENU_ITEM_CLOSE_ON_ACCEPT) != 0L) {
            gmenu_pop_menu(ctx);
        }
        return action_id;
    }

    if (item->type == GMENU_ITEM_SUBMENU) {
        gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
        if (gmenu_valid_menu(ctx, item->target_menu)) {
            gmenu_push_menu(ctx, item->target_menu);
        }
        return action_id;
    }

    if (item->type == GMENU_ITEM_BACK) {
        gmenu_push_event(ctx, GMENU_EVENT_BACK, menu->id, item->id);
        if (gmenu_valid_menu(ctx, item->target_menu)) {
            gmenu_set_current(ctx, item->target_menu);
        } else {
            gmenu_pop_menu(ctx);
        }
        return action_id;
    }

    if (item->type == GMENU_ITEM_TOGGLE) {
        r = gmenu_adjust_item(ctx, item, GMENU_DIR_RIGHT);
        if (action_id != 0) {
            gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
        }
        return r == GMENU_OK ? action_id : r;
    }

    if (item->type == GMENU_ITEM_CHOICE) {
        r = gmenu_adjust_item(ctx, item, GMENU_DIR_RIGHT);
        if (action_id != 0) {
            gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
        }
        return r == GMENU_OK ? action_id : r;
    }

    if (item->type == GMENU_ITEM_INT_SLIDER || item->type == GMENU_ITEM_FX_SLIDER) {
        if (action_id != 0) {
            gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
            return action_id;
        }
        return GMENU_OK;
    }

    if (item->type == GMENU_ITEM_CUSTOM) {
        gmenu_push_event(ctx, GMENU_EVENT_CUSTOM_ACCEPT, menu->id, item->id);
        if (action_id != 0) {
            gmenu_push_event(ctx, GMENU_EVENT_ACTION, menu->id, item->id);
        }
        return action_id;
    }

    return GMENU_ERR_NOT_SELECTABLE;
}

int gmenu_cancel(GMENU_Context *ctx)
{
    int menu_id;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    menu_id = ctx->current_menu;
    if (ctx->stack_count > 0) {
        return gmenu_pop_menu(ctx);
    }
    gmenu_push_event(ctx, GMENU_EVENT_CANCEL, menu_id, GMENU_ID_NONE);
    return GMENU_OK;
}

int gmenu_handle(GMENU_Context *ctx, int input)
{
    if (input == GMENU_INPUT_UP) {
        return gmenu_up(ctx);
    }
    if (input == GMENU_INPUT_DOWN) {
        return gmenu_down(ctx);
    }
    if (input == GMENU_INPUT_LEFT) {
        return gmenu_left(ctx);
    }
    if (input == GMENU_INPUT_RIGHT) {
        return gmenu_right(ctx);
    }
    if (input == GMENU_INPUT_ACCEPT) {
        return gmenu_accept(ctx);
    }
    if (input == GMENU_INPUT_CANCEL) {
        return gmenu_cancel(ctx);
    }
    if (input == GMENU_INPUT_HOME) {
        return gmenu_home(ctx);
    }
    if (input == GMENU_INPUT_END) {
        return gmenu_end(ctx);
    }
    if (input == GMENU_INPUT_PAGE_UP) {
        return gmenu_page_up(ctx);
    }
    if (input == GMENU_INPUT_PAGE_DOWN) {
        return gmenu_page_down(ctx);
    }
    return GMENU_OK;
}

int gmenu_tick(GMENU_Context *ctx, GMENU_FX dt)
{
    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    ctx->tick_count += dt;
    return GMENU_OK;
}

void gmenu_flush_events(GMENU_Context *ctx)
{
    if (ctx == (GMENU_Context *)0) {
        return;
    }
    ctx->event_head = 0;
    ctx->event_tail = 0;
    ctx->event_count = 0;
}

int gmenu_poll_event(GMENU_Context *ctx, GMENU_Event *out_event)
{
    if (ctx == (GMENU_Context *)0 || out_event == (GMENU_Event *)0) {
        return GMENU_ERR_NULL;
    }
    if (ctx->event_count <= 0) {
        return GMENU_FALSE;
    }

    *out_event = ctx->events[ctx->event_head];
    ctx->event_head++;
    if (ctx->event_head >= GMENU_MAX_EVENTS) {
        ctx->event_head = 0;
    }
    ctx->event_count--;
    return GMENU_TRUE;
}

int gmenu_get_item_rect(const GMENU_Context *ctx, int item_id, GMENU_Rect *out_rect)
{
    if (out_rect == (GMENU_Rect *)0) {
        return GMENU_ERR_NULL;
    }
    return gmenu_compute_item_rect_internal(ctx, item_id, out_rect);
}

int gmenu_build_draw_list_for_menu(const GMENU_Context *ctx, int menu_id, GMENU_DrawItem *out_items, int max_items)
{
    const GMENU_Menu *menu;
    const GMENU_Item *item;
    int count;
    int cur;
    int visible_index;
    int slot;
    int should_emit;

    if (ctx == (const GMENU_Context *)0 || out_items == (GMENU_DrawItem *)0) {
        return GMENU_ERR_NULL;
    }
    if (max_items <= 0) {
        return 0;
    }
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }

    menu = &ctx->menus[menu_id];
    count = 0;

    gmenu_zero_memory(&out_items[count], sizeof(GMENU_DrawItem));
    out_items[count].draw_type = GMENU_DRAW_MENU;
    out_items[count].menu_id = menu_id;
    out_items[count].item_id = GMENU_ID_NONE;
    out_items[count].item_type = GMENU_ITEM_NONE;
    out_items[count].flags = 0L;
    out_items[count].state = GMENU_STATE_NORMAL;
    out_items[count].style_id = menu->style_id;
    out_items[count].stable_id = menu->stable_id;
    out_items[count].group_id = GMENU_ID_NONE;
    out_items[count].rect = menu->rect;
    out_items[count].order_index = 0;
    out_items[count].visible_index = 0;
    out_items[count].user_tag = menu->user_tag;
    gmenu_copy_text(out_items[count].text, GMENU_TEXT_MAX, menu->name);
    count++;

    cur = menu->first_item;
    visible_index = 0;
    while (gmenu_valid_item(ctx, cur) && count < max_items) {
        item = &ctx->items[cur];
        if ((item->flags & GMENU_ITEM_HIDDEN) == 0L) {
            should_emit = GMENU_TRUE;
            if ((menu->flags & GMENU_MENU_SCROLL) != 0L && menu->page_size > 0) {
                if (visible_index < menu->scroll || visible_index >= menu->scroll + menu->page_size) {
                    should_emit = GMENU_FALSE;
                }
            }
            if (should_emit) {
                slot = visible_index;
                if ((menu->flags & GMENU_MENU_SCROLL) != 0L && menu->page_size > 0) {
                    slot = visible_index - menu->scroll;
                }
                gmenu_fill_draw_item(ctx, menu, item, slot, visible_index, &out_items[count]);
                count++;
            }
            visible_index++;
        }
        cur = item->next_item;
    }

    return count;
}

int gmenu_build_draw_list(const GMENU_Context *ctx, GMENU_DrawItem *out_items, int max_items)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    return gmenu_build_draw_list_for_menu(ctx, ctx->current_menu, out_items, max_items);
}

static void gmenu_draw_cmd_from_item(GMENU_DrawCmd *cmd, const GMENU_DrawItem *item, int cmd_type)
{
    if (cmd == (GMENU_DrawCmd *)0 || item == (const GMENU_DrawItem *)0) {
        return;
    }
    gmenu_zero_memory(cmd, sizeof(GMENU_DrawCmd));
    cmd->type = cmd_type;
    cmd->menu_id = item->menu_id;
    cmd->item_id = item->item_id;
    cmd->item_type = item->item_type;
    cmd->action_id = item->action_id;
    cmd->target_menu = item->target_menu;
    cmd->custom_type = item->custom_type;
    cmd->style_id = item->style_id;
    cmd->stable_id = item->stable_id;
    cmd->group_id = item->group_id;
    cmd->flags = item->flags;
    cmd->state = item->state;
    cmd->rect = item->rect;
    cmd->clip = item->rect;
    gmenu_copy_text(cmd->text, GMENU_TEXT_MAX, item->text);
    gmenu_copy_text(cmd->value_text, GMENU_TEXT_MAX, item->value_text);
    cmd->value_i = item->value_i;
    cmd->min_i = item->min_i;
    cmd->max_i = item->max_i;
    cmd->step_i = item->step_i;
    cmd->value_fx = item->value_fx;
    cmd->min_fx = item->min_fx;
    cmd->max_fx = item->max_fx;
    cmd->step_fx = item->step_fx;
    cmd->choice_index = item->choice_index;
    cmd->choice_count = item->choice_count;
    cmd->choice_value = item->choice_value;
    cmd->user_tag = item->user_tag;
}

static int gmenu_emit_draw_cmd(GMENU_DrawCmd *out_cmds, int max_cmds, int count, const GMENU_DrawItem *item, int cmd_type)
{
    if (count >= max_cmds) {
        return count;
    }
    gmenu_draw_cmd_from_item(&out_cmds[count], item, cmd_type);
    return count + 1;
}

int gmenu_build_draw_cmds_for_menu(const GMENU_Context *ctx, int menu_id, GMENU_DrawCmd *out_cmds, int max_cmds)
{
    GMENU_DrawItem draw_items[GMENU_MAX_ITEMS + 1];
    int draw_count;
    int i;
    int count;
    const GMENU_DrawItem *item;

    if (ctx == (const GMENU_Context *)0 || out_cmds == (GMENU_DrawCmd *)0) {
        return GMENU_ERR_NULL;
    }
    if (max_cmds <= 0) {
        return 0;
    }

    draw_count = gmenu_build_draw_list_for_menu(ctx, menu_id, draw_items, GMENU_MAX_ITEMS + 1);
    if (draw_count < 0) {
        return draw_count;
    }

    count = 0;
    i = 0;
    while (i < draw_count && count < max_cmds) {
        item = &draw_items[i];
        if (item->draw_type == GMENU_DRAW_MENU) {
            count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_PANEL);
        } else if (item->draw_type == GMENU_DRAW_ITEM) {
            if (item->item_type == GMENU_ITEM_SEPARATOR) {
                count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_SEPARATOR);
                if (item->text[0] != '\0') {
                    count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_TEXT);
                }
            } else {
                count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_RECT);
                if ((item->state & GMENU_STATE_SELECTED) != 0L) {
                    count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_CURSOR);
                }
                count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_TEXT);
                if (item->value_text[0] != '\0') {
                    count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_VALUE_TEXT);
                }
                if (item->item_type == GMENU_ITEM_TOGGLE) {
                    count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_CHECK);
                }
                if (item->item_type == GMENU_ITEM_INT_SLIDER || item->item_type == GMENU_ITEM_FX_SLIDER) {
                    count = gmenu_emit_draw_cmd(out_cmds, max_cmds, count, item, GMENU_DRAW_CMD_SLIDER);
                }
            }
        }
        i++;
    }

    return count;
}

int gmenu_build_draw_cmds(const GMENU_Context *ctx, GMENU_DrawCmd *out_cmds, int max_cmds)
{
    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    return gmenu_build_draw_cmds_for_menu(ctx, ctx->current_menu, out_cmds, max_cmds);
}

int gmenu_pick_item(const GMENU_Context *ctx, GMENU_FX x, GMENU_FX y)
{
    const GMENU_Menu *menu;
    const GMENU_Item *item;
    GMENU_Rect rect;
    int cur;
    int visible_index;
    int slot;
    int visible_on_page;

    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    if (!gmenu_valid_menu(ctx, ctx->current_menu)) {
        return GMENU_ID_NONE;
    }

    menu = &ctx->menus[ctx->current_menu];
    cur = menu->first_item;
    visible_index = 0;
    while (gmenu_valid_item(ctx, cur)) {
        item = &ctx->items[cur];
        if ((item->flags & GMENU_ITEM_HIDDEN) == 0L) {
            visible_on_page = GMENU_TRUE;
            if ((menu->flags & GMENU_MENU_SCROLL) != 0L && menu->page_size > 0) {
                if (visible_index < menu->scroll || visible_index >= menu->scroll + menu->page_size) {
                    visible_on_page = GMENU_FALSE;
                }
            }
            if (visible_on_page) {
                slot = visible_index;
                if ((menu->flags & GMENU_MENU_SCROLL) != 0L && menu->page_size > 0) {
                    slot = visible_index - menu->scroll;
                }
                if (gmenu_compute_rect_for_slot(ctx, menu->id, cur, slot, &rect) == GMENU_OK) {
                    if (gmenu_rect_contains(&rect, x, y) && gmenu_item_selectable_raw(item)) {
                        return cur;
                    }
                }
            }
            visible_index++;
        }
        cur = item->next_item;
    }

    return GMENU_ID_NONE;
}

int gmenu_pointer_move(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y)
{
    int item_id;
    int old_hover;
    int r;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    ctx->pointer_x = x;
    ctx->pointer_y = y;
    old_hover = ctx->hover_item;
    item_id = gmenu_pick_item(ctx, x, y);
    ctx->hover_item = item_id;

    if (old_hover != item_id) {
        gmenu_push_event(ctx, GMENU_EVENT_HOVER_CHANGED, ctx->current_menu, item_id);
    }

    if (item_id == GMENU_ID_NONE) {
        return GMENU_OK;
    }

    r = gmenu_select_item_with_event(ctx, ctx->current_menu, item_id);
    if (r == GMENU_OK) {
        gmenu_push_event(ctx, GMENU_EVENT_NAVIGATE, ctx->current_menu, item_id);
    }
    return r;
}

int gmenu_pointer_press(GMENU_Context *ctx, int button)
{
    int item_id;

    (void)button;
    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    item_id = gmenu_pick_item(ctx, ctx->pointer_x, ctx->pointer_y);
    ctx->pointer_down = GMENU_TRUE;
    ctx->pressed_item = item_id;
    ctx->active_item = item_id;

    if (item_id != GMENU_ID_NONE) {
        gmenu_select_item_with_event(ctx, ctx->current_menu, item_id);
        gmenu_push_event(ctx, GMENU_EVENT_PRESS, ctx->current_menu, item_id);
        gmenu_push_event(ctx, GMENU_EVENT_ACTIVE_CHANGED, ctx->current_menu, item_id);
    }
    return item_id == GMENU_ID_NONE ? GMENU_ERR_BAD_ID : GMENU_OK;
}

int gmenu_pointer_release(GMENU_Context *ctx, int button)
{
    int item_id;
    int pressed;
    int r;

    (void)button;
    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    pressed = ctx->pressed_item;
    item_id = gmenu_pick_item(ctx, ctx->pointer_x, ctx->pointer_y);
    ctx->pointer_down = GMENU_FALSE;
    ctx->pressed_item = GMENU_ID_NONE;
    ctx->active_item = GMENU_ID_NONE;

    if (item_id != GMENU_ID_NONE) {
        gmenu_push_event(ctx, GMENU_EVENT_RELEASE, ctx->current_menu, item_id);
    }

    if (item_id != GMENU_ID_NONE && item_id == pressed) {
        r = gmenu_select_item_with_event(ctx, ctx->current_menu, item_id);
        if (r != GMENU_OK) {
            return r;
        }
        return gmenu_accept(ctx);
    }

    return item_id == GMENU_ID_NONE ? GMENU_ERR_BAD_ID : GMENU_OK;
}

int gmenu_pointer_accept(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y)
{
    int item_id;
    int r;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }

    r = gmenu_pointer_move(ctx, x, y);
    if (r != GMENU_OK) {
        return r;
    }

    item_id = gmenu_pick_item(ctx, x, y);
    if (item_id == GMENU_ID_NONE) {
        return GMENU_ERR_BAD_ID;
    }
    return gmenu_accept(ctx);
}

int gmenu_input_action(GMENU_Context *ctx, int action)
{
    if (action == GMENU_INPUT_TAB_NEXT) {
        return gmenu_group_next(ctx);
    }
    if (action == GMENU_INPUT_TAB_PREV) {
        return gmenu_group_prev(ctx);
    }
    if (action == GMENU_INPUT_POINTER_ACCEPT) {
        if (ctx == (GMENU_Context *)0) {
            return GMENU_ERR_NULL;
        }
        return gmenu_pointer_accept(ctx, ctx->pointer_x, ctx->pointer_y);
    }
    return gmenu_handle(ctx, action);
}

int gmenu_input_pointer_move(GMENU_Context *ctx, GMENU_FX x, GMENU_FX y)
{
    return gmenu_pointer_move(ctx, x, y);
}

int gmenu_input_pointer_press(GMENU_Context *ctx, int button)
{
    return gmenu_pointer_press(ctx, button);
}

int gmenu_input_pointer_release(GMENU_Context *ctx, int button)
{
    return gmenu_pointer_release(ctx, button);
}

int gmenu_set_menu_style(GMENU_Context *ctx, int menu_id, int style_id)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (style_id != GMENU_ID_NONE && !gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    menu->style_id = style_id;
    gmenu_push_event(ctx, GMENU_EVENT_STYLE_CHANGED, menu_id, GMENU_ID_NONE);
    return GMENU_OK;
}

int gmenu_set_menu_box(GMENU_Context *ctx, int menu_id, GMENU_Box box)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->rect.x = box.x;
    menu->rect.y = box.y;
    menu->rect.w = box.w;
    menu->rect.h = box.h;
    menu->pad_x = box.pad_l;
    menu->pad_y = box.pad_t;
    menu->gap_x = box.gap_x;
    menu->gap_y = box.gap_y;
    return GMENU_OK;
}

int gmenu_set_menu_stable_id(GMENU_Context *ctx, int menu_id, int stable_id)
{
    GMENU_Menu *menu;

    menu = gmenu_menu_mut(ctx, menu_id);
    if (menu == (GMENU_Menu *)0) {
        return GMENU_ERR_BAD_ID;
    }
    menu->stable_id = stable_id;
    return GMENU_OK;
}

int gmenu_find_menu_by_stable_id(const GMENU_Context *ctx, int stable_id)
{
    int i;

    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    i = 0;
    while (i < GMENU_MAX_MENUS) {
        if (ctx->menus[i].used && ctx->menus[i].stable_id == stable_id) {
            return i;
        }
        i++;
    }
    return GMENU_ID_NONE;
}

int gmenu_set_item_style(GMENU_Context *ctx, int item_id, int style_id)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    if (style_id != GMENU_ID_NONE && !gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    item->style_id = style_id;
    gmenu_push_event(ctx, GMENU_EVENT_STYLE_CHANGED, item->menu_id, item_id);
    return GMENU_OK;
}

int gmenu_set_item_stable_id(GMENU_Context *ctx, int item_id, int stable_id)
{
    GMENU_Item *item;

    item = gmenu_item_mut(ctx, item_id);
    if (item == (GMENU_Item *)0) {
        return GMENU_ERR_BAD_ID;
    }
    item->stable_id = stable_id;
    return GMENU_OK;
}

int gmenu_find_item_by_stable_id(const GMENU_Context *ctx, int menu_id, int stable_id)
{
    int i;

    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    i = 0;
    while (i < GMENU_MAX_ITEMS) {
        if (ctx->items[i].used && ctx->items[i].stable_id == stable_id) {
            if (menu_id == GMENU_ID_NONE || ctx->items[i].menu_id == menu_id) {
                return i;
            }
        }
        i++;
    }
    return GMENU_ID_NONE;
}

long gmenu_item_state(const GMENU_Context *ctx, int item_id)
{
    return gmenu_item_state_internal(ctx, item_id);
}

int gmenu_style_create(GMENU_Context *ctx)
{
    return gmenu_alloc_style(ctx);
}

int gmenu_style_set_box(GMENU_Context *ctx, int style_id, GMENU_Box box)
{
    GMENU_Style *style;

    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    style = &ctx->styles[style_id];
    style->margin_l = box.margin_l;
    style->margin_t = box.margin_t;
    style->margin_r = box.margin_r;
    style->margin_b = box.margin_b;
    style->pad_l = box.pad_l;
    style->pad_t = box.pad_t;
    style->pad_r = box.pad_r;
    style->pad_b = box.pad_b;
    style->gap_x = box.gap_x;
    style->gap_y = box.gap_y;
    return GMENU_OK;
}

int gmenu_style_set_align(GMENU_Context *ctx, int style_id, int align_x, int align_y)
{
    GMENU_Style *style;

    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    style = &ctx->styles[style_id];
    style->align_x = align_x;
    style->align_y = align_y;
    return GMENU_OK;
}

int gmenu_style_set_colors(GMENU_Context *ctx, int style_id, int bg, int text, int value, int border, int accent)
{
    GMENU_Style *style;

    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    style = &ctx->styles[style_id];
    style->color_bg_id = bg;
    style->color_text_id = text;
    style->color_value_id = value;
    style->color_border_id = border;
    style->color_accent_id = accent;
    return GMENU_OK;
}

int gmenu_style_set_font(GMENU_Context *ctx, int style_id, int font_id)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->styles[style_id].font_id = font_id;
    return GMENU_OK;
}

int gmenu_style_set_icon(GMENU_Context *ctx, int style_id, int icon_id)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->styles[style_id].icon_id = icon_id;
    return GMENU_OK;
}

int gmenu_style_set_flags(GMENU_Context *ctx, int style_id, long flags)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->styles[style_id].flags = flags;
    return GMENU_OK;
}

int gmenu_style_set_user_tag(GMENU_Context *ctx, int style_id, long user_tag)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->styles[style_id].user_tag = user_tag;
    return GMENU_OK;
}

int gmenu_style_set_stable_id(GMENU_Context *ctx, int style_id, int stable_id)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->styles[style_id].stable_id = stable_id;
    return GMENU_OK;
}

int gmenu_find_style_by_stable_id(const GMENU_Context *ctx, int stable_id)
{
    int i;

    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    i = 0;
    while (i < GMENU_MAX_STYLES) {
        if (ctx->styles[i].used && ctx->styles[i].stable_id == stable_id) {
            return i;
        }
        i++;
    }
    return GMENU_ID_NONE;
}

const GMENU_Style *gmenu_get_style(const GMENU_Context *ctx, int style_id)
{
    if (!gmenu_valid_style(ctx, style_id)) {
        return (const GMENU_Style *)0;
    }
    return &ctx->styles[style_id];
}

int gmenu_group_create(GMENU_Context *ctx, int menu_id)
{
    int group_id;

    if (!gmenu_valid_menu(ctx, menu_id)) {
        return GMENU_ERR_BAD_ID;
    }
    group_id = gmenu_alloc_group(ctx);
    if (group_id < 0) {
        return group_id;
    }
    ctx->groups[group_id].menu_id = menu_id;
    return group_id;
}

int gmenu_group_add_item(GMENU_Context *ctx, int group_id, int item_id)
{
    GMENU_Group *group;
    GMENU_GroupLink *link;
    int link_id;
    int cur;

    if (!gmenu_valid_group(ctx, group_id) || !gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_BAD_ID;
    }
    group = &ctx->groups[group_id];
    if (ctx->items[item_id].menu_id != group->menu_id) {
        return GMENU_ERR_BAD_ID;
    }

    cur = group->first_link;
    while (gmenu_valid_group_link(ctx, cur)) {
        if (ctx->group_links[cur].item_id == item_id) {
            ctx->items[item_id].group_id = group_id;
            return GMENU_OK;
        }
        cur = ctx->group_links[cur].next_link;
    }

    link_id = gmenu_alloc_group_link(ctx);
    if (link_id < 0) {
        return link_id;
    }
    link = &ctx->group_links[link_id];
    link->group_id = group_id;
    link->item_id = item_id;

    if (group->last_link == GMENU_ID_NONE) {
        group->first_link = link_id;
        group->last_link = link_id;
    } else {
        ctx->group_links[group->last_link].next_link = link_id;
        link->prev_link = group->last_link;
        group->last_link = link_id;
    }
    group->item_count++;
    if (group->focused_item == GMENU_ID_NONE) {
        group->focused_item = item_id;
    }
    ctx->items[item_id].group_id = group_id;
    return GMENU_OK;
}

int gmenu_group_focus(GMENU_Context *ctx, int group_id)
{
    GMENU_Group *group;
    int item_id;
    int r;

    if (!gmenu_valid_group(ctx, group_id)) {
        return GMENU_ERR_BAD_ID;
    }
    group = &ctx->groups[group_id];
    item_id = group->focused_item;
    if (!gmenu_valid_item(ctx, item_id)) {
        if (gmenu_valid_group_link(ctx, group->first_link)) {
            item_id = ctx->group_links[group->first_link].item_id;
        }
    }
    if (!gmenu_valid_item(ctx, item_id)) {
        return GMENU_ERR_EMPTY;
    }
    ctx->focused_group = group_id;
    group->focused_item = item_id;
    r = gmenu_set_current(ctx, group->menu_id);
    if (r != GMENU_OK) {
        return r;
    }
    r = gmenu_select_item_with_event(ctx, group->menu_id, item_id);
    gmenu_push_event(ctx, GMENU_EVENT_GROUP_FOCUS, group->menu_id, item_id);
    return r;
}

int gmenu_group_next(GMENU_Context *ctx)
{
    int start;
    int i;
    int group_id;
    int menu_id;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    menu_id = ctx->current_menu;
    start = ctx->focused_group;
    if (start < 0 || start >= GMENU_MAX_GROUPS) {
        start = -1;
    }
    i = 1;
    while (i <= GMENU_MAX_GROUPS) {
        group_id = (start + i) % GMENU_MAX_GROUPS;
        if (ctx->groups[group_id].used && ctx->groups[group_id].menu_id == menu_id) {
            return gmenu_group_focus(ctx, group_id);
        }
        i++;
    }
    return GMENU_ERR_EMPTY;
}

int gmenu_group_prev(GMENU_Context *ctx)
{
    int start;
    int i;
    int group_id;
    int menu_id;

    if (ctx == (GMENU_Context *)0) {
        return GMENU_ERR_NULL;
    }
    menu_id = ctx->current_menu;
    start = ctx->focused_group;
    if (start < 0 || start >= GMENU_MAX_GROUPS) {
        start = 0;
    }
    i = 1;
    while (i <= GMENU_MAX_GROUPS) {
        group_id = start - i;
        while (group_id < 0) {
            group_id += GMENU_MAX_GROUPS;
        }
        if (ctx->groups[group_id].used && ctx->groups[group_id].menu_id == menu_id) {
            return gmenu_group_focus(ctx, group_id);
        }
        i++;
    }
    return GMENU_ERR_EMPTY;
}

int gmenu_group_set_user_tag(GMENU_Context *ctx, int group_id, long user_tag)
{
    if (!gmenu_valid_group(ctx, group_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->groups[group_id].user_tag = user_tag;
    return GMENU_OK;
}

int gmenu_group_set_stable_id(GMENU_Context *ctx, int group_id, int stable_id)
{
    if (!gmenu_valid_group(ctx, group_id)) {
        return GMENU_ERR_BAD_ID;
    }
    ctx->groups[group_id].stable_id = stable_id;
    return GMENU_OK;
}

int gmenu_find_group_by_stable_id(const GMENU_Context *ctx, int stable_id)
{
    int i;

    if (ctx == (const GMENU_Context *)0) {
        return GMENU_ID_NONE;
    }
    i = 0;
    while (i < GMENU_MAX_GROUPS) {
        if (ctx->groups[i].used && ctx->groups[i].stable_id == stable_id) {
            return i;
        }
        i++;
    }
    return GMENU_ID_NONE;
}

int gmenu_group_focused_item(const GMENU_Context *ctx, int group_id)
{
    if (!gmenu_valid_group(ctx, group_id)) {
        return GMENU_ID_NONE;
    }
    return ctx->groups[group_id].focused_item;
}

int gmenu_group_count_items(const GMENU_Context *ctx, int group_id)
{
    if (!gmenu_valid_group(ctx, group_id)) {
        return 0;
    }
    return ctx->groups[group_id].item_count;
}

const GMENU_Group *gmenu_get_group(const GMENU_Context *ctx, int group_id)
{
    if (!gmenu_valid_group(ctx, group_id)) {
        return (const GMENU_Group *)0;
    }
    return &ctx->groups[group_id];
}

static int gmenu_count_menus(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_MENUS) {
        if (ctx->menus[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_count_items_used(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_ITEMS) {
        if (ctx->items[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_count_choices_used(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_CHOICES) {
        if (ctx->choices[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_count_styles_used(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_STYLES) {
        if (ctx->styles[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_count_groups_used(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_GROUPS) {
        if (ctx->groups[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_count_group_links_used(const GMENU_Context *ctx)
{
    int i;
    int count;

    count = 0;
    i = 0;
    while (i < GMENU_MAX_GROUP_LINKS) {
        if (ctx->group_links[i].used) {
            count++;
        }
        i++;
    }
    return count;
}

static int gmenu_validation_fail(GMENU_ValidationReport *out_report, int err, int menu_id, int item_id, int choice_id, int group_id, int style_id, const char *message)
{
    if (out_report != (GMENU_ValidationReport *)0) {
        gmenu_zero_memory(out_report, sizeof(GMENU_ValidationReport));
        out_report->ok = GMENU_FALSE;
        out_report->first_error = err;
        out_report->menu_id = menu_id;
        out_report->item_id = item_id;
        out_report->choice_id = choice_id;
        out_report->group_id = group_id;
        out_report->style_id = style_id;
        gmenu_copy_text(out_report->message, GMENU_HELP_MAX, message);
    }
    return err;
}

int gmenu_validate_report(const GMENU_Context *ctx, GMENU_ValidationReport *out_report)
{
    int i;
    int cur;
    int seen;
    const GMENU_Menu *menu;
    const GMENU_Item *item;
    const GMENU_Choice *choice;
    const GMENU_Group *group;
    const GMENU_GroupLink *link;

    if (ctx == (const GMENU_Context *)0) {
        return gmenu_validation_fail(out_report, GMENU_ERR_NULL, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "null context");
    }

    i = 0;
    while (i < GMENU_MAX_MENUS) {
        if (ctx->menus[i].used) {
            menu = &ctx->menus[i];
            if (menu->style_id != GMENU_ID_NONE && !gmenu_valid_style(ctx, menu->style_id)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, i, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, menu->style_id, "menu style id is invalid");
            }
            if (menu->selected_item != GMENU_ID_NONE) {
                if (!gmenu_valid_item(ctx, menu->selected_item)) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, i, menu->selected_item, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "menu selected item is invalid");
                }
                if (ctx->items[menu->selected_item].menu_id != i) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, i, menu->selected_item, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "selected item belongs to another menu");
                }
            }
            cur = menu->first_item;
            seen = 0;
            while (cur != GMENU_ID_NONE) {
                if (!gmenu_valid_item(ctx, cur)) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, i, cur, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "menu item chain has invalid item");
                }
                item = &ctx->items[cur];
                if (item->menu_id != i) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, i, cur, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "menu item chain crosses menu boundary");
                }
                cur = item->next_item;
                seen++;
                if (seen > GMENU_MAX_ITEMS) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_RANGE, i, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "menu item chain loop detected");
                }
            }
        }
        i++;
    }

    i = 0;
    while (i < GMENU_MAX_ITEMS) {
        if (ctx->items[i].used) {
            item = &ctx->items[i];
            if (!gmenu_valid_menu(ctx, item->menu_id)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "item menu id is invalid");
            }
            if (item->style_id != GMENU_ID_NONE && !gmenu_valid_style(ctx, item->style_id)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, GMENU_ID_NONE, GMENU_ID_NONE, item->style_id, "item style id is invalid");
            }
            if (item->group_id != GMENU_ID_NONE && !gmenu_valid_group(ctx, item->group_id)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, GMENU_ID_NONE, item->group_id, GMENU_ID_NONE, "item group id is invalid");
            }
            if (item->type == GMENU_ITEM_SUBMENU && item->target_menu != GMENU_ID_NONE && !gmenu_valid_menu(ctx, item->target_menu)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "submenu target menu is invalid");
            }
            cur = item->choice_first;
            seen = 0;
            while (cur != GMENU_ID_NONE) {
                if (!gmenu_valid_choice(ctx, cur)) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, cur, GMENU_ID_NONE, GMENU_ID_NONE, "choice chain has invalid choice");
                }
                choice = &ctx->choices[cur];
                if (choice->item_id != i) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, item->menu_id, i, cur, GMENU_ID_NONE, GMENU_ID_NONE, "choice belongs to another item");
                }
                cur = choice->next_choice;
                seen++;
                if (seen > GMENU_MAX_CHOICES) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_RANGE, item->menu_id, i, GMENU_ID_NONE, GMENU_ID_NONE, GMENU_ID_NONE, "choice chain loop detected");
                }
            }
        }
        i++;
    }

    i = 0;
    while (i < GMENU_MAX_GROUPS) {
        if (ctx->groups[i].used) {
            group = &ctx->groups[i];
            if (!gmenu_valid_menu(ctx, group->menu_id)) {
                return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, group->menu_id, GMENU_ID_NONE, GMENU_ID_NONE, i, GMENU_ID_NONE, "group menu id is invalid");
            }
            cur = group->first_link;
            seen = 0;
            while (cur != GMENU_ID_NONE) {
                if (!gmenu_valid_group_link(ctx, cur)) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, group->menu_id, GMENU_ID_NONE, GMENU_ID_NONE, i, GMENU_ID_NONE, "group link is invalid");
                }
                link = &ctx->group_links[cur];
                if (link->group_id != i || !gmenu_valid_item(ctx, link->item_id)) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_ID, group->menu_id, link->item_id, GMENU_ID_NONE, i, GMENU_ID_NONE, "group link target is invalid");
                }
                cur = link->next_link;
                seen++;
                if (seen > GMENU_MAX_GROUP_LINKS) {
                    return gmenu_validation_fail(out_report, GMENU_ERR_BAD_RANGE, group->menu_id, GMENU_ID_NONE, GMENU_ID_NONE, i, GMENU_ID_NONE, "group link loop detected");
                }
            }
        }
        i++;
    }

    if (out_report != (GMENU_ValidationReport *)0) {
        gmenu_zero_memory(out_report, sizeof(GMENU_ValidationReport));
        out_report->ok = GMENU_TRUE;
        out_report->first_error = GMENU_OK;
        out_report->menu_id = GMENU_ID_NONE;
        out_report->item_id = GMENU_ID_NONE;
        out_report->choice_id = GMENU_ID_NONE;
        out_report->group_id = GMENU_ID_NONE;
        out_report->style_id = GMENU_ID_NONE;
        gmenu_copy_text(out_report->message, GMENU_HELP_MAX, "ok");
    }
    return GMENU_OK;
}

int gmenu_validate(const GMENU_Context *ctx)
{
    return gmenu_validate_report(ctx, (GMENU_ValidationReport *)0);
}

void gmenu_debug_snapshot(const GMENU_Context *ctx, GMENU_DebugSnapshot *out_snapshot)
{
    int selected;

    if (out_snapshot == (GMENU_DebugSnapshot *)0) {
        return;
    }
    gmenu_zero_memory(out_snapshot, sizeof(GMENU_DebugSnapshot));
    if (ctx == (const GMENU_Context *)0) {
        out_snapshot->current_menu = GMENU_ID_NONE;
        out_snapshot->selected_item = GMENU_ID_NONE;
        out_snapshot->focused_item = GMENU_ID_NONE;
        out_snapshot->active_item = GMENU_ID_NONE;
        out_snapshot->hover_item = GMENU_ID_NONE;
        out_snapshot->pressed_item = GMENU_ID_NONE;
        out_snapshot->focused_group = GMENU_ID_NONE;
        out_snapshot->last_result = GMENU_ERR_NULL;
        return;
    }

    out_snapshot->current_menu = ctx->current_menu;
    selected = GMENU_ID_NONE;
    if (gmenu_valid_menu(ctx, ctx->current_menu)) {
        selected = ctx->menus[ctx->current_menu].selected_item;
        gmenu_copy_text(out_snapshot->current_menu_name, GMENU_TEXT_MAX, ctx->menus[ctx->current_menu].name);
    }
    out_snapshot->selected_item = selected;
    if (gmenu_valid_item(ctx, selected)) {
        gmenu_copy_text(out_snapshot->selected_item_label, GMENU_TEXT_MAX, ctx->items[selected].label);
    }
    out_snapshot->focused_item = ctx->focused_item;
    out_snapshot->active_item = ctx->active_item;
    out_snapshot->hover_item = ctx->hover_item;
    out_snapshot->pressed_item = ctx->pressed_item;
    out_snapshot->focused_group = ctx->focused_group;
    out_snapshot->stack_count = ctx->stack_count;
    out_snapshot->event_count = ctx->event_count;
    out_snapshot->menu_count = gmenu_count_menus(ctx);
    out_snapshot->item_count = gmenu_count_items_used(ctx);
    out_snapshot->choice_count = gmenu_count_choices_used(ctx);
    out_snapshot->style_count = gmenu_count_styles_used(ctx);
    out_snapshot->group_count = gmenu_count_groups_used(ctx);
    out_snapshot->group_link_count = gmenu_count_group_links_used(ctx);
    out_snapshot->last_result = ctx->last_result;
    out_snapshot->tick_count = ctx->tick_count;
    out_snapshot->frame_index = ctx->frame_index;
}

const GMENU_Menu *gmenu_get_menu(const GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return (const GMENU_Menu *)0;
    }
    return &ctx->menus[menu_id];
}

const GMENU_Item *gmenu_get_item(const GMENU_Context *ctx, int item_id)
{
    if (!gmenu_valid_item(ctx, item_id)) {
        return (const GMENU_Item *)0;
    }
    return &ctx->items[item_id];
}

const GMENU_Choice *gmenu_get_choice_by_index(const GMENU_Context *ctx, int item_id, int choice_index)
{
    const GMENU_Item *item;
    int cur;
    int index;

    if (!gmenu_valid_item(ctx, item_id)) {
        return (const GMENU_Choice *)0;
    }
    item = &ctx->items[item_id];
    if (item->type != GMENU_ITEM_CHOICE) {
        return (const GMENU_Choice *)0;
    }
    if (choice_index < 0) {
        return (const GMENU_Choice *)0;
    }

    index = 0;
    cur = item->choice_first;
    while (gmenu_valid_choice(ctx, cur)) {
        if (index == choice_index) {
            return &ctx->choices[cur];
        }
        index++;
        cur = ctx->choices[cur].next_choice;
    }

    return (const GMENU_Choice *)0;
}

const char *gmenu_item_label(const GMENU_Context *ctx, int item_id)
{
    if (!gmenu_valid_item(ctx, item_id)) {
        return "";
    }
    return ctx->items[item_id].label;
}

const char *gmenu_menu_name(const GMENU_Context *ctx, int menu_id)
{
    if (!gmenu_valid_menu(ctx, menu_id)) {
        return "";
    }
    return ctx->menus[menu_id].name;
}
