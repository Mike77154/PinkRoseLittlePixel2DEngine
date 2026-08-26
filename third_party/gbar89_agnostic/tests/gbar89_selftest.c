#include <stdio.h>
#include <limits.h>
#include "gbar89.h"

static int failures = 0;

static void check_int(const char *name, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", name, got, want);
        failures += 1;
    }
}

static void check_long(const char *name, long got, long want)
{
    if (got != want) {
        printf("FAIL %s got=%ld want=%ld\n", name, got, want);
        failures += 1;
    }
}

static void count_rect(void *user, int x, int y, int w, int h,
                       unsigned long rgba)
{
    int *count;

    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)rgba;
    count = (int *)user;
    *count += 1;
}

static void count_line(void *user, int x1, int y1, int x2, int y2,
                       unsigned long rgba)
{
    int *count;

    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)rgba;
    count = (int *)user;
    *count += 1;
}

static void count_text(void *user, int x, int y, const char *text,
                       unsigned long rgba)
{
    int *count;

    (void)x;
    (void)y;
    (void)text;
    (void)rgba;
    count = (int *)user;
    *count += 1;
}

static int measure_text_6x8(void *user, const char *text, int *w, int *h)
{
    int len;

    (void)user;
    len = 0;
    if (text != 0) {
        while (text[len] != '\0') {
            len += 1;
        }
    }
    if (w != 0) {
        *w = len * 6;
    }
    if (h != 0) {
        *h = 8;
    }
    return 1;
}

static void test_percent(void)
{
    check_long("pct zero", gbar89_percent1000(0, 0, 100), 0);
    check_long("pct half", gbar89_percent1000(50, 0, 100), 500);
    check_long("pct full", gbar89_percent1000(100, 0, 100), 1000);
    check_long("pct clamp low", gbar89_percent1000(1, 10, 20), 0);
    check_long("pct clamp high", gbar89_percent1000(100, 10, 20), 1000);
    check_long("pct huge safe", gbar89_percent1000(LONG_MAX / 2L,
                                                    0L, LONG_MAX), 500);
}

static void test_validate_sanitize(void)
{
    GBar89_Meter m;
    long bits;

    gbar89_init(&m);
    gbar89_set_rect(&m, 0, 0, -10, 0);
    m.min_value = 5;
    m.max_value = 5;
    bits = gbar89_validate_meter(&m);
    if ((bits & GBAR89_VALIDATE_RECT) == 0L) {
        printf("FAIL validate rect bit missing\n");
        failures += 1;
    }
    if ((bits & GBAR89_VALIDATE_RANGE) == 0L) {
        printf("FAIL validate range bit missing\n");
        failures += 1;
    }
    gbar89_sanitize_meter(&m);
    check_int("sanitize width", m.w, 10);
    check_int("sanitize height", m.h, 1);
    check_long("sanitize range", m.max_value, 6);
}

static void test_tick(void)
{
    GBar89_Meter m;

    gbar89_init(&m);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 100);
    gbar89_set_visual_value(&m, 0);
    gbar89_set_speeds(&m, 50, 25, 0);
    gbar89_tick(&m, 1000);
    check_long("visual tick", m.visual_value, 50);
    gbar89_tick(&m, 1000);
    check_long("visual tick full", m.visual_value, 100);
}

static void test_command_buffer(void)
{
    GBar89_CommandBuffer buffer;
    GBar89_RenderOps ops;
    GBar89_RenderOps replay_ops;
    GBar89_Meter m;
    int count;

    gbar89_command_buffer_init(&buffer);
    ops = gbar89_command_buffer_make_ops(&buffer);
    gbar89_init(&m);
    gbar89_set_rect(&m, 0, 0, 100, 10);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 75);
    gbar89_draw(&m, &ops);
    if (buffer.command_count <= 0) {
        printf("FAIL command buffer got no commands\n");
        failures += 1;
    }
    count = 0;
    replay_ops.user = &count;
    replay_ops.draw_rect = count_rect;
    replay_ops.draw_line = count_line;
    replay_ops.draw_sprite = 0;
    replay_ops.draw_triangles = 0;
    replay_ops.push_clip = 0;
    replay_ops.pop_clip = 0;
    replay_ops.draw_text = 0;
    replay_ops.measure_text = 0;
    gbar89_command_buffer_replay(&buffer, &replay_ops);
    if (count <= 0) {
        printf("FAIL command replay count is zero\n");
        failures += 1;
    }
}


