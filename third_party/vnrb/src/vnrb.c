#include "vnrb.h"

static void vnrb_copy_bytes(VNRB_Byte *dst, const VNRB_Byte *src,
                            VNRB_ULong n)
{
    while (n != 0UL) {
        *dst = *src;
        dst++;
        src++;
        n--;
    }
}

static VNRB_ULong vnrb_next_nonzero(VNRB_ULong value)
{
    value++;
    if (value == 0UL) {
        value = 1UL;
    }
    return value;
}

static VNRB_UInt vnrb_advance_slot(VNRB_UInt slot, VNRB_UInt capacity)
{
    slot++;
    if (slot >= capacity) {
        slot = 0u;
    }
    return slot;
}

static VNRB_UInt vnrb_slot_of(const VNRB *rb, VNRB_UInt logical_index)
{
    VNRB_UInt tail_span;

    tail_span = (VNRB_UInt)(rb->capacity - rb->head);
    if (logical_index >= tail_span) {
        return (VNRB_UInt)(logical_index - tail_span);
    }
    return (VNRB_UInt)(rb->head + logical_index);
}

static VNRB_Byte *vnrb_snapshot_ptr(const VNRB *rb, VNRB_UInt physical_slot)
{
    return rb->snapshots + ((VNRB_ULong)physical_slot * rb->state_size);
}

static int vnrb_has_fence_between(const VNRB *rb, VNRB_UInt from_index,
                                  VNRB_UInt to_index)
{
    VNRB_UInt scan;
    VNRB_UInt slot;

    if (from_index <= to_index) {
        return 0;
    }

    scan = from_index + 1u;
    while (scan > to_index + 1u) {
        scan--;
        slot = vnrb_slot_of(rb, scan);
        if ((rb->marks[slot].flags & VNRB_MARK_FENCE_BEFORE) != 0UL) {
            return 1;
        }
    }

    return 0;
}

static VNRB_UInt vnrb_log_slot_of(const VNRB_Log *log,
                                  VNRB_UInt logical_index)
{
    VNRB_UInt tail_span;

    tail_span = (VNRB_UInt)(log->capacity - log->head);
    if (logical_index >= tail_span) {
        return (VNRB_UInt)(logical_index - tail_span);
    }
    return (VNRB_UInt)(log->head + logical_index);
}

VNRB_ULong vnrb_required_snapshot_bytes(VNRB_UInt capacity,
                                        VNRB_ULong state_size)
{
    if (capacity == 0u || state_size == 0UL) {
        return 0UL;
    }

    if (state_size > (VNRB_ULONG_MAX_VALUE / (VNRB_ULong)capacity)) {
        return 0UL;
    }

    return (VNRB_ULong)capacity * state_size;
}

const char *vnrb_result_name(VNRB_Result result)
{
    switch (result) {
    case VNRB_OK:
        return "VNRB_OK";
    case VNRB_E_BAD_ARG:
        return "VNRB_E_BAD_ARG";
    case VNRB_E_BUFFER_SMALL:
        return "VNRB_E_BUFFER_SMALL";
    case VNRB_E_EMPTY:
        return "VNRB_E_EMPTY";
    case VNRB_E_RANGE:
        return "VNRB_E_RANGE";
    case VNRB_E_OLDEST:
        return "VNRB_E_OLDEST";
    case VNRB_E_NEWEST:
        return "VNRB_E_NEWEST";
    case VNRB_E_FENCE:
        return "VNRB_E_FENCE";
    case VNRB_E_OVERFLOW:
        return "VNRB_E_OVERFLOW";
    default:
        break;
    }

    return "VNRB_E_UNKNOWN";
}

void vnrb_zero_mark(VNRB_Mark *mark_out)
{
    if (mark_out == NULL) {
        return;
    }

    mark_out->sequence = 0UL;
    mark_out->branch = 0UL;
    mark_out->frame = 0UL;
    mark_out->scene_id = 0UL;
    mark_out->node_id = 0UL;
    mark_out->line_id = 0UL;
    mark_out->text_id = 0UL;
    mark_out->actor_id = 0UL;
    mark_out->choice_id = 0UL;
    mark_out->choice_index = 0UL;
    mark_out->user0 = 0UL;
    mark_out->user1 = 0UL;
    mark_out->kind = VNRB_KIND_NONE;
    mark_out->flags = 0UL;
}

