/*
    gbar89_industrial_features.c

    Console-side demo for the v0.3 industrial features:
      - range/start-value meters
      - symmetrical meters
      - task progress with ETA/rate
      - indeterminate pulse ASCII formatting
*/

#include <stdio.h>
#include "gbar89.h"

static void print_meter(const char *title, GBar89_Meter *m)
{
    char line[180];

    gbar89_format_meter_ascii(m, line, (int)sizeof(line), 28);
    printf("%s\n%s\n\n", title, line);
}

int main(void)
{
    GBar89_Meter m;
    GBar89_Task task;
    char line[180];

    gbar89_preset_progress(&m);
    gbar89_set_label_text(&m, "reload-window");
    gbar89_set_range(&m, 0L, 100L);
    gbar89_set_mode(&m, GBAR89_MODE_RANGE);
    gbar89_set_start_value(&m, 30L);
    gbar89_set_start_visual_value(&m, 30L);
    gbar89_set_value(&m, 70L);
    gbar89_set_visual_value(&m, 70L);
    gbar89_set_label_mode(&m, GBAR89_LABEL_TASK);
    print_meter("Range/start-value meter", &m);

    gbar89_init(&m);
    gbar89_set_label_text(&m, "temperature");
    gbar89_set_range(&m, -100L, 100L);
    gbar89_set_mode(&m, GBAR89_MODE_SYMMETRICAL);
    gbar89_set_symmetry_origin(&m, 0L);
    gbar89_set_value(&m, -35L);
    gbar89_set_visual_value(&m, -35L);
    gbar89_set_label_mode(&m, GBAR89_LABEL_VALUE);
    print_meter("Symmetrical meter", &m);

    gbar89_task_init(&task, 1000L);
    gbar89_task_set_description(&task, "Cooking assets");
    gbar89_task_set_postfix(&task, "stage=mesh");
    gbar89_task_advance(&task, 250L);
    gbar89_task_tick(&task, 1000L);
    gbar89_format_task_ascii(&task, line, (int)sizeof(line), 28);
    printf("Task progress\n%s\n\n", line);

    gbar89_preset_task_progress(&m);
    gbar89_set_label_text(&m, "indexing");
    m.flags |= GBAR89_FLAG_INDETERMINATE;
    gbar89_set_indeterminate(&m, 0L, 350L, 250);
    gbar89_tick(&m, 500L);
    print_meter("Indeterminate pulse", &m);

    return 0;
}
