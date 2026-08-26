#include <stdio.h>
#include "gscreen89.h"

enum DemoActionsTag {
    DEMO_ACT_START = 100,
    DEMO_ACT_OPTIONS = 101,
    DEMO_ACT_QUIT = 102,
    DEMO_ACT_VOLUME = 103
};

static void demo_rect(void *user, int x, int y, int w, int h, GS89_Color color)
{
    (void)user;
    printf("rect  x=%d y=%d w=%d h=%d color=%lu\n", x, y, w, h, color);
}

static void demo_frame(void *user, int x, int y, int w, int h, GS89_Color color)
{
    (void)user;
    printf("frame x=%d y=%d w=%d h=%d color=%lu\n", x, y, w, h, color);
}

static void demo_text(void *user, int x, int y, const char *text, GS89_Color color)
{
    (void)user;
    printf("text  x=%d y=%d color=%lu value='%s'\n", x, y, color, text);
}

static void demo_image(void *user, int image_id, int x, int y, int w, int h)
{
    (void)user;
    printf("image id=%d x=%d y=%d w=%d h=%d\n", image_id, x, y, w, h);
}

static void demo_clip_begin(void *user, int x, int y, int w, int h)
{
    (void)user;
    printf("clip begin x=%d y=%d w=%d h=%d\n", x, y, w, h);
}

static void demo_clip_end(void *user)
{
    (void)user;
    printf("clip end\n");
}

static void print_events(GS89_Context *ui)
{
    GS89_Event ev;
    while (gs89_poll_event(ui, &ev) != 0) {
        printf("event kind=%d screen=%d widget=%d action=%d value=%d\n",
            ev.kind, ev.screen_id, ev.widget_id, ev.action_id, ev.value);
    }
}

int main(void)
{
    GS89_Context ui;
    GS89_Input input;
    GS89_Renderer renderer;
    int screen;
    int root;
    int box;
    int volume;

    gs89_init(&ui, 320, 240);

    screen = gs89_screen_create(&ui, "main_menu", 0, 0);
    root = gs89_screen_root(&ui, screen);

    gs89_panel(&ui, root, 0, 0, 320, 240);
    box = gs89_vbox(&ui, root, 80, 48, 160, 150, 4, 6);

    gs89_label(&ui, box, 0, 0, 0, 20, "BIOHAZARD MENU");
    gs89_button(&ui, box, 0, 0, 0, 24, "Start", DEMO_ACT_START);
    gs89_button(&ui, box, 0, 0, 0, 24, "Options", DEMO_ACT_OPTIONS);
    gs89_button(&ui, box, 0, 0, 0, 24, "Quit", DEMO_ACT_QUIT);
    volume = gs89_bar(&ui, box, 0, 0, 0, 14, 0, 100, 65, DEMO_ACT_VOLUME);
    gs89_widget_set_action(&ui, volume, GS89_ACTION_FOCUS, 900);

    gs89_screen_show(&ui, screen);

    renderer.user = 0;
    renderer.draw_rect = demo_rect;
    renderer.draw_frame = demo_frame;
    renderer.draw_text = demo_text;
    renderer.draw_image = demo_image;
    renderer.clip_begin = demo_clip_begin;
    renderer.clip_end = demo_clip_end;

    printf("--- initial render ---\n");
    gs89_render(&ui, &renderer);
    print_events(&ui);

    gs89_input_clear(&input);
    input.mouse_x = 100;
    input.mouse_y = 84;
    input.mouse_down = 1;
    gs89_update(&ui, &input);

    gs89_input_clear(&input);
    input.mouse_x = 100;
    input.mouse_y = 84;
    input.mouse_down = 0;
    gs89_update(&ui, &input);

    printf("--- after click ---\n");
    print_events(&ui);

    gs89_input_clear(&input);
    input.key_tab = 1;
    gs89_update(&ui, &input);
    gs89_input_clear(&input);
    input.key_right = 1;
    gs89_update(&ui, &input);

    printf("--- after keyboard ---\n");
    print_events(&ui);

    return 0;
}
