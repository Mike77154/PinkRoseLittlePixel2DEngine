#include <stddef.h>
#include "gs_ast.h"
#include "gs_bind.h"
#include "gs_runtime.h"

static int gs_cmd_noop(struct GsRuntime *rt, const struct GsCallFrame *cf, void *user)
{
    (void)rt;
    (void)cf;
    (void)user;
    return 1;
}

void gs_binder_init(GsBinder *b)
{
    b->prop_count = 0;
    b->unit_count = 0;
    b->cmd_count = 0;
}

int gs_bind_prop_f32(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u8 unit_class, gs_u16 offset, gs_f32 min_v, gs_f32 max_v)
{
    GsPropBind *p;
    if (b->prop_count >= GS_MAX_PROP_BINDS)
        return 0;
    p = &b->props[b->prop_count++];
    p->name_sym = name_sym;
    p->scope = scope;
    p->value_kind = GS_VAL_F32;
    p->unit_class = unit_class;
    p->storage_kind = GS_STORE_F32;
    p->offset = offset;
    p->aux_offset = 0;
    p->min_v = min_v;
    p->max_v = max_v;
    return 1;
}

int gs_bind_prop_bool(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset)
{
    GsPropBind *p;
    if (b->prop_count >= GS_MAX_PROP_BINDS)
        return 0;
    p = &b->props[b->prop_count++];
    p->name_sym = name_sym;
    p->scope = scope;
    p->value_kind = GS_VAL_BOOL;
    p->unit_class = GS_UNIT_NONE;
    p->storage_kind = GS_STORE_BOOL;
    p->offset = offset;
    p->aux_offset = 0;
    p->min_v = 0.0f;
    p->max_v = 0.0f;
    return 1;
}

int gs_bind_prop_sym(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset)
{
    GsPropBind *p;
    if (b->prop_count >= GS_MAX_PROP_BINDS)
        return 0;
    p = &b->props[b->prop_count++];
    p->name_sym = name_sym;
    p->scope = scope;
    p->value_kind = GS_VAL_SYM;
    p->unit_class = GS_UNIT_NONE;
    p->storage_kind = GS_STORE_SYM;
    p->offset = offset;
    p->aux_offset = 0;
    p->min_v = 0.0f;
    p->max_v = 0.0f;
    return 1;
}

int gs_bind_prop_shape(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset)
{
    GsPropBind *p;
    if (b->prop_count >= GS_MAX_PROP_BINDS)
        return 0;
    p = &b->props[b->prop_count++];
    p->name_sym = name_sym;
    p->scope = scope;
    p->value_kind = GS_VAL_SHAPE;
    p->unit_class = GS_UNIT_NONE;
    p->storage_kind = GS_STORE_SHAPE;
    p->offset = offset;
    p->aux_offset = 0;
    p->min_v = 0.0f;
    p->max_v = 0.0f;
    return 1;
}

int gs_bind_prop_mass(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset, gs_u16 auto_offset, gs_f32 min_v, gs_f32 max_v)
{
    GsPropBind *p;
    if (b->prop_count >= GS_MAX_PROP_BINDS)
        return 0;
    p = &b->props[b->prop_count++];
    p->name_sym = name_sym;
    p->scope = scope;
    p->value_kind = GS_VAL_F32;
    p->unit_class = GS_UNIT_MASS;
    p->storage_kind = GS_STORE_MASS;
    p->offset = offset;
    p->aux_offset = auto_offset;
    p->min_v = min_v;
    p->max_v = max_v;
    return 1;
}

int gs_bind_unit(GsBinder *b, gs_u16 unit_sym, gs_u8 unit_class, gs_f32 scale_to_base)
{
    GsUnitBind *u;
    if (b->unit_count >= GS_MAX_UNIT_BINDS)
        return 0;
    u = &b->units[b->unit_count++];
    u->name_sym = unit_sym;
    u->unit_class = unit_class;
    u->scale_to_base = scale_to_base;
    return 1;
}

int gs_bind_cmd(GsBinder *b, gs_u16 cmd_sym, gs_u8 argc_min, gs_u8 argc_max, GsCmdFn fn, void *user)
{
    GsCmdBind *c;
    if (b->cmd_count >= GS_MAX_CMD_BINDS)
        return 0;
    c = &b->cmds[b->cmd_count++];
    c->name_sym = cmd_sym;
    c->argc_min = argc_min;
    c->argc_max = argc_max;
    c->fn = fn;
    c->user = user;
    return 1;
}

const GsPropBind *gs_find_prop_bind(const GsBinder *b, gs_u16 name_sym, gs_u8 scope)
{
    gs_u16 i;
    for (i = 0; i < b->prop_count; ++i)
    {
        if (b->props[i].name_sym == name_sym && b->props[i].scope == scope)
            return &b->props[i];
    }
    return 0;
}

const GsUnitBind *gs_find_unit_bind(const GsBinder *b, gs_u16 unit_sym)
{
    gs_u16 i;
    for (i = 0; i < b->unit_count; ++i)
    {
        if (b->units[i].name_sym == unit_sym)
            return &b->units[i];
    }
    return 0;
}

int gs_find_cmd_index(const GsBinder *b, gs_u16 name_sym)
{
    gs_u16 i;
    for (i = 0; i < b->cmd_count; ++i)
    {
        if (b->cmds[i].name_sym == name_sym)
            return (int)i;
    }
    return -1;
}