VNRB_Result vnrb_init(VNRB *rb, const VNRB_Config *config)
{
    VNRB_ULong need;

    if (rb == NULL || config == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (config->marks == NULL || config->snapshots == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (config->capacity == 0u || config->state_size == 0UL) {
        return VNRB_E_BAD_ARG;
    }

    need = vnrb_required_snapshot_bytes(config->capacity, config->state_size);
    if (need == 0UL) {
        return VNRB_E_OVERFLOW;
    }
    if (config->snapshot_bytes < need) {
        return VNRB_E_BUFFER_SMALL;
    }

    rb->marks = config->marks;
    rb->snapshots = (VNRB_Byte *)config->snapshots;
    rb->capacity = config->capacity;
    rb->head = 0u;
    rb->count = 0u;
    rb->cursor = 0u;
    rb->state_size = config->state_size;
    rb->snapshot_bytes = config->snapshot_bytes;
    rb->next_sequence = 1UL;
    rb->branch = 1UL;
    rb->flags = config->flags;

    return VNRB_OK;
}

void vnrb_clear(VNRB *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->head = 0u;
    rb->count = 0u;
    rb->cursor = 0u;
    rb->next_sequence = 1UL;
    rb->branch = 1UL;
}

VNRB_Result vnrb_commit(VNRB *rb, const void *state,
                        const VNRB_Mark *mark)
{
    VNRB_UInt physical_slot;
    VNRB_Mark prepared;
    VNRB_Byte *dst;

    if (rb == NULL || state == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->capacity == 0u || rb->state_size == 0UL) {
        return VNRB_E_BAD_ARG;
    }

    if (rb->count > 0u && rb->cursor < (VNRB_UInt)(rb->count - 1u)) {
        rb->count = (VNRB_UInt)(rb->cursor + 1u);
        rb->branch = vnrb_next_nonzero(rb->branch);
    }

    if (rb->count == rb->capacity) {
        rb->head = vnrb_advance_slot(rb->head, rb->capacity);
        rb->count = (VNRB_UInt)(rb->capacity - 1u);
        rb->cursor = rb->count;
    }

    physical_slot = vnrb_slot_of(rb, rb->count);
    dst = vnrb_snapshot_ptr(rb, physical_slot);
    vnrb_copy_bytes(dst, (const VNRB_Byte *)state, rb->state_size);

    if (mark != NULL) {
        prepared = *mark;
    } else {
        vnrb_zero_mark(&prepared);
    }

    prepared.sequence = rb->next_sequence;
    prepared.branch = rb->branch;
    rb->next_sequence = vnrb_next_nonzero(rb->next_sequence);

    rb->marks[physical_slot] = prepared;
    rb->count++;
    rb->cursor = (VNRB_UInt)(rb->count - 1u);

    if ((prepared.flags & VNRB_MARK_CLEAR_BEFORE) != 0UL) {
        rb->head = physical_slot;
        rb->count = 1u;
        rb->cursor = 0u;
    }

    return VNRB_OK;
}

VNRB_Result vnrb_restore_current(const VNRB *rb, void *state_out)
{
    VNRB_UInt physical_slot;
    const VNRB_Byte *src;

    if (rb == NULL || state_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }

    physical_slot = vnrb_slot_of(rb, rb->cursor);
    src = vnrb_snapshot_ptr(rb, physical_slot);
    vnrb_copy_bytes((VNRB_Byte *)state_out, src, rb->state_size);

    return VNRB_OK;
}

VNRB_Result vnrb_restore_to(VNRB *rb, void *state_out, VNRB_UInt index)
{
    VNRB_Result result;

    if (rb == NULL || state_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (index >= rb->count) {
        return VNRB_E_RANGE;
    }
    if (index < rb->cursor) {
        if (vnrb_has_fence_between(rb, rb->cursor, index) != 0) {
            return VNRB_E_FENCE;
        }
    }

    rb->cursor = index;
    result = vnrb_restore_current(rb, state_out);
    return result;
}

VNRB_Result vnrb_step_back(VNRB *rb, void *state_out)
{
    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (rb->cursor == 0u) {
        return VNRB_E_OLDEST;
    }

    return vnrb_restore_to(rb, state_out, (VNRB_UInt)(rb->cursor - 1u));
}

VNRB_Result vnrb_step_forward(VNRB *rb, void *state_out)
{
    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (rb->cursor >= (VNRB_UInt)(rb->count - 1u)) {
        return VNRB_E_NEWEST;
    }

    return vnrb_restore_to(rb, state_out, (VNRB_UInt)(rb->cursor + 1u));
}

VNRB_Result vnrb_seek_newest(VNRB *rb, void *state_out)
{
    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }

    return vnrb_restore_to(rb, state_out, (VNRB_UInt)(rb->count - 1u));
}

VNRB_Result vnrb_prune_before_cursor(VNRB *rb)
{
    VNRB_UInt new_head;
    VNRB_UInt new_count;

    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (rb->cursor == 0u) {
        return VNRB_OK;
    }

    new_head = vnrb_slot_of(rb, rb->cursor);
    new_count = (VNRB_UInt)(rb->count - rb->cursor);
    rb->head = new_head;
    rb->count = new_count;
    rb->cursor = 0u;

    return VNRB_OK;
}

int vnrb_can_step_back(const VNRB *rb)
{
    VNRB_UInt physical_slot;

    if (rb == NULL) {
        return 0;
    }
    if (rb->count == 0u || rb->cursor == 0u) {
        return 0;
    }

    physical_slot = vnrb_slot_of(rb, rb->cursor);
    if ((rb->marks[physical_slot].flags & VNRB_MARK_FENCE_BEFORE) != 0UL) {
        return 0;
    }

    return 1;
}

int vnrb_can_step_forward(const VNRB *rb)
{
    if (rb == NULL) {
        return 0;
    }
    if (rb->count == 0u) {
        return 0;
    }
    if (rb->cursor >= (VNRB_UInt)(rb->count - 1u)) {
        return 0;
    }
    return 1;
}

VNRB_UInt vnrb_count(const VNRB *rb)
{
    if (rb == NULL) {
        return 0u;
    }
    return rb->count;
}

VNRB_UInt vnrb_capacity(const VNRB *rb)
{
    if (rb == NULL) {
        return 0u;
    }
    return rb->capacity;
}

VNRB_UInt vnrb_cursor(const VNRB *rb)
{
    if (rb == NULL) {
        return 0u;
    }
    return rb->cursor;
}

VNRB_ULong vnrb_branch(const VNRB *rb)
{
    if (rb == NULL) {
        return 0UL;
    }
    return rb->branch;
}

VNRB_ULong vnrb_next_sequence(const VNRB *rb)
{
    if (rb == NULL) {
        return 0UL;
    }
    return rb->next_sequence;
}

VNRB_Result vnrb_get_mark(const VNRB *rb, VNRB_UInt index,
                          VNRB_Mark *mark_out)
{
    VNRB_UInt physical_slot;

    if (rb == NULL || mark_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (index >= rb->count) {
        return VNRB_E_RANGE;
    }

    physical_slot = vnrb_slot_of(rb, index);
    *mark_out = rb->marks[physical_slot];

    return VNRB_OK;
}

VNRB_Result vnrb_current_mark(const VNRB *rb, VNRB_Mark *mark_out)
{
    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    return vnrb_get_mark(rb, rb->cursor, mark_out);
}

VNRB_Result vnrb_newest_mark(const VNRB *rb, VNRB_Mark *mark_out)
{
    if (rb == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }
    return vnrb_get_mark(rb, (VNRB_UInt)(rb->count - 1u), mark_out);
}

VNRB_Result vnrb_find_prev_kind(const VNRB *rb, VNRB_UInt kind,
                                VNRB_UInt *index_out,
                                VNRB_Mark *mark_out)
{
    VNRB_UInt scan;
    VNRB_UInt slot;

    if (rb == NULL || index_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }

    scan = (VNRB_UInt)(rb->cursor + 1u);
    while (scan > 0u) {
        scan--;
        slot = vnrb_slot_of(rb, scan);
        if (rb->marks[slot].kind == kind) {
            *index_out = scan;
            if (mark_out != NULL) {
                *mark_out = rb->marks[slot];
            }
            return VNRB_OK;
        }
    }

    return VNRB_E_RANGE;
}

VNRB_Result vnrb_find_prev_flags(const VNRB *rb,
                                 VNRB_ULong any_flags,
                                 VNRB_ULong all_flags,
                                 VNRB_UInt *index_out,
                                 VNRB_Mark *mark_out)
{
    VNRB_UInt scan;
    VNRB_UInt slot;
    VNRB_ULong flags;
    int any_ok;
    int all_ok;

    if (rb == NULL || index_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (rb->count == 0u) {
        return VNRB_E_EMPTY;
    }

    scan = (VNRB_UInt)(rb->cursor + 1u);
    while (scan > 0u) {
        scan--;
        slot = vnrb_slot_of(rb, scan);
        flags = rb->marks[slot].flags;
        any_ok = (any_flags == 0UL || (flags & any_flags) != 0UL);
        all_ok = ((flags & all_flags) == all_flags);
        if (any_ok != 0 && all_ok != 0) {
            *index_out = scan;
            if (mark_out != NULL) {
                *mark_out = rb->marks[slot];
            }
            return VNRB_OK;
        }
    }

    return VNRB_E_RANGE;
}

VNRB_Result vnrb_log_init(VNRB_Log *log,
                          const VNRB_Log_Config *config)
{
    if (log == NULL || config == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (config->events == NULL || config->capacity == 0u) {
        return VNRB_E_BAD_ARG;
    }

    log->events = config->events;
    log->capacity = config->capacity;
    log->head = 0u;
    log->count = 0u;
    log->next_sequence = 1UL;

    return VNRB_OK;
}

void vnrb_log_clear(VNRB_Log *log)
{
    if (log == NULL) {
        return;
    }

    log->head = 0u;
    log->count = 0u;
    log->next_sequence = 1UL;
}

VNRB_Result vnrb_log_push(VNRB_Log *log, const VNRB_Event *event)
{
    VNRB_UInt physical_slot;
    VNRB_Event prepared;

    if (log == NULL || event == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (log->events == NULL || log->capacity == 0u) {
        return VNRB_E_BAD_ARG;
    }

    if (log->count == log->capacity) {
        log->head = vnrb_advance_slot(log->head, log->capacity);
        log->count = (VNRB_UInt)(log->capacity - 1u);
    }

    physical_slot = vnrb_log_slot_of(log, log->count);
    prepared = *event;
    prepared.sequence = log->next_sequence;
    log->next_sequence = vnrb_next_nonzero(log->next_sequence);
    log->events[physical_slot] = prepared;
    log->count++;

    return VNRB_OK;
}

VNRB_Result vnrb_log_get(const VNRB_Log *log, VNRB_UInt index,
                         VNRB_Event *event_out)
{
    VNRB_UInt physical_slot;

    if (log == NULL || event_out == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (log->count == 0u) {
        return VNRB_E_EMPTY;
    }
    if (index >= log->count) {
        return VNRB_E_RANGE;
    }

    physical_slot = vnrb_log_slot_of(log, index);
    *event_out = log->events[physical_slot];

    return VNRB_OK;
}

VNRB_Result vnrb_log_newest(const VNRB_Log *log, VNRB_Event *event_out)
{
    if (log == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (log->count == 0u) {
        return VNRB_E_EMPTY;
    }
    return vnrb_log_get(log, (VNRB_UInt)(log->count - 1u), event_out);
}

VNRB_Result vnrb_log_trim_after(VNRB_Log *log, VNRB_ULong sequence)
{
    VNRB_UInt scan;
    VNRB_UInt keep_count;
    VNRB_UInt slot;

    if (log == NULL) {
        return VNRB_E_BAD_ARG;
    }
    if (log->count == 0u) {
        return VNRB_OK;
    }

    keep_count = 0u;
    scan = 0u;
    while (scan < log->count) {
        slot = vnrb_log_slot_of(log, scan);
        if (log->events[slot].sequence <= sequence) {
            keep_count = (VNRB_UInt)(scan + 1u);
        }
        scan++;
    }

    log->count = keep_count;
    return VNRB_OK;
}

VNRB_UInt vnrb_log_count(const VNRB_Log *log)
{
    if (log == NULL) {
        return 0u;
    }
    return log->count;
}

VNRB_UInt vnrb_log_capacity(const VNRB_Log *log)
{
    if (log == NULL) {
        return 0u;
    }
    return log->capacity;
}
