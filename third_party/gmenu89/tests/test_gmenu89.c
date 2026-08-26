#include "../src/gmenu89.h"
#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { printf("FAIL: %s line %d\n", #expr, __LINE__); return 1; } } while (0)

static void zero_box(GMENU_Box *box)
{
    box->x = 0L;
    box->y = 0L;
    box->w = 0L;
    box->h = 0L;
    box->margin_l = 0L;
    box->margin_t = 0L;
    box->margin_r = 0L;
    box->margin_b = 0L;
    box->pad_l = 0L;
    box->pad_t = 0L;
    box->pad_r = 0L;
    box->pad_b = 0L;
    box->gap_x = 0L;
    box->gap_y = 0L;
}

int main(void)
{
    GMENU_Context ctx;
    GMENU_Event ev;
    GMENU_DrawItem draw[64];
    GMENU_DrawCmd cmds[128];
    GMENU_DebugSnapshot snap;
    GMENU_ValidationReport report;
    GMENU_Box box;
    GMENU_Rect rect;
    int main_menu;
    int options_menu;
    int action_item;
    int submenu_item;
    int back_item;
    int slider_item;
    int choice_item;
    int style_menu;
    int style_item;
    int group_values;
    int group_nav;
    int volume;
    int mode;
    int r;
    int changed;
    int draw_count;
    int cmd_count;
    long state;

    volume = 50;
    mode = 0;
    gmenu_init(&ctx);

    CHECK(gmenu_version()[0] != '\0');

    main_menu = gmenu_create_menu(&ctx, "main");
    options_menu = gmenu_create_menu(&ctx, "options");
    CHECK(main_menu >= 0);
    CHECK(options_menu >= 0);

    CHECK(gmenu_set_menu_stable_id(&ctx, main_menu, 1000) == GMENU_OK);
    CHECK(gmenu_find_menu_by_stable_id(&ctx, 1000) == main_menu);

    style_menu = gmenu_style_create(&ctx);
    style_item = gmenu_style_create(&ctx);
    CHECK(style_menu >= 0);
    CHECK(style_item >= 0);
    zero_box(&box);
    box.x = gmenu_fx_from_int(10);
    box.y = gmenu_fx_from_int(20);
    box.w = gmenu_fx_from_int(240);
    box.h = gmenu_fx_from_int(160);
    box.pad_l = gmenu_fx_from_int(4);
    box.pad_t = gmenu_fx_from_int(5);
    box.gap_x = gmenu_fx_from_int(3);
    box.gap_y = gmenu_fx_from_int(2);
    CHECK(gmenu_style_set_box(&ctx, style_menu, box) == GMENU_OK);
    CHECK(gmenu_style_set_colors(&ctx, style_menu, 1, 2, 3, 4, 5) == GMENU_OK);
    CHECK(gmenu_style_set_stable_id(&ctx, style_menu, 700) == GMENU_OK);
    CHECK(gmenu_find_style_by_stable_id(&ctx, 700) == style_menu);
    CHECK(gmenu_set_menu_style(&ctx, options_menu, style_menu) == GMENU_OK);
    CHECK(gmenu_set_menu_box(&ctx, options_menu, box) == GMENU_OK);

    action_item = gmenu_add_action(&ctx, main_menu, "start", 10);
    submenu_item = gmenu_add_submenu(&ctx, main_menu, "options", options_menu);
    CHECK(action_item >= 0);
    CHECK(submenu_item >= 0);
    CHECK(gmenu_set_item_stable_id(&ctx, submenu_item, 2000) == GMENU_OK);
    CHECK(gmenu_find_item_by_stable_id(&ctx, main_menu, 2000) == submenu_item);
    CHECK(gmenu_set_item_style(&ctx, submenu_item, style_item) == GMENU_OK);

    slider_item = gmenu_add_int_slider(&ctx, options_menu, "volume", &volume, 0, 100, 10, volume);
    choice_item = gmenu_add_choice(&ctx, options_menu, "mode", &mode, 0);
    gmenu_choice_add(&ctx, choice_item, "a", 7);
    gmenu_choice_add(&ctx, choice_item, "b", 8);
    back_item = gmenu_add_back(&ctx, options_menu, "back");
    CHECK(slider_item >= 0);
    CHECK(choice_item >= 0);
    CHECK(back_item >= 0);

    group_values = gmenu_group_create(&ctx, options_menu);
    group_nav = gmenu_group_create(&ctx, options_menu);
    CHECK(group_values >= 0);
    CHECK(group_nav >= 0);
    CHECK(gmenu_group_add_item(&ctx, group_values, slider_item) == GMENU_OK);
    CHECK(gmenu_group_add_item(&ctx, group_values, choice_item) == GMENU_OK);
    CHECK(gmenu_group_add_item(&ctx, group_nav, back_item) == GMENU_OK);
    CHECK(gmenu_group_set_stable_id(&ctx, group_nav, 900) == GMENU_OK);
    CHECK(gmenu_find_group_by_stable_id(&ctx, 900) == group_nav);

    CHECK(gmenu_set_current(&ctx, main_menu) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, main_menu) == action_item);
    CHECK(gmenu_down(&ctx) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, main_menu) == submenu_item);
    CHECK(gmenu_accept(&ctx) == 0);
    CHECK(gmenu_current_menu(&ctx) == options_menu);

    CHECK(gmenu_selected_item(&ctx, options_menu) == slider_item);
    CHECK(gmenu_right(&ctx) == GMENU_OK);
    CHECK(volume == 60);
    CHECK(gmenu_down(&ctx) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, options_menu) == choice_item);
    CHECK(gmenu_right(&ctx) == GMENU_OK);
    CHECK(mode == 8);

    CHECK(gmenu_group_focus(&ctx, group_nav) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, options_menu) == back_item);
    CHECK(gmenu_input_action(&ctx, GMENU_INPUT_TAB_PREV) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, options_menu) == choice_item);
    CHECK(gmenu_input_action(&ctx, GMENU_INPUT_TAB_NEXT) == GMENU_OK);
    CHECK(gmenu_selected_item(&ctx, options_menu) == back_item);

    CHECK(gmenu_set_menu_layout(&ctx, options_menu, GMENU_LAYOUT_RADIAL) == GMENU_OK);
    draw_count = gmenu_build_draw_list(&ctx, draw, 64);
    cmd_count = gmenu_build_draw_cmds(&ctx, cmds, 128);
    CHECK(draw_count > 0);
    CHECK(cmd_count > 0);
    CHECK(cmds[0].type == GMENU_DRAW_CMD_PANEL);

    CHECK(gmenu_get_item_rect(&ctx, back_item, &rect) == GMENU_OK);
    CHECK(gmenu_pointer_move(&ctx, rect.x + 1L, rect.y + 1L) == GMENU_OK);
    state = gmenu_item_state(&ctx, back_item);
    CHECK((state & GMENU_STATE_HOVERED) != 0L);
    CHECK(gmenu_pointer_press(&ctx, 0) == GMENU_OK);
    state = gmenu_item_state(&ctx, back_item);
    CHECK((state & GMENU_STATE_PRESSED) != 0L);
    CHECK(gmenu_pointer_release(&ctx, 0) == 0);
    CHECK(gmenu_current_menu(&ctx) == main_menu);

    gmenu_begin_frame(&ctx);
    gmenu_end_frame(&ctx);

    gmenu_debug_snapshot(&ctx, &snap);
    CHECK(snap.current_menu == main_menu);
    CHECK(snap.menu_count >= 2);
    CHECK(snap.item_count >= 5);
    CHECK(snap.style_count >= 2);
    CHECK(snap.group_count >= 2);

    CHECK(gmenu_validate_report(&ctx, &report) == GMENU_OK);
    CHECK(report.ok == GMENU_TRUE);
    CHECK(gmenu_validate(&ctx) == GMENU_OK);

    changed = 0;
    while (gmenu_poll_event(&ctx, &ev) == GMENU_TRUE) {
        if (ev.type == GMENU_EVENT_CHANGE) {
            changed++;
        }
    }
    CHECK(changed >= 2);

    r = gmenu_fx_to_int(gmenu_fx_div(gmenu_fx_from_int(8), gmenu_fx_from_int(2)));
    CHECK(r == 4);

    printf("PASS\n");
    return 0;
}
