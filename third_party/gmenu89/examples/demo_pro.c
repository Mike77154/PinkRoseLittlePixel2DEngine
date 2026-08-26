#include "../src/gmenu89.h"
#include <stdio.h>

#define ID_MENU_MAIN     1000
#define ID_MENU_OPTIONS  1001
#define ID_ITEM_START    2000
#define ID_ITEM_OPTIONS  2001
#define ID_ITEM_VOLUME   3000
#define ID_ITEM_BACK     3001
#define ACT_START        10

static void clear_box(GMENU_Box *box)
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
    GMENU_Box box;
    GMENU_DrawCmd cmds[128];
    GMENU_DebugSnapshot snap;
    int main_menu;
    int options_menu;
    int start_item;
    int options_item;
    int volume_item;
    int back_item;
    int style;
    int group;
    int volume;
    int count;
    int i;

    volume = 50;
    gmenu_init(&ctx);

    main_menu = gmenu_create_menu(&ctx, "Main");
    options_menu = gmenu_create_menu(&ctx, "Options");

    gmenu_set_menu_stable_id(&ctx, main_menu, ID_MENU_MAIN);
    gmenu_set_menu_stable_id(&ctx, options_menu, ID_MENU_OPTIONS);

    style = gmenu_style_create(&ctx);
    clear_box(&box);
    box.x = gmenu_fx_from_int(8);
    box.y = gmenu_fx_from_int(8);
    box.w = gmenu_fx_from_int(220);
    box.h = gmenu_fx_from_int(120);
    box.pad_l = gmenu_fx_from_int(4);
    box.pad_t = gmenu_fx_from_int(4);
    box.gap_y = gmenu_fx_from_int(2);
    gmenu_style_set_box(&ctx, style, box);
    gmenu_style_set_colors(&ctx, style, 1, 2, 3, 4, 5);
    gmenu_set_menu_box(&ctx, main_menu, box);
    gmenu_set_menu_style(&ctx, main_menu, style);
    gmenu_set_menu_box(&ctx, options_menu, box);
    gmenu_set_menu_style(&ctx, options_menu, style);

    start_item = gmenu_add_action(&ctx, main_menu, "Start", ACT_START);
    options_item = gmenu_add_submenu(&ctx, main_menu, "Options", options_menu);
    gmenu_set_item_stable_id(&ctx, start_item, ID_ITEM_START);
    gmenu_set_item_stable_id(&ctx, options_item, ID_ITEM_OPTIONS);

    volume_item = gmenu_add_int_slider(&ctx, options_menu, "Volume", &volume, 0, 100, 5, volume);
    back_item = gmenu_add_back(&ctx, options_menu, "Back");
    gmenu_set_item_stable_id(&ctx, volume_item, ID_ITEM_VOLUME);
    gmenu_set_item_stable_id(&ctx, back_item, ID_ITEM_BACK);

    group = gmenu_group_create(&ctx, options_menu);
    gmenu_group_add_item(&ctx, group, volume_item);
    gmenu_group_add_item(&ctx, group, back_item);

    gmenu_set_current(&ctx, main_menu);
    gmenu_down(&ctx);
    gmenu_accept(&ctx);
    gmenu_right(&ctx);

    count = gmenu_build_draw_cmds(&ctx, cmds, 128);
    printf("draw command count: %d\n", count);
    i = 0;
    while (i < count) {
        if (cmds[i].type == GMENU_DRAW_CMD_TEXT || cmds[i].type == GMENU_DRAW_CMD_VALUE_TEXT) {
            printf("cmd %d type %d text '%s' value '%s'\n", i, cmds[i].type, cmds[i].text, cmds[i].value_text);
        }
        i++;
    }

    gmenu_debug_snapshot(&ctx, &snap);
    printf("menu=%s selected=%s volume=%d\n", snap.current_menu_name, snap.selected_item_label, volume);

    return 0;
}
