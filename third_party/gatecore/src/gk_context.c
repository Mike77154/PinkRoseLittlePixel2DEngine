#include "gk_context.h"
#include "gk_common.h"

static void gk_result_init(GK_GateResult *r, const char *gate_name)
{
    if (r == 0) return;
    gk_zero(r, sizeof(*r));
    gk_copy_text(r->gate_name, GK_MAX_NAME, gate_name);
}

static void gk_apply_effect(GK_Context *ctx, GK_Gate *gate, GK_GateResult *result, const GK_Effect *effect)
{
    if (ctx == 0 || gate == 0 || result == 0 || effect == 0) return;
    if (effect->kind == GK_EFF_SET_GATE_STATE) {
        gate->state = effect->gate_state;
    } else if (effect->kind == GK_EFF_SET_FLAG) {
        gk_store_set_flag(&ctx->store, effect->name, (int)effect->value.int_value);
    } else if (effect->kind == GK_EFF_SET_VAR) {
        gk_store_set_var(&ctx->store, effect->name, &effect->value);
    } else if (effect->kind == GK_EFF_QUEUE_EVENT) {
        gk_context_queue_event(ctx, effect->name, gate->name);
    } else if (effect->kind == GK_EFF_SET_PENDING_ROOM) {
        gk_copy_text(ctx->pending_room, GK_MAX_NAME, effect->value.text);
        gk_copy_text(result->pending_room, GK_MAX_NAME, effect->value.text);
        if (ctx->host.on_room_pending != 0) ctx->host.on_room_pending(ctx, effect->value.text, ctx->host.user);
    } else if (effect->kind == GK_EFF_SET_MESSAGE) {
        gk_copy_text(ctx->last_message, GK_MAX_TEXT, effect->value.text);
        gk_copy_text(result->message, GK_MAX_TEXT, effect->value.text);
        if (ctx->host.on_message != 0) ctx->host.on_message(ctx, effect->value.text, ctx->host.user);
    } else if (effect->kind == GK_EFF_SET_SOUND) {
        gk_copy_text(ctx->last_sound, GK_MAX_NAME, effect->value.text);
        gk_copy_text(result->sound, GK_MAX_NAME, effect->value.text);
        if (ctx->host.on_sound != 0) ctx->host.on_sound(ctx, effect->value.text, ctx->host.user);
    } else if (effect->kind == GK_EFF_SET_ANIM) {
        gk_copy_text(ctx->last_anim, GK_MAX_NAME, effect->value.text);
        gk_copy_text(result->anim, GK_MAX_NAME, effect->value.text);
        if (ctx->host.on_anim != 0) ctx->host.on_anim(ctx, effect->value.text, ctx->host.user);
    }
}

void gk_context_init(GK_Context *ctx)
{
    if (ctx == 0) return;
    gk_zero(ctx, sizeof(*ctx));
    gk_store_init(&ctx->store);
    gk_host_init(&ctx->host);
}

void gk_context_set_host(GK_Context *ctx, const GK_Host *host)
{
    if (ctx == 0 || host == 0) return;
    ctx->host = *host;
}

GK_Gate *gk_context_add_gate(GK_Context *ctx, const char *name)
{
    GK_Gate *gate;
    if (ctx == 0 || gk_text_empty(name)) return 0;
    gate = gk_context_find_gate(ctx, name);
    if (gate != 0) return gate;
    if (ctx->gate_count >= GK_MAX_GATES) return 0;
    gate = &ctx->gates[ctx->gate_count++];
    gk_gate_init(gate, name);
    return gate;
}

GK_Gate *gk_context_find_gate(GK_Context *ctx, const char *name)
{
    int i;
    if (ctx == 0 || gk_text_empty(name)) return 0;
    for (i = 0; i < ctx->gate_count; ++i) {
        if (gk_text_eq(ctx->gates[i].name, name)) return &ctx->gates[i];
    }
    return 0;
}

const GK_Gate *gk_context_find_gate_const(const GK_Context *ctx, const char *name)
{
    int i;
    if (ctx == 0 || gk_text_empty(name)) return 0;
    for (i = 0; i < ctx->gate_count; ++i) {
        if (gk_text_eq(ctx->gates[i].name, name)) return &ctx->gates[i];
    }
    return 0;
}

int gk_context_queue_event(GK_Context *ctx, const char *event_name, const char *gate_name)
{
    GK_QueuedEvent *e;
    if (ctx == 0 || gk_text_empty(event_name)) return GK_STATUS_BAD_ARG;
    if (ctx->event_count >= GK_MAX_EVENT_QUEUE) return GK_STATUS_FULL;
    e = &ctx->events[ctx->event_count++];
    gk_zero(e, sizeof(*e));
    e->used = GK_TRUE;
    gk_copy_text(e->name, GK_MAX_NAME, event_name);
    gk_copy_text(e->gate_name, GK_MAX_NAME, gate_name);
    return GK_STATUS_OK;
}

int gk_context_eval_gate(GK_Context *ctx, const char *gate_name, GK_GateResult *out_result, GK_Error *error)
{
    int i;
    int ok;
    GK_Gate *gate;
    GK_GateResult local_result;
    GK_GateResult *result;
    if (ctx == 0 || gk_text_empty(gate_name)) {
        gk_error_set(error, GK_STATUS_BAD_ARG, "bad context or gate name");
        return GK_STATUS_BAD_ARG;
    }
    gate = gk_context_find_gate(ctx, gate_name);
    if (gate == 0) {
        gk_error_set(error, GK_STATUS_NOT_FOUND, "gate not found");
        return GK_STATUS_NOT_FOUND;
    }
    result = (out_result != 0) ? out_result : &local_result;
    gk_result_init(result, gate->name);
    ctx->blocked = GK_FALSE;
    ctx->passed = GK_FALSE;
    ctx->halted = GK_FALSE;
    gk_copy_text(ctx->last_message, GK_MAX_TEXT, "");
    gk_copy_text(ctx->last_sound, GK_MAX_NAME, "");
    gk_copy_text(ctx->last_anim, GK_MAX_NAME, "");
    ok = gk_gate_check(gate, &ctx->store, error);
    if (ok) {
        result->passed = GK_TRUE;
        ctx->passed = GK_TRUE;
        for (i = 0; i < gate->on_pass_count; ++i) gk_apply_effect(ctx, gate, result, &gate->on_pass[i]);
        if (ctx->host.on_gate_pass != 0) ctx->host.on_gate_pass(ctx, gate, result, ctx->host.user);
        return GK_STATUS_OK;
    }
    result->blocked = GK_TRUE;
    ctx->blocked = GK_TRUE;
    for (i = 0; i < gate->on_block_count; ++i) gk_apply_effect(ctx, gate, result, &gate->on_block[i]);
    if (ctx->host.on_gate_block != 0) ctx->host.on_gate_block(ctx, gate, result, ctx->host.user);
    return GK_STATUS_DENIED;
}

int gk_context_commit_pending_room(GK_Context *ctx)
{
    if (ctx == 0) return GK_STATUS_BAD_ARG;
    if (gk_text_empty(ctx->pending_room)) return GK_STATUS_NOT_FOUND;
    gk_copy_text(ctx->current_room, GK_MAX_NAME, ctx->pending_room);
    gk_copy_text(ctx->pending_room, GK_MAX_NAME, "");
    return GK_STATUS_OK;
}
