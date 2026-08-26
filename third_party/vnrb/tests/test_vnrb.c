#include "vnrb.h"

#define TEST_CAPACITY 4u
#define EVENT_CAPACITY 3u
#define CHECK(EXPR, CODE) do { if (!(EXPR)) { return (CODE); } } while (0)

typedef struct DemoState {
    unsigned long scene;
    unsigned long node;
    unsigned long line;
    unsigned int selected_choice;
    unsigned char flags[8];
} DemoState;

static int same_state(const DemoState *a, const DemoState *b)
{
    unsigned int i;

    if (a->scene != b->scene) {
        return 0;
    }
    if (a->node != b->node) {
        return 0;
    }
    if (a->line != b->line) {
        return 0;
    }
    if (a->selected_choice != b->selected_choice) {
        return 0;
    }

    i = 0u;
    while (i < 8u) {
        if (a->flags[i] != b->flags[i]) {
            return 0;
        }
        i++;
    }

    return 1;
}

static void fill_state(DemoState *state, unsigned long line)
{
    unsigned int i;

    state->scene = 10UL;
    state->node = 20UL + line;
    state->line = line;
    state->selected_choice = (unsigned int)(line & 3UL);

    i = 0u;
    while (i < 8u) {
        state->flags[i] = (unsigned char)(line + (unsigned long)i);
        i++;
    }
}

static void fill_mark(VNRB_Mark *mark, unsigned long line)
{
    vnrb_zero_mark(mark);
    mark->kind = VNRB_KIND_LINE;
    mark->flags = VNRB_MARK_USER_VISIBLE | VNRB_MARK_SCRIPT_SYNC;
    mark->frame = line;
    mark->scene_id = 10UL;
    mark->node_id = 20UL + line;
    mark->line_id = line;
    mark->text_id = 1000UL + line;
    mark->actor_id = 7UL;
}

static int test_history(void)
{
    VNRB rb;
    VNRB_Config cfg;
    VNRB_Mark marks[TEST_CAPACITY];
    VNRB_Mark mark;
    VNRB_Mark got;
    VNRB_UInt index;
    unsigned char snapshots[TEST_CAPACITY * sizeof(DemoState)];
    DemoState state;
    DemoState expected;
    VNRB_Result result;

    cfg.marks = marks;
    cfg.snapshots = snapshots;
    cfg.capacity = TEST_CAPACITY;
    cfg.state_size = (VNRB_ULong)sizeof(DemoState);
    cfg.snapshot_bytes = (VNRB_ULong)sizeof(snapshots);
    cfg.flags = 0UL;

    result = vnrb_init(&rb, &cfg);
    CHECK(result == VNRB_OK, 10);

    fill_state(&state, 1UL);
    fill_mark(&mark, 1UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 11);

    fill_state(&state, 2UL);
    fill_mark(&mark, 2UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 12);

    fill_state(&state, 3UL);
    fill_mark(&mark, 3UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 13);
    CHECK(vnrb_count(&rb) == 3u, 14);
    CHECK(vnrb_cursor(&rb) == 2u, 15);

    CHECK(vnrb_step_back(&rb, &state) == VNRB_OK, 16);
    fill_state(&expected, 2UL);
    CHECK(same_state(&state, &expected) != 0, 17);

    CHECK(vnrb_step_forward(&rb, &state) == VNRB_OK, 18);
    fill_state(&expected, 3UL);
    CHECK(same_state(&state, &expected) != 0, 19);

    CHECK(vnrb_step_back(&rb, &state) == VNRB_OK, 20);
    fill_state(&state, 99UL);
    fill_mark(&mark, 99UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 21);
    CHECK(vnrb_count(&rb) == 3u, 22);
    CHECK(vnrb_can_step_forward(&rb) == 0, 23);
    CHECK(vnrb_branch(&rb) == 2UL, 24);

    fill_state(&state, 100UL);
    fill_mark(&mark, 100UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 25);

    fill_state(&state, 101UL);
    fill_mark(&mark, 101UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 26);
    CHECK(vnrb_count(&rb) == TEST_CAPACITY, 27);

    CHECK(vnrb_get_mark(&rb, 0u, &got) == VNRB_OK, 28);
    CHECK(got.line_id == 2UL, 29);

    CHECK(vnrb_find_prev_kind(&rb, VNRB_KIND_LINE, &index, &got) == VNRB_OK, 30);
    CHECK(index == 3u, 31);
    CHECK(got.line_id == 101UL, 32);

    return 0;
}