static void test_range_label_and_layout(void)
{
    GBar89_Meter m;
    GBar89_Rect r;
    GBar89_CommandBuffer buffer;
    GBar89_RenderOps ops;
    GBar89_RenderOps replay_ops;
    int count;

    gbar89_init(&m);
    gbar89_set_rect(&m, 0, 0, 100, 10);
    m.style.border_size = 0;
    m.style.padding_left = 0;
    m.style.padding_top = 0;
    m.style.padding_right = 0;
    m.style.padding_bottom = 0;
    gbar89_set_range(&m, 0, 100);
    gbar89_set_mode(&m, GBAR89_MODE_RANGE);
    gbar89_set_start_value(&m, 20);
    gbar89_set_start_visual_value(&m, 20);
    gbar89_set_value(&m, 70);
    gbar89_set_visual_value(&m, 70);
    check_int("range fill exists", gbar89_get_fill_rect(&m, &r), 1);
    check_int("range fill x", r.x, 20);
    check_int("range fill w", r.w, 50);

    gbar89_command_buffer_init(&buffer);
    ops = gbar89_command_buffer_make_ops(&buffer);
    gbar89_set_label_mode(&m, GBAR89_LABEL_VALUE_MAX);
    gbar89_set_unit_text(&m, "hp");
    gbar89_draw(&m, &ops);
    if (buffer.text_count <= 0) {
        printf("FAIL label command buffer has no text\n");
        failures += 1;
    }

    count = 0;
    replay_ops.user = &count;
    replay_ops.draw_rect = count_rect;
    replay_ops.draw_line = count_line;
    replay_ops.draw_sprite = 0;
    replay_ops.draw_triangles = 0;
    replay_ops.push_clip = 0;
    replay_ops.pop_clip = 0;
    replay_ops.draw_text = count_text;
    replay_ops.measure_text = measure_text_6x8;
    gbar89_command_buffer_replay(&buffer, &replay_ops);
    if (count <= 0) {
        printf("FAIL label replay count is zero\n");
        failures += 1;
    }
}

static void test_indeterminate_and_task(void)
{
    GBar89_Meter m;
    GBar89_Task task;
    char line[160];

    gbar89_preset_task_progress(&m);
    m.flags |= GBAR89_FLAG_INDETERMINATE;
    gbar89_set_indeterminate(&m, 0L, 250L, 300);
    gbar89_tick(&m, 1000L);
    check_long("indeterminate phase", m.indeterminate_phase, 250L);

    gbar89_task_init(&task, 100L);
    gbar89_task_set_description(&task, "Cook");
    gbar89_task_advance(&task, 25L);
    gbar89_task_tick(&task, 1000L);
    check_long("task percent", gbar89_task_percent1000(&task), 250L);
    check_long("task rate", task.rate_per_second, 25L);
    check_long("task eta", task.eta_ms, 3000L);
    if (gbar89_format_task_ascii(&task, line, (int)sizeof(line), 10) ==
        GBAR89_FORMAT_TRUNCATED) {
        printf("FAIL task ascii unexpectedly truncated\n");
        failures += 1;
    }
    if (line[0] == '\0') {
        printf("FAIL task ascii empty\n");
        failures += 1;
    }
}

int main(void)
{
    test_percent();
    test_validate_sanitize();
    test_tick();
    test_command_buffer();
    test_range_label_and_layout();
    test_indeterminate_and_task();
    if (failures != 0) {
        printf("GBAR89 selftest failed: %d\n", failures);
        return 1;
    }
    printf("GBAR89 selftest passed\n");
    return 0;
}
