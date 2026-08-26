#include <string.h>
#include "gs_runtime.h"

static void *gs_scope_ptr(GsRuntime *rt, const GsEvent *ev, gs_u8 scope, gs_u16 index)
{
    switch (scope)
    {
    case GS_SCOPE_WORLD:
        return (void *)&rt->world;
    case GS_SCOPE_MATERIAL:
        if (index >= rt->material_count) return 0;
        return (void *)&rt->materials[index];
    case GS_SCOPE_BODYDEF:
        if (index >= rt->body_count) return 0;
        return (void *)&rt->bodies[index];
    case GS_SCOPE_ZONEDEF:
        if (index >= rt->zone_count) return 0;
        return (void *)&rt->zones[index];
    case GS_SCOPE_EVENT_BODY:
        return ev ? ev->body_ptr : 0;
    default:
        return 0;
    }
}

static int gs_store_f32(void *base, gs_u16 offset, gs_f32 v)
{
    gs_f32 *p;
    if (!base) return 0;
    p = (gs_f32 *)((char *)base + offset);
    *p = v;
    return 1;
}

static int gs_store_bool(void *base, gs_u16 offset, gs_u8 v)
{
    gs_u8 *p;
    if (!base) return 0;
    p = (gs_u8 *)((char *)base + offset);
    *p = v;
    return 1;
}

static int gs_store_sym(void *base, gs_u16 offset, gs_u16 v)
{
    gs_u16 *p;
    if (!base) return 0;
    p = (gs_u16 *)((char *)base + offset);
    *p = v;
    return 1;
}

static gs_bool gs_eval_flag(GsRuntime *rt, const GsInstr *in, const GsEvent *ev)
{
    (void)rt;
    switch (in->op)
    {
    case GS_IR_TEST_ENTER_TAG:
        return (gs_bool)(ev && ev->type == GS_EVT_ENTER_TAG && ev->tag_sym == in->a);
    case GS_IR_TEST_EXIT_TAG:
        return (gs_bool)(ev && ev->type == GS_EVT_EXIT_TAG && ev->tag_sym == in->a);
    case GS_IR_TEST_EQ_BOOL:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_BOOL &&
                         ev->value.kind == GS_DYN_BOOL &&
                         ev->value.u.boolean == (gs_u8)in->b);
    case GS_IR_TEST_EQ_SYM:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_SYM &&
                         ev->value.kind == GS_DYN_SYM &&
                         ev->value.u.sym == in->b);
    case GS_IR_TEST_EQ_F32:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_F32 &&
                         ev->value.kind == GS_DYN_F32 &&
                         ev->value.u.f32 == in->imm);
    case GS_IR_TEST_LT_F32:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_F32 &&
                         ev->value.kind == GS_DYN_F32 &&
                         ev->value.u.f32 < in->imm);
    case GS_IR_TEST_LE_F32:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_F32 &&
                         ev->value.kind == GS_DYN_F32 &&
                         ev->value.u.f32 <= in->imm);
    case GS_IR_TEST_GT_F32:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_F32 &&
                         ev->value.kind == GS_DYN_F32 &&
                         ev->value.u.f32 > in->imm);
    case GS_IR_TEST_GE_F32:
        return (gs_bool)(ev && ev->signal_sym == in->a &&
                         ev->type == GS_EVT_SIGNAL_F32 &&
                         ev->value.kind == GS_DYN_F32 &&
                         ev->value.u.f32 >= in->imm);
    default:
        return GS_FALSE;
    }
}

