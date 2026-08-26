#include <assert.h>
#include "gscreen89.h"

enum TestActionsTag {
    TEST_ACT_CLICK = 10,
    TEST_ACT_BAR = 11
};

int main(void)
{
    GS89_Context ui;
    GS89_Input input;
    GS89_Event ev;
    int screen;
    int root;
    int button;
    int bar;
    int got_click;

    gs89_init(&ui, 320, 240);
    screen = gs89_screen_create(&ui, "test", 0, 0);
    assert(screen > 0);
    root = gs89_screen_root(&ui, screen);
    assert(root > 0);
    button = gs89_button(&ui, root, 10, 10, 80, 24, "OK", TEST_ACT_CLICK);
    assert(button > 0);
    bar = gs89_bar(&ui, root, 10, 50, 100, 10, 0, 100, 50, TEST_ACT_BAR);
    assert(bar > 0);
    assert(gs89_screen_show(&ui, screen) == GS89_OK);

    gs89_events_clear(&ui);
    gs89_input_clear(&input);
    input.mouse_x = 20;
    input.mouse_y = 20;
    input.mouse_down = 1;
    gs89_update(&ui, &input);
    gs89_input_clear(&input);
    input.mouse_x = 20;
    input.mouse_y = 20;
    input.mouse_down = 0;
    gs89_update(&ui, &input);

    got_click = 0;
    while (gs89_poll_event(&ui, &ev) != 0) {
        if (ev.kind == GS89_EVENT_CLICK && ev.action_id == TEST_ACT_CLICK) {
            got_click = 1;
        }
    }
    assert(got_click == 1);

    gs89_input_clear(&input);
    input.mouse_x = 90;
    input.mouse_y = 55;
    input.mouse_down = 1;
    gs89_update(&ui, &input);
    assert(gs89_bar_get_value(&ui, bar) >= 70);

    return 0;
}
