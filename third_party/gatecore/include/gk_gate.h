#ifndef GK_GATE_H
#define GK_GATE_H

#include "gk_store.h"
#include "gk_error.h"

typedef enum GK_GateState
{
    GK_GATE_CLOSED = 0,
    GK_GATE_OPEN,
    GK_GATE_LOCKED,
    GK_GATE_DISABLED,
    GK_GATE_DESTROYED
} GK_GateState;

typedef enum GK_RequirementKind
{
    GK_REQ_NONE = 0,
    GK_REQ_ITEM,
    GK_REQ_FLAG_EQ,
    GK_REQ_VAR_EQ,
    GK_REQ_GATE_STATE,
    GK_REQ_NOT
} GK_RequirementKind;

typedef enum GK_EffectKind
{
    GK_EFF_NONE = 0,
    GK_EFF_SET_GATE_STATE,
    GK_EFF_SET_FLAG,
    GK_EFF_SET_VAR,
    GK_EFF_QUEUE_EVENT,
    GK_EFF_SET_PENDING_ROOM,
    GK_EFF_SET_MESSAGE,
    GK_EFF_SET_SOUND,
    GK_EFF_SET_ANIM
} GK_EffectKind;

typedef struct GK_Requirement
{
    int      kind;
    char     name[GK_MAX_NAME];
    GK_Value value;
    int      gate_state;
} GK_Requirement;

typedef struct GK_Effect
{
    int      kind;
    char     name[GK_MAX_NAME];
    GK_Value value;
    int      gate_state;
} GK_Effect;

typedef struct GK_Gate
{
    char name[GK_MAX_NAME];
    char room_from[GK_MAX_NAME];
    char room_to[GK_MAX_NAME];
    int  state;
    int  collision_enabled;
    int  visible;
    int  requirements_count;
    int  on_pass_count;
    int  on_block_count;
    GK_Requirement requirements[GK_MAX_REQUIREMENTS];
    GK_Effect      on_pass[GK_MAX_EFFECTS];
    GK_Effect      on_block[GK_MAX_EFFECTS];
} GK_Gate;

typedef struct GK_GateResult
{
    int  passed;
    int  blocked;
    int  halted;
    char gate_name[GK_MAX_NAME];
    char pending_room[GK_MAX_NAME];
    char message[GK_MAX_TEXT];
    char sound[GK_MAX_NAME];
    char anim[GK_MAX_NAME];
} GK_GateResult;

void gk_gate_init(GK_Gate *gate, const char *name);
void gk_gate_set_rooms(GK_Gate *gate, const char *from_room, const char *to_room);
void gk_gate_set_state(GK_Gate *gate, int state);
int  gk_gate_require_item(GK_Gate *gate, const char *item);
int  gk_gate_require_flag(GK_Gate *gate, const char *flag, int value);
int  gk_gate_require_var_int(GK_Gate *gate, const char *var_name, long value);
int  gk_gate_require_state(GK_Gate *gate, int gate_state);
int  gk_gate_effect_pass_state(GK_Gate *gate, int state);
int  gk_gate_effect_pass_room(GK_Gate *gate, const char *room_name);
int  gk_gate_effect_pass_flag(GK_Gate *gate, const char *flag, int value);
int  gk_gate_effect_pass_message(GK_Gate *gate, const char *text);
int  gk_gate_effect_pass_sound(GK_Gate *gate, const char *sound);
int  gk_gate_effect_pass_anim(GK_Gate *gate, const char *anim);
int  gk_gate_effect_block_message(GK_Gate *gate, const char *text);
int  gk_gate_effect_block_sound(GK_Gate *gate, const char *sound);
int  gk_gate_check(const GK_Gate *gate, const GK_Store *store, GK_Error *error);

#endif
