#ifndef GS_BIND_H
#define GS_BIND_H

#include "gs_cfg.h"
#include "gs_diag.h"
#include "gs_ir.h"
#include "gs_symtab.h"
#include "gs_types.h"

struct GsRuntime;
struct GsCallFrame;

typedef int (*GsCmdFn)(struct GsRuntime *rt, const struct GsCallFrame *cf, void *user);

typedef enum GsScopeKind
{
    GS_SCOPE_WORLD = 1,
    GS_SCOPE_MATERIAL = 2,
    GS_SCOPE_BODYDEF = 3,
    GS_SCOPE_ZONEDEF = 4,
    GS_SCOPE_EVENT_BODY = 5
} GsScopeKind;

typedef enum GsUnitClass
{
    GS_UNIT_NONE = 0,
    GS_UNIT_LENGTH,
    GS_UNIT_MASS,
    GS_UNIT_TIME,
    GS_UNIT_ACCEL,
    GS_UNIT_DENSITY,
    GS_UNIT_DRAG,
    GS_UNIT_FRICTION
} GsUnitClass;

typedef enum GsStorageKind
{
    GS_STORE_F32 = 0,
    GS_STORE_BOOL,
    GS_STORE_SYM,
    GS_STORE_SHAPE,
    GS_STORE_MASS
} GsStorageKind;

typedef struct GsPropBind
{
    gs_u16 name_sym;
    gs_u8  scope;
    gs_u8  value_kind;
    gs_u8  unit_class;
    gs_u8  storage_kind;
    gs_u16 offset;
    gs_u16 aux_offset;
    gs_f32 min_v;
    gs_f32 max_v;
} GsPropBind;

typedef struct GsUnitBind
{
    gs_u16 name_sym;
    gs_u8  unit_class;
    gs_f32 scale_to_base;
} GsUnitBind;

typedef struct GsCmdBind
{
    gs_u16  name_sym;
    gs_u8   argc_min;
    gs_u8   argc_max;
    GsCmdFn fn;
    void   *user;
} GsCmdBind;

typedef struct GsBinder
{
    GsPropBind props[GS_MAX_PROP_BINDS];
    gs_u16     prop_count;

    GsUnitBind units[GS_MAX_UNIT_BINDS];
    gs_u16     unit_count;

    GsCmdBind  cmds[GS_MAX_CMD_BINDS];
    gs_u16     cmd_count;
} GsBinder;

void gs_binder_init(GsBinder *b);

int gs_bind_prop_f32(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u8 unit_class, gs_u16 offset, gs_f32 min_v, gs_f32 max_v);
int gs_bind_prop_bool(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset);
int gs_bind_prop_sym(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset);
int gs_bind_prop_shape(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset);
int gs_bind_prop_mass(GsBinder *b, gs_u16 name_sym, gs_u8 scope, gs_u16 offset, gs_u16 auto_offset, gs_f32 min_v, gs_f32 max_v);
int gs_bind_unit(GsBinder *b, gs_u16 unit_sym, gs_u8 unit_class, gs_f32 scale_to_base);
int gs_bind_cmd(GsBinder *b, gs_u16 cmd_sym, gs_u8 argc_min, gs_u8 argc_max, GsCmdFn fn, void *user);

const GsPropBind *gs_find_prop_bind(const GsBinder *b, gs_u16 name_sym, gs_u8 scope);
const GsUnitBind *gs_find_unit_bind(const GsBinder *b, gs_u16 unit_sym);
int gs_find_cmd_index(const GsBinder *b, gs_u16 name_sym);

int gs_register_builtins(GsBinder *b, GsSymtab *st);

#endif
