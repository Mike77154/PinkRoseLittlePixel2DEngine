#include "vnrb.h"

#define DEMO_CAPACITY 8u

typedef struct DemoNovelState {
    unsigned long scene;
    unsigned long node;
    unsigned long line;
    unsigned long text;
    unsigned int choice;
    unsigned char flags[16];
} DemoNovelState;

static VNRB_Mark g_marks[DEMO_CAPACITY];
static unsigned char g_snapshots[DEMO_CAPACITY * sizeof(DemoNovelState)];
static VNRB g_history;

static void mark_line(VNRB_Mark *mark, const DemoNovelState *state)
{
    vnrb_zero_mark(mark);
    mark->kind = VNRB_KIND_LINE;
    mark->flags = VNRB_MARK_USER_VISIBLE | VNRB_MARK_SCRIPT_SYNC;
    mark->scene_id = state->scene;
    mark->node_id = state->node;
    mark->line_id = state->line;
    mark->text_id = state->text;
}

static int boot_history(void)
{
    VNRB_Config config;

    config.marks = g_marks;
    config.snapshots = g_snapshots;
    config.capacity = DEMO_CAPACITY;
    config.state_size = (VNRB_ULong)sizeof(DemoNovelState);
    config.snapshot_bytes = (VNRB_ULong)sizeof(g_snapshots);
    config.flags = 0UL;

    return vnrb_init(&g_history, &config);
}

static int commit_line(DemoNovelState *state)
{
    VNRB_Mark mark;

    mark_line(&mark, state);
    return vnrb_commit(&g_history, state, &mark);
}

int main(void)
{
    DemoNovelState state;
    int result;

    result = boot_history();
    if (result != VNRB_OK) {
        return 1;
    }

    state.scene = 1UL;
    state.node = 10UL;
    state.line = 1UL;
    state.text = 100UL;
    state.choice = 0u;
    state.flags[0] = 0u;
    result = commit_line(&state);
    if (result != VNRB_OK) {
        return 2;
    }

    state.line = 2UL;
    state.text = 101UL;
    result = commit_line(&state);
    if (result != VNRB_OK) {
        return 3;
    }

    result = vnrb_step_back(&g_history, &state);
    if (result != VNRB_OK) {
        return 4;
    }
    if (state.line != 1UL) {
        return 5;
    }

    state.line = 99UL;
    state.text = 199UL;
    state.choice = 2u;
    result = commit_line(&state);
    if (result != VNRB_OK) {
        return 6;
    }

    if (vnrb_can_step_forward(&g_history) != 0) {
        return 7;
    }

    return 0;
}
