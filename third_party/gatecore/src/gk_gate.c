#include "gk_gate.h"
#include "gk_common.h"

static int gk_gate_add_req(GK_Gate *gate, int kind, const char *name, const GK_Value *value, int gate_state)
{
    GK_Requirement *r;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    if (gate->requirements_count >= GK_MAX_REQUIREMENTS) return GK_STATUS_FULL;
    r = &gate->requirements[gate->requirements_count++];
    gk_zero(r, sizeof(*r));
    r->kind = kind;
    gk_copy_text(r->name, GK_MAX_NAME, name);
    if (value != 0) r->value = *value; else gk_value_none(&r->value);
    r->gate_state = gate_state;
    return GK_STATUS_OK;
}

static int gk_gate_add_eff(GK_Effect *effects, int *count, int kind, const char *name, const GK_Value *value, int gate_state)
{
    GK_Effect *e;
    if (effects == 0 || count == 0) return GK_STATUS_BAD_ARG;
    if (*count >= GK_MAX_EFFECTS) return GK_STATUS_FULL;
    e = &effects[*count];
    (*count)++;
    gk_zero(e, sizeof(*e));
    e->kind = kind;
    gk_copy_text(e->name, GK_MAX_NAME, name);
    if (value != 0) e->value = *value; else gk_value_none(&e->value);
    e->gate_state = gate_state;
    return GK_STATUS_OK;
}

void gk_gate_init(GK_Gate *gate, const char *name)
{
    if (gate == 0) return;
    gk_zero(gate, sizeof(*gate));
    gk_copy_text(gate->name, GK_MAX_NAME, name);
    gate->state = GK_GATE_CLOSED;
    gate->collision_enabled = GK_TRUE;
    gate->visible = GK_TRUE;
}

void gk_gate_set_rooms(GK_Gate *gate, const char *from_room, const char *to_room)
{
    if (gate == 0) return;
    gk_copy_text(gate->room_from, GK_MAX_NAME, from_room);
    gk_copy_text(gate->room_to, GK_MAX_NAME, to_room);
}

void gk_gate_set_state(GK_Gate *gate, int state)
{
    if (gate == 0) return;
    gate->state = state;
}

int gk_gate_require_item(GK_Gate *gate, const char *item)
{
    GK_Value v;
    gk_value_bool(&v, GK_TRUE);
    return gk_gate_add_req(gate, GK_REQ_ITEM, item, &v, 0);
}

int gk_gate_require_flag(GK_Gate *gate, const char *flag, int value)
{
    GK_Value v;
    gk_value_bool(&v, value);
    return gk_gate_add_req(gate, GK_REQ_FLAG_EQ, flag, &v, 0);
}

int gk_gate_require_var_int(GK_Gate *gate, const char *var_name, long value)
{
    GK_Value v;
    gk_value_int(&v, value);
    return gk_gate_add_req(gate, GK_REQ_VAR_EQ, var_name, &v, 0);
}

int gk_gate_require_state(GK_Gate *gate, int gate_state)
{
    return gk_gate_add_req(gate, GK_REQ_GATE_STATE, "", 0, gate_state);
}

int gk_gate_effect_pass_state(GK_Gate *gate, int state)
{
    if (gate == 0) return GK_STATUS_BAD_ARG;
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_GATE_STATE, "", 0, state);
}

int gk_gate_effect_pass_room(GK_Gate *gate, const char *room_name)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, room_name);
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_PENDING_ROOM, "", &v, 0);
}

int gk_gate_effect_pass_flag(GK_Gate *gate, const char *flag, int value)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_bool(&v, value);
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_FLAG, flag, &v, 0);
}

int gk_gate_effect_pass_message(GK_Gate *gate, const char *text)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, text);
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_MESSAGE, "", &v, 0);
}

int gk_gate_effect_pass_sound(GK_Gate *gate, const char *sound)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, sound);
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_SOUND, "", &v, 0);
}

int gk_gate_effect_pass_anim(GK_Gate *gate, const char *anim)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, anim);
    return gk_gate_add_eff(gate->on_pass, &gate->on_pass_count, GK_EFF_SET_ANIM, "", &v, 0);
}

int gk_gate_effect_block_message(GK_Gate *gate, const char *text)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, text);
    return gk_gate_add_eff(gate->on_block, &gate->on_block_count, GK_EFF_SET_MESSAGE, "", &v, 0);
}

int gk_gate_effect_block_sound(GK_Gate *gate, const char *sound)
{
    GK_Value v;
    if (gate == 0) return GK_STATUS_BAD_ARG;
    gk_value_text(&v, sound);
    return gk_gate_add_eff(gate->on_block, &gate->on_block_count, GK_EFF_SET_SOUND, "", &v, 0);
}

int gk_gate_check(const GK_Gate *gate, const GK_Store *store, GK_Error *error)
{
    int i;
    int flag_value;
    GK_Value var_value;
    const GK_Requirement *r;
    if (gate == 0 || store == 0) {
        gk_error_set(error, GK_STATUS_BAD_ARG, "bad gate or store");
        return GK_FALSE;
    }
    if (gate->state == GK_GATE_DESTROYED) {
        gk_error_set(error, GK_STATUS_DENIED, "gate destroyed");
        return GK_FALSE;
    }
    if (gate->state == GK_GATE_DISABLED) {
        gk_error_set(error, GK_STATUS_DENIED, "gate disabled");
        return GK_FALSE;
    }
    for (i = 0; i < gate->requirements_count; ++i) {
        r = &gate->requirements[i];
        if (r->kind == GK_REQ_ITEM) {
            if (!gk_store_has_item(store, r->name)) {
                gk_error_set(error, GK_STATUS_DENIED, "missing inventory item");
                return GK_FALSE;
            }
        } else if (r->kind == GK_REQ_FLAG_EQ) {
            if (gk_store_get_flag(store, r->name, &flag_value) != GK_STATUS_OK || flag_value != (int)r->value.int_value) {
                gk_error_set(error, GK_STATUS_DENIED, "flag requirement failed");
                return GK_FALSE;
            }
        } else if (r->kind == GK_REQ_VAR_EQ) {
            if (gk_store_get_var(store, r->name, &var_value) != GK_STATUS_OK || !gk_value_equals(&var_value, &r->value)) {
                gk_error_set(error, GK_STATUS_DENIED, "variable requirement failed");
                return GK_FALSE;
            }
        } else if (r->kind == GK_REQ_GATE_STATE) {
            if (gate->state != r->gate_state) {
                gk_error_set(error, GK_STATUS_DENIED, "gate state requirement failed");
                return GK_FALSE;
            }
        }
    }
    gk_error_clear(error);
    return GK_TRUE;
}
