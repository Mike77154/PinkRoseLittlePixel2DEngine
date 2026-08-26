#ifndef GS_RUNTIME_H
#define GS_RUNTIME_H

#include "gs_ast.h"
#include "gs_bc.h"
#include "gs_bind.h"
#include "gs_types.h"

typedef enum GsDynKind
{
    GS_DYN_NONE = 0,
    GS_DYN_F32,
    GS_DYN_BOOL,
    GS_DYN_SYM
} GsDynKind;

typedef struct GsDynValue
{
    gs_u8 kind;
    union
    {
        gs_f32 f32;
        gs_u8  boolean;
        gs_u16 sym;
    } u;
} GsDynValue;

typedef struct GsCallFrame
{
    gs_u16     cmd_sym;
    gs_u8      argc;
    GsDynValue argv[8];
} GsCallFrame;

typedef struct GsWorld
{
    gs_f32 gravity;
    gs_f32 air_drag;
    gs_f32 sleep_after;
    gs_i32 solver_steps;
    gs_i32 up_axis;
} GsWorld;

typedef struct GsMaterial
{
    gs_u16 name_sym;
    gs_f32 density;
    gs_f32 friction;
    gs_f32 bounciness;
    gs_f32 drag;
} GsMaterial;

typedef struct GsBodyDef
{
    gs_u16       name_sym;
    gs_u16       material_sym;
    gs_f32       mass;
    gs_u8        mass_auto;
    gs_u8        lock_rot;
    GsShapeValue shape;
} GsBodyDef;

typedef struct GsZoneDef
{
    gs_u16    name_sym;
    gs_f32    gravity;
    gs_f32    drag;
    gs_f32    buoyancy;
    gs_u8     splash;
    GsAxisSet axes;
} GsZoneDef;

typedef struct GsBodyState
{
    gs_f32 speed;
    gs_f32 jump_force;
    gs_f32 friction;
    gs_u8  grounded;
} GsBodyState;

typedef struct GsRuleProg
{
    gs_u16 name_sym;
    gs_u16 bc_off;
    gs_u16 bc_count;
} GsRuleProg;

typedef struct GsModule
{
    GsWorld     world;

    GsMaterial  materials[GS_MAX_MATERIALS];
    gs_u16      material_count;

    GsBodyDef   bodies[GS_MAX_BODIES];
    gs_u16      body_count;

    GsZoneDef   zones[GS_MAX_ZONES];
    gs_u16      zone_count;

    GsRuleProg  rules[GS_MAX_RULES];
    gs_u16      rule_count;

    GsInstr     bc[GS_MAX_BC];
    gs_u16      bc_count;

    GsDynValue  consts[GS_MAX_CONSTS];
    gs_u16      const_count;
} GsModule;

typedef enum GsEventType
{
    GS_EVT_NONE = 0,
    GS_EVT_ENTER_TAG,
    GS_EVT_EXIT_TAG,
    GS_EVT_SIGNAL_BOOL,
    GS_EVT_SIGNAL_SYM,
    GS_EVT_SIGNAL_F32
} GsEventType;

typedef struct GsEvent
{
    gs_u8      type;
    gs_u16     tag_sym;
    gs_u16     signal_sym;
    GsDynValue value;
    void      *body_ptr;
    void      *zone_ptr;
} GsEvent;

typedef struct GsRuntime
{
    GsModule        *mod;
    struct GsBinder *binder;

    GsWorld          world;
    GsMaterial       materials[GS_MAX_MATERIALS];
    gs_u16           material_count;

    GsBodyDef        bodies[GS_MAX_BODIES];
    gs_u16           body_count;

    GsZoneDef        zones[GS_MAX_ZONES];
    gs_u16           zone_count;
} GsRuntime;

void gs_module_init(GsModule *mod);
void gs_runtime_init(GsRuntime *rt, GsModule *mod, struct GsBinder *binder);
void gs_runtime_reset(GsRuntime *rt);
int gs_runtime_apply_module(GsRuntime *rt);
int gs_runtime_dispatch(GsRuntime *rt, const GsEvent *ev);

#endif