int gs_register_builtins(GsBinder *b, GsSymtab *st)
{
    gs_u16 s;

    gs_binder_init(b);

    s = gs_sym_intern(st, "gravity", 7, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_WORLD, GS_UNIT_ACCEL, (gs_u16)offsetof(GsWorld, gravity), 0.0f, 1000.0f)) return 0;
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_ZONEDEF, GS_UNIT_ACCEL, (gs_u16)offsetof(GsZoneDef, gravity), 0.0f, 1000.0f)) return 0;

    s = gs_sym_intern(st, "air_drag", 8, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_WORLD, GS_UNIT_DRAG, (gs_u16)offsetof(GsWorld, air_drag), 0.0f, 100.0f)) return 0;

    s = gs_sym_intern(st, "sleep_after", 11, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_WORLD, GS_UNIT_TIME, (gs_u16)offsetof(GsWorld, sleep_after), 0.0f, 1000.0f)) return 0;

    s = gs_sym_intern(st, "density", 7, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_MATERIAL, GS_UNIT_DENSITY, (gs_u16)offsetof(GsMaterial, density), 0.0f, 10000.0f)) return 0;

    s = gs_sym_intern(st, "friction", 8, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_MATERIAL, GS_UNIT_FRICTION, (gs_u16)offsetof(GsMaterial, friction), 0.0f, 100.0f)) return 0;
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_EVENT_BODY, GS_UNIT_FRICTION, (gs_u16)offsetof(GsBodyState, friction), 0.0f, 100.0f)) return 0;

    s = gs_sym_intern(st, "bounciness", 10, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_MATERIAL, GS_UNIT_NONE, (gs_u16)offsetof(GsMaterial, bounciness), 0.0f, 100.0f)) return 0;

    s = gs_sym_intern(st, "drag", 4, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_MATERIAL, GS_UNIT_DRAG, (gs_u16)offsetof(GsMaterial, drag), 0.0f, 100.0f)) return 0;
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_ZONEDEF, GS_UNIT_DRAG, (gs_u16)offsetof(GsZoneDef, drag), 0.0f, 100.0f)) return 0;

    s = gs_sym_intern(st, "buoyancy", 8, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_ZONEDEF, GS_UNIT_NONE, (gs_u16)offsetof(GsZoneDef, buoyancy), 0.0f, 100.0f)) return 0;

    s = gs_sym_intern(st, "splash", 6, GS_SYM_PROP);
    if (!gs_bind_prop_bool(b, s, GS_SCOPE_ZONEDEF, (gs_u16)offsetof(GsZoneDef, splash))) return 0;

    s = gs_sym_intern(st, "material", 8, GS_SYM_PROP);
    if (!gs_bind_prop_sym(b, s, GS_SCOPE_BODYDEF, (gs_u16)offsetof(GsBodyDef, material_sym))) return 0;

    s = gs_sym_intern(st, "mass", 4, GS_SYM_PROP);
    if (!gs_bind_prop_mass(b, s, GS_SCOPE_BODYDEF, (gs_u16)offsetof(GsBodyDef, mass), (gs_u16)offsetof(GsBodyDef, mass_auto), 0.0f, 100000.0f)) return 0;

    s = gs_sym_intern(st, "lock_rot", 8, GS_SYM_PROP);
    if (!gs_bind_prop_bool(b, s, GS_SCOPE_BODYDEF, (gs_u16)offsetof(GsBodyDef, lock_rot))) return 0;

    s = gs_sym_intern(st, "shape", 5, GS_SYM_PROP);
    if (!gs_bind_prop_shape(b, s, GS_SCOPE_BODYDEF, (gs_u16)offsetof(GsBodyDef, shape))) return 0;

    s = gs_sym_intern(st, "speed", 5, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_EVENT_BODY, GS_UNIT_NONE, (gs_u16)offsetof(GsBodyState, speed), 0.0f, 100000.0f)) return 0;

    s = gs_sym_intern(st, "jump_force", 10, GS_SYM_PROP);
    if (!gs_bind_prop_f32(b, s, GS_SCOPE_EVENT_BODY, GS_UNIT_NONE, (gs_u16)offsetof(GsBodyState, jump_force), 0.0f, 100000.0f)) return 0;

    s = gs_sym_intern(st, "kg", 2, GS_SYM_UNIT);
    if (!gs_bind_unit(b, s, GS_UNIT_MASS, 1.0f)) return 0;
    s = gs_sym_intern(st, "g", 1, GS_SYM_UNIT);
    if (!gs_bind_unit(b, s, GS_UNIT_MASS, 0.001f)) return 0;
    s = gs_sym_intern(st, "s", 1, GS_SYM_UNIT);
    if (!gs_bind_unit(b, s, GS_UNIT_TIME, 1.0f)) return 0;
    s = gs_sym_intern(st, "m/s2", 4, GS_SYM_UNIT);
    if (!gs_bind_unit(b, s, GS_UNIT_ACCEL, 1.0f)) return 0;

    s = gs_sym_intern(st, "radial_impulse", 14, GS_SYM_CMD);
    if (!gs_bind_cmd(b, s, 2, 2, gs_cmd_noop, 0)) return 0;

    return 1;
}