static int test_fence_and_clear(void)
{
    VNRB rb;
    VNRB_Config cfg;
    VNRB_Mark marks[TEST_CAPACITY];
    VNRB_Mark mark;
    unsigned char snapshots[TEST_CAPACITY * sizeof(DemoState)];
    DemoState state;

    cfg.marks = marks;
    cfg.snapshots = snapshots;
    cfg.capacity = TEST_CAPACITY;
    cfg.state_size = (VNRB_ULong)sizeof(DemoState);
    cfg.snapshot_bytes = (VNRB_ULong)sizeof(snapshots);
    cfg.flags = 0UL;

    CHECK(vnrb_init(&rb, &cfg) == VNRB_OK, 40);

    fill_state(&state, 1UL);
    fill_mark(&mark, 1UL);
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 41);

    fill_state(&state, 2UL);
    fill_mark(&mark, 2UL);
    mark.flags |= VNRB_MARK_FENCE_BEFORE;
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 42);
    CHECK(vnrb_can_step_back(&rb) == 0, 43);
    CHECK(vnrb_step_back(&rb, &state) == VNRB_E_FENCE, 44);

    fill_state(&state, 3UL);
    fill_mark(&mark, 3UL);
    mark.flags |= VNRB_MARK_CLEAR_BEFORE;
    CHECK(vnrb_commit(&rb, &state, &mark) == VNRB_OK, 45);
    CHECK(vnrb_count(&rb) == 1u, 46);
    CHECK(vnrb_cursor(&rb) == 0u, 47);
    CHECK(vnrb_step_back(&rb, &state) == VNRB_E_OLDEST, 48);

    return 0;
}

static int test_event_log(void)
{
    VNRB_Log log;
    VNRB_Log_Config cfg;
    VNRB_Event storage[EVENT_CAPACITY];
    VNRB_Event ev;
    VNRB_Event got;

    cfg.events = storage;
    cfg.capacity = EVENT_CAPACITY;
    CHECK(vnrb_log_init(&log, &cfg) == VNRB_OK, 60);

    ev.sequence = 0UL;
    ev.branch = 1UL;
    ev.frame = 1UL;
    ev.type = VNRB_EVENT_ADVANCE;
    ev.flags = 0UL;
    ev.a = 11UL;
    ev.b = 0UL;
    ev.c = 0UL;
    ev.d = 0UL;
    CHECK(vnrb_log_push(&log, &ev) == VNRB_OK, 61);

    ev.frame = 2UL;
    ev.type = VNRB_EVENT_CHOICE;
    ev.a = 12UL;
    ev.b = 2UL;
    CHECK(vnrb_log_push(&log, &ev) == VNRB_OK, 62);

    ev.frame = 3UL;
    ev.type = VNRB_EVENT_JUMP;
    ev.a = 13UL;
    CHECK(vnrb_log_push(&log, &ev) == VNRB_OK, 63);

    ev.frame = 4UL;
    ev.type = VNRB_EVENT_ADVANCE;
    ev.a = 14UL;
    CHECK(vnrb_log_push(&log, &ev) == VNRB_OK, 64);

    CHECK(vnrb_log_count(&log) == EVENT_CAPACITY, 65);
    CHECK(vnrb_log_get(&log, 0u, &got) == VNRB_OK, 66);
    CHECK(got.sequence == 2UL, 67);
    CHECK(got.type == VNRB_EVENT_CHOICE, 68);

    CHECK(vnrb_log_trim_after(&log, 3UL) == VNRB_OK, 69);
    CHECK(vnrb_log_count(&log) == 2u, 70);
    CHECK(vnrb_log_newest(&log, &got) == VNRB_OK, 71);
    CHECK(got.sequence == 3UL, 72);

    return 0;
}

int main(void)
{
    int result;

    result = test_history();
    if (result != 0) {
        return result;
    }

    result = test_fence_and_clear();
    if (result != 0) {
        return result;
    }

    result = test_event_log();
    if (result != 0) {
        return result;
    }

    return 0;
}
