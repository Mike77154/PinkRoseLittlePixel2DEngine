#include "gk89_output.h"

void gk89_out_init(gk89_output *out)
{
    int i;
    if (out == 0) {
        return;
    }
    out->head = 0;
    out->count = 0;
    out->overflowed = 0;
    for (i = 0; i < GK89_MAX_EVENTS; ++i) {
        out->events[i].type = GK89_EVENT_NONE;
        out->events[i].self_id = -1;
        out->events[i].other_id = -1;
        out->events[i].x = 0;
        out->events[i].y = 0;
        out->events[i].nx = 0;
        out->events[i].ny = 0;
    }
}

void gk89_out_clear(gk89_output *out)
{
    if (out == 0) {
        return;
    }
    out->head = 0;
    out->count = 0;
    out->overflowed = 0;
}

int gk89_out_emit(gk89_output *out, int type, int self_id, int other_id,
                  gk89_fix x, gk89_fix y, gk89_fix nx, gk89_fix ny)
{
    int tail;
    if (out == 0) {
        return 0;
    }
    if (out->count >= GK89_MAX_EVENTS) {
        out->overflowed = 1;
        return 0;
    }
    tail = (out->head + out->count) % GK89_MAX_EVENTS;
    out->events[tail].type = type;
    out->events[tail].self_id = self_id;
    out->events[tail].other_id = other_id;
    out->events[tail].x = x;
    out->events[tail].y = y;
    out->events[tail].nx = nx;
    out->events[tail].ny = ny;
    out->count++;
    return 1;
}

int gk89_out_poll(gk89_output *out, gk89_event *ev)
{
    if (out == 0 || ev == 0) {
        return 0;
    }
    if (out->count <= 0) {
        return 0;
    }
    *ev = out->events[out->head];
    out->head = (out->head + 1) % GK89_MAX_EVENTS;
    out->count--;
    return 1;
}

int gk89_out_peek(const gk89_output *out, int index, gk89_event *ev)
{
    int pos;
    if (out == 0 || ev == 0) {
        return 0;
    }
    if (index < 0 || index >= out->count) {
        return 0;
    }
    pos = (out->head + index) % GK89_MAX_EVENTS;
    *ev = out->events[pos];
    return 1;
}

int gk89_out_seen(const gk89_output *out, int self_id, int type)
{
    int i;
    int pos;
    if (out == 0) {
        return 0;
    }
    for (i = 0; i < out->count; ++i) {
        pos = (out->head + i) % GK89_MAX_EVENTS;
        if (out->events[pos].type == type && out->events[pos].self_id == self_id) {
            return 1;
        }
    }
    return 0;
}

int gk89_out_seen_with_other(const gk89_output *out, int self_id, int other_id, int type)
{
    int i;
    int pos;
    if (out == 0) {
        return 0;
    }
    for (i = 0; i < out->count; ++i) {
        pos = (out->head + i) % GK89_MAX_EVENTS;
        if (out->events[pos].type == type && out->events[pos].self_id == self_id && out->events[pos].other_id == other_id) {
            return 1;
        }
    }
    return 0;
}

int gk89_out_count(const gk89_output *out)
{
    if (out == 0) {
        return 0;
    }
    return out->count;
}

int gk89_out_overflowed(const gk89_output *out)
{
    if (out == 0) {
        return 0;
    }
    return out->overflowed;
}