static int gs_exec_rule(GsRuntime *rt, const GsRuleProg *rp, const GsEvent *ev)
{
    gs_u16 pc;
    gs_bool flag;

    pc = rp->bc_off;
    flag = GS_FALSE;

    while (pc < (gs_u16)(rp->bc_off + rp->bc_count))
    {
        const GsInstr *in;
        void *base;

        in = &rt->mod->bc[pc++];
        base = 0;

        switch (in->op)
        {
        case GS_IR_TEST_ENTER_TAG:
        case GS_IR_TEST_EXIT_TAG:
        case GS_IR_TEST_EQ_BOOL:
        case GS_IR_TEST_EQ_SYM:
        case GS_IR_TEST_EQ_F32:
        case GS_IR_TEST_LT_F32:
        case GS_IR_TEST_LE_F32:
        case GS_IR_TEST_GT_F32:
        case GS_IR_TEST_GE_F32:
            flag = gs_eval_flag(rt, in, ev);
            break;

        case GS_IR_JZ:
            if (!flag)
                pc = in->a;
            break;

        case GS_IR_JNZ:
            if (flag)
                pc = in->a;
            break;

        case GS_IR_JMP:
            pc = in->a;
            break;

        case GS_IR_SET_F32:
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!gs_store_f32(base, in->a, in->imm)) return 0;
            break;

        case GS_IR_ADD_F32:
        {
            gs_f32 *p;
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!base) return 0;
            p = (gs_f32 *)((char *)base + in->a);
            *p += in->imm;
        } break;

        case GS_IR_SUB_F32:
        {
            gs_f32 *p;
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!base) return 0;
            p = (gs_f32 *)((char *)base + in->a);
            *p -= in->imm;
        } break;

        case GS_IR_MUL_F32:
        {
            gs_f32 *p;
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!base) return 0;
            p = (gs_f32 *)((char *)base + in->a);
            *p *= in->imm;
        } break;

        case GS_IR_DIV_F32:
        {
            gs_f32 *p;
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!base) return 0;
            p = (gs_f32 *)((char *)base + in->a);
            if (in->imm == 0.0f) return 0;
            *p /= in->imm;
        } break;

        case GS_IR_NOISE_F32:
        {
            gs_f32 *p;
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!base) return 0;
            p = (gs_f32 *)((char *)base + in->a);
            *p += in->imm * 0.5f;
        } break;

        case GS_IR_SET_BOOL:
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!gs_store_bool(base, in->a, (gs_u8)in->c)) return 0;
            break;

        case GS_IR_SET_SYM:
            base = gs_scope_ptr(rt, ev, in->scope, in->b);
            if (!gs_store_sym(base, in->a, in->c)) return 0;
            break;

        case GS_IR_CALL:
        {
            const GsCmdBind *cb;
            GsCallFrame cf;
            gs_u8 i;

            if (!rt->binder) return 0;
            if (in->a >= rt->binder->cmd_count) return 0;

            cb = &rt->binder->cmds[in->a];
            cf.cmd_sym = cb->name_sym;
            cf.argc = (gs_u8)in->c;
            if (cf.argc > GS_COUNTOF(cf.argv)) return 0;

            for (i = 0; i < cf.argc; ++i)
                cf.argv[i] = rt->mod->consts[in->b + i];

            if (!cb->fn(rt, &cf, cb->user))
                return 0;
        } break;

        case GS_IR_HALT:
            return 1;

        default:
            return 0;
        }
    }

    return 1;
}

void gs_runtime_init(GsRuntime *rt, GsModule *mod, struct GsBinder *binder)
{
    memset(rt, 0, sizeof(*rt));
    rt->mod = mod;
    rt->binder = binder;
    gs_runtime_reset(rt);
}

void gs_runtime_reset(GsRuntime *rt)
{
    if (!rt->mod)
        return;

    rt->world = rt->mod->world;
    rt->material_count = rt->mod->material_count;
    rt->body_count = rt->mod->body_count;
    rt->zone_count = rt->mod->zone_count;

    if (rt->material_count > 0u)
        memcpy(rt->materials, rt->mod->materials, rt->material_count * sizeof(rt->materials[0]));
    if (rt->body_count > 0u)
        memcpy(rt->bodies, rt->mod->bodies, rt->body_count * sizeof(rt->bodies[0]));
    if (rt->zone_count > 0u)
        memcpy(rt->zones, rt->mod->zones, rt->zone_count * sizeof(rt->zones[0]));
}

int gs_runtime_apply_module(GsRuntime *rt)
{
    gs_runtime_reset(rt);
    return 1;
}

int gs_runtime_dispatch(GsRuntime *rt, const GsEvent *ev)
{
    gs_u16 i;
    if (!rt->mod)
        return 0;

    for (i = 0; i < rt->mod->rule_count; ++i)
    {
        if (!gs_exec_rule(rt, &rt->mod->rules[i], ev))
            return 0;
    }
    return 1;
}
