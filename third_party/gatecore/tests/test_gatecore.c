#include "gatecore.h"

static int test_locked_door(void)
{
    GK_Context ctx;
    GK_Gate *door;
    GK_GateResult result;
    GK_Error error;

    gk_context_init(&ctx);
    door = gk_context_add_gate(&ctx, "door_a");
    if (door == 0) return 1;
    gk_gate_set_state(door, GK_GATE_LOCKED);
    gk_gate_require_item(door, "key_a");
    gk_gate_effect_pass_state(door, GK_GATE_OPEN);
    gk_gate_effect_pass_room(door, "room_b");
    gk_gate_effect_block_message(door, "locked");

    gk_error_clear(&error);
    if (gk_context_eval_gate(&ctx, "door_a", &result, &error) != GK_STATUS_DENIED) return 2;
    if (!ctx.blocked) return 3;
    if (ctx.passed) return 4;

    if (gk_store_add_item(&ctx.store, "key_a") != GK_STATUS_OK) return 5;
    gk_error_clear(&error);
    if (gk_context_eval_gate(&ctx, "door_a", &result, &error) != GK_STATUS_OK) return 6;
    if (!ctx.passed) return 7;
    if (ctx.blocked) return 8;
    if (door->state != GK_GATE_OPEN) return 9;
    if (!gk_text_eq(ctx.pending_room, "room_b")) return 10;
    return 0;
}

int main(void)
{
    int r;
    r = test_locked_door();
    if (r != 0) return r;
    return 0;
}
