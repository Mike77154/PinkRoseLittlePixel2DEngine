#include <stdio.h>
#include "gatecore.h"

static void demo_on_message(GK_Context *ctx, const char *text, void *user)
{
    (void)ctx;
    (void)user;
    printf("message: %s\n", text);
}

static void demo_on_sound(GK_Context *ctx, const char *name, void *user)
{
    (void)ctx;
    (void)user;
    printf("sound: %s\n", name);
}

static void demo_on_room(GK_Context *ctx, const char *name, void *user)
{
    (void)ctx;
    (void)user;
    printf("pending_room: %s\n", name);
}

static void demo_on_pass(GK_Context *ctx, const GK_Gate *gate, const GK_GateResult *result, void *user)
{
    (void)ctx;
    (void)user;
    printf("PASS gate=%s room=%s\n", gate->name, result->pending_room);
}

static void demo_on_block(GK_Context *ctx, const GK_Gate *gate, const GK_GateResult *result, void *user)
{
    (void)ctx;
    (void)user;
    printf("BLOCK gate=%s reason_text=%s\n", gate->name, result->message);
}

int main(void)
{
    GK_Context ctx;
    GK_Host host;
    GK_Gate *door;
    GK_GateResult result;
    GK_Error error;

    gk_context_init(&ctx);
    gk_host_init(&host);
    host.on_message = demo_on_message;
    host.on_sound = demo_on_sound;
    host.on_room_pending = demo_on_room;
    host.on_gate_pass = demo_on_pass;
    host.on_gate_block = demo_on_block;
    gk_context_set_host(&ctx, &host);

    gk_copy_text(ctx.current_room, GK_MAX_NAME, "mansion_main_hall");

    door = gk_context_add_gate(&ctx, "mansion_east_door");
    if (door == 0) return 1;
    gk_gate_set_rooms(door, "mansion_main_hall", "east_hall");
    gk_gate_set_state(door, GK_GATE_LOCKED);
    gk_gate_require_item(door, "armor_key");
    gk_gate_effect_pass_state(door, GK_GATE_OPEN);
    gk_gate_effect_pass_room(door, "east_hall");
    gk_gate_effect_pass_message(door, "The door unlocks.");
    gk_gate_effect_pass_sound(door, "door_unlock");
    gk_gate_effect_pass_anim(door, "door_open");
    gk_gate_effect_block_message(door, "It is locked. You need the armor key.");
    gk_gate_effect_block_sound(door, "door_locked");

    printf("-- attempt without key --\n");
    gk_error_clear(&error);
    gk_context_eval_gate(&ctx, "mansion_east_door", &result, &error);
    printf("status blocked=%d passed=%d error=%s\n", ctx.blocked, ctx.passed, error.message);

    printf("\n-- attempt with key --\n");
    gk_store_add_item(&ctx.store, "armor_key");
    gk_error_clear(&error);
    gk_context_eval_gate(&ctx, "mansion_east_door", &result, &error);
    printf("status blocked=%d passed=%d gate_state=%d\n", ctx.blocked, ctx.passed, door->state);
    gk_context_commit_pending_room(&ctx);
    printf("current_room=%s\n", ctx.current_room);

    return 0;
}
