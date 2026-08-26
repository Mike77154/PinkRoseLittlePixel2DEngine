#include "../src/gmenu89.h"
#include <stdio.h>

#define ACT_NEW_GAME 100
#define ACT_LOAD_GAME 101
#define ACT_EXIT 999

static const char *event_name(int type)
{
    if (type == GMENU_EVENT_ACTION) return "ACTION";
    if (type == GMENU_EVENT_CHANGE) return "CHANGE";
    if (type == GMENU_EVENT_MENU_ENTER) return "MENU_ENTER";
    if (type == GMENU_EVENT_MENU_LEAVE) return "MENU_LEAVE";
    if (type == GMENU_EVENT_FOCUS) return "FOCUS";
    if (type == GMENU_EVENT_BACK) return "BACK";
    if (type == GMENU_EVENT_CANCEL) return "CANCEL";
    if (type == GMENU_EVENT_CUSTOM_ACCEPT) return "CUSTOM_ACCEPT";
    if (type == GMENU_EVENT_STACK_OVERFLOW) return "STACK_OVERFLOW";
    return "NONE";
}

static void print_draw_list(GMENU_Context *menu)
{
    GMENU_DrawItem draw[64];
    GMENU_Event ev;
    int count;
    int i;

    count = gmenu_build_draw_list(menu, draw, 64);
    if (count < 0) {
        printf("draw error: %d\n", count);
        return;
    }

    printf("\n==============================\n");
    i = 0;
    while (i < count) {
        if (draw[i].draw_type == GMENU_DRAW_MENU) {
            printf("%s\n", draw[i].text);
            printf("------------------------------\n");
        } else if (draw[i].draw_type == GMENU_DRAW_ITEM) {
            if ((draw[i].flags & GMENU_DRAW_SELECTED) != 0L) {
                printf("> ");
            } else {
                printf("  ");
            }
            if (draw[i].item_type == GMENU_ITEM_SEPARATOR) {
                printf("--- %s ---", draw[i].text);
            } else {
                printf("%s", draw[i].text);
            }
            if ((draw[i].flags & GMENU_DRAW_HAS_VALUE) != 0L) {
                printf(" : %s", draw[i].value_text);
            }
            if ((draw[i].flags & GMENU_DRAW_DISABLED) != 0L) {
                printf(" [disabled]");
            }
            printf("\n");
            if ((draw[i].flags & GMENU_DRAW_SELECTED) != 0L &&
                (draw[i].flags & GMENU_DRAW_HAS_HELP) != 0L) {
                printf("    %s\n", draw[i].help);
            }
        }
        i++;
    }

    printf("------------------------------\n");
    printf("w/s = up/down, a/d = left/right, e = accept, q = cancel/quit\n");

    while (gmenu_poll_event(menu, &ev) == GMENU_TRUE) {
        printf("event: %s menu=%d item=%d action=%d value=%d choice=%d\n",
               event_name(ev.type), ev.menu_id, ev.item_id,
               ev.action_id, ev.value_i, ev.choice_value);
    }
}

int main(void)
{
    GMENU_Context menu;
    int main_menu;
    int options_menu;
    int fullscreen;
    int volume;
    int difficulty;
    GMENU_FX gamma;
    int item;
    int running;
    int c;
    int result;

    fullscreen = 0;
    volume = 60;
    difficulty = 1;
    gamma = gmenu_fx_from_int(1);

    gmenu_init(&menu);

    main_menu = gmenu_create_menu(&menu, "MAIN MENU");
    options_menu = gmenu_create_menu(&menu, "OPTIONS");

    gmenu_set_menu_rect(&menu, main_menu, gmenu_fx_from_int(2), gmenu_fx_from_int(2),
                        gmenu_fx_from_int(180), gmenu_fx_from_int(120));
    gmenu_set_menu_rect(&menu, options_menu, gmenu_fx_from_int(2), gmenu_fx_from_int(2),
                        gmenu_fx_from_int(220), gmenu_fx_from_int(120));
    gmenu_set_menu_page_size(&menu, options_menu, 6);

    item = gmenu_add_action(&menu, main_menu, "New Game", ACT_NEW_GAME);
    gmenu_set_item_help(&menu, item, "Starts a new game. Host decides what this action means.");
    gmenu_add_action(&menu, main_menu, "Load Game", ACT_LOAD_GAME);
    gmenu_add_submenu(&menu, main_menu, "Options", options_menu);
    gmenu_add_action(&menu, main_menu, "Exit", ACT_EXIT);

    gmenu_add_label(&menu, options_menu, "Video");
    gmenu_add_toggle(&menu, options_menu, "Fullscreen", &fullscreen, fullscreen);
    gmenu_add_int_slider(&menu, options_menu, "Volume", &volume, 0, 100, 5, volume);
    gmenu_add_fx_slider(&menu, options_menu, "Gamma", &gamma,
                        gmenu_fx_from_int(0), gmenu_fx_from_int(3),
                        GMENU_FX_ONE / 4L, gamma);
    item = gmenu_add_choice(&menu, options_menu, "Difficulty", &difficulty, difficulty);
    gmenu_choice_add(&menu, item, "Easy", 0);
    gmenu_choice_add(&menu, item, "Normal", 1);
    gmenu_choice_add(&menu, item, "Hard", 2);
    gmenu_add_back(&menu, options_menu, "Back");

    gmenu_set_current(&menu, main_menu);

    running = 1;
    while (running) {
        print_draw_list(&menu);
        c = getchar();
        if (c == EOF) {
            break;
        }
        while (c == '\n' || c == '\r') {
            c = getchar();
            if (c == EOF) {
                break;
            }
        }

        result = GMENU_OK;
        if (c == 'w') result = gmenu_up(&menu);
        else if (c == 's') result = gmenu_down(&menu);
        else if (c == 'a') result = gmenu_left(&menu);
        else if (c == 'd') result = gmenu_right(&menu);
        else if (c == 'e') result = gmenu_accept(&menu);
        else if (c == 'q') {
            if (gmenu_current_menu(&menu) == main_menu) {
                running = 0;
            } else {
                result = gmenu_cancel(&menu);
            }
        }

        if (result == ACT_EXIT) {
            running = 0;
        }
        if (result < 0) {
            printf("gmenu result: %d\n", result);
        }
    }

    printf("bye. fullscreen=%d volume=%d difficulty=%d\n", fullscreen, volume, difficulty);
    return 0;
}
