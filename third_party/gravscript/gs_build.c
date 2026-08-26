#include <string.h>
#include "gs_build.h"

static int gs_is_name(const GsSymtab *st, gs_u16 sym, const char *name)
{
    return strcmp(gs_sym_cstr(st, sym), name) == 0;
}

static int gs_convert_f32(const GsBinder *binder, const GsPropBind *pb, const GsValueAst *v, gs_f32 *out, GsDiag *diag, gs_u16 line)
{
    gs_f32 n;

    if (v->kind != GS_VAL_F32)
    {
        gs_diag_set(diag, line, 1, 301, "expected numeric value");
        return 0;
    }

    n = v->u.f32;
    if (v->unit_sym != GS_INVALID_U16)
    {
        const GsUnitBind *ub;
        ub = gs_find_unit_bind(binder, v->unit_sym);
        if (!ub)
        {
            gs_diag_set(diag, line, 1, 302, "unknown unit");
            return 0;
        }
        if (pb->unit_class != GS_UNIT_NONE && ub->unit_class != pb->unit_class)
        {
            gs_diag_set(diag, line, 1, 303, "unit class mismatch");
            return 0;
        }
        n *= ub->scale_to_base;
    }

    if (n < pb->min_v || n > pb->max_v)
    {
        gs_diag_set(diag, line, 1, 304, "numeric value out of range");
        return 0;
    }

    *out = n;
    return 1;
}

static void gs_store_f32(void *base, gs_u16 offset, gs_f32 v)
{
    gs_f32 *p;
    p = (gs_f32 *)((char *)base + offset);
    *p = v;
}

static void gs_store_bool(void *base, gs_u16 offset, gs_u8 v)
{
    gs_u8 *p;
    p = (gs_u8 *)((char *)base + offset);
    *p = v;
}

static void gs_store_sym(void *base, gs_u16 offset, gs_u16 v)
{
    gs_u16 *p;
    p = (gs_u16 *)((char *)base + offset);
    *p = v;
}

static void gs_store_shape(void *base, gs_u16 offset, const GsShapeValue *v)
{
    GsShapeValue *p;
    p = (GsShapeValue *)((char *)base + offset);
    *p = *v;
}

static int gs_apply_bound_prop(const GsBinder *binder, const GsPropBind *pb, const GsValueAst *v, void *dst, GsDiag *diag, gs_u16 line)
{
    gs_f32 n;

    switch (pb->storage_kind)
    {
    case GS_STORE_F32:
        if (!gs_convert_f32(binder, pb, v, &n, diag, line))
            return 0;
        gs_store_f32(dst, pb->offset, n);
        return 1;

    case GS_STORE_BOOL:
        if (v->kind != GS_VAL_BOOL)
        {
            gs_diag_set(diag, line, 1, 305, "expected boolean value");
            return 0;
        }
        gs_store_bool(dst, pb->offset, v->u.boolean);
        return 1;

    case GS_STORE_SYM:
        if (v->kind != GS_VAL_SYM)
        {
            gs_diag_set(diag, line, 1, 306, "expected symbol value");
            return 0;
        }
        gs_store_sym(dst, pb->offset, v->u.sym);
        return 1;

    case GS_STORE_SHAPE:
        if (v->kind != GS_VAL_SHAPE)
        {
            gs_diag_set(diag, line, 1, 307, "expected shape value");
            return 0;
        }
        gs_store_shape(dst, pb->offset, &v->u.shape);
        return 1;

    case GS_STORE_MASS:
        if (v->kind == GS_VAL_AUTO)
        {
            gs_store_f32(dst, pb->offset, 0.0f);
            gs_store_bool(dst, pb->aux_offset, 1);
            return 1;
        }
        if (!gs_convert_f32(binder, pb, v, &n, diag, line))
            return 0;
        gs_store_f32(dst, pb->offset, n);
        gs_store_bool(dst, pb->aux_offset, 0);
        return 1;
    }

    gs_diag_set(diag, line, 1, 308, "unsupported property storage");
    return 0;
}

static int gs_find_material_index(const GsModule *mod, gs_u16 name_sym)
{
    gs_u16 i;
    for (i = 0; i < mod->material_count; ++i)
    {
        if (mod->materials[i].name_sym == name_sym)
            return (int)i;
    }
    return -1;
}

static int gs_find_body_index(const GsModule *mod, gs_u16 name_sym)
{
    gs_u16 i;
    for (i = 0; i < mod->body_count; ++i)
    {
        if (mod->bodies[i].name_sym == name_sym)
            return (int)i;
    }
    return -1;
}

static int gs_find_zone_index(const GsModule *mod, gs_u16 name_sym)
{
    gs_u16 i;
    for (i = 0; i < mod->zone_count; ++i)
    {
        if (mod->zones[i].name_sym == name_sym)
            return (int)i;
    }
    return -1;
}

static int gs_apply_decl_props(const GsAst *ast, const GsBinder *binder, const GsDeclAst *d, void *dst, gs_u8 scope, GsDiag *diag)
{
    gs_u16 p;

    p = d->first_prop;
    while (p != GS_INVALID_U16)
    {
        const GsPropBind *pb;
        const GsValueAst *v;

        pb = gs_find_prop_bind(binder, ast->props[p].key_sym, scope);
        if (!pb)
        {
            gs_diag_set(diag, d->line, 1, 309, "unknown property for scope");
            return 0;
        }
        v = &ast->values[ast->props[p].value_idx];
        if (!gs_apply_bound_prop(binder, pb, v, dst, diag, d->line))
            return 0;
        p = ast->props[p].next;
    }

    return 1;
}

static int gs_emit_ir(GsIrInstr *ir, gs_u16 *count, gs_u8 op, gs_u8 scope, gs_u16 a, gs_u16 b, gs_u16 c, gs_f32 imm, GsDiag *diag)
{
    if (*count >= GS_MAX_IR)
    {
        gs_diag_set(diag, 0, 0, 310, "IR overflow");
        return 0;
    }
    ir[*count].op = op;
    ir[*count].scope = scope;
    ir[*count].a = a;
    ir[*count].b = b;
    ir[*count].c = c;
    ir[*count].imm = imm;
    *count = (gs_u16)(*count + 1u);
    return 1;
}

static gs_u16 gs_path_last_sym(const GsAst *ast, GsPathRef path)
{
    if (path.seg_count == 0u)
        return GS_INVALID_U16;
    return ast->path_segs[(gs_u16)(path.first_seg + path.seg_count - 1u)].sym;
}

static gs_u16 gs_path_first_sym(const GsAst *ast, GsPathRef path)
{
    if (path.seg_count == 0u)
        return GS_INVALID_U16;
    return ast->path_segs[path.first_seg].sym;
}

static int gs_resolve_target(const GsAst *ast, GsSymtab *st, GsBinder *binder, const GsModule *mod, GsPathRef path, gs_u8 *scope, gs_u16 *index, const GsPropBind **pb)
{
    gs_u16 first;
    gs_u16 last;
    int n;

    first = gs_path_first_sym(ast, path);
    last = gs_path_last_sym(ast, path);

    if (path.seg_count == 1u)
    {
        *scope = GS_SCOPE_EVENT_BODY;
        *index = 0;
        *pb = gs_find_prop_bind(binder, last, *scope);
        if (*pb)
            return 1;

        *scope = GS_SCOPE_WORLD;
        *index = 0;
        *pb = gs_find_prop_bind(binder, last, *scope);
        return *pb ? 1 : 0;
    }

    if (path.seg_count >= 2u && gs_is_name(st, first, "world"))
    {
        *scope = GS_SCOPE_WORLD;
        *index = 0;
        *pb = gs_find_prop_bind(binder, last, *scope);
        return *pb ? 1 : 0;
    }

    n = gs_find_material_index(mod, first);
    if (n >= 0)
    {
        *scope = GS_SCOPE_MATERIAL;
        *index = (gs_u16)n;
        *pb = gs_find_prop_bind(binder, last, *scope);
        return *pb ? 1 : 0;
    }

    n = gs_find_body_index(mod, first);
    if (n >= 0)
    {
        *scope = GS_SCOPE_BODYDEF;
        *index = (gs_u16)n;
        *pb = gs_find_prop_bind(binder, last, *scope);
        return *pb ? 1 : 0;
    }

    n = gs_find_zone_index(mod, first);
    if (n >= 0)
    {
        *scope = GS_SCOPE_ZONEDEF;
        *index = (gs_u16)n;
        *pb = gs_find_prop_bind(binder, last, *scope);
        return *pb ? 1 : 0;
    }

    return 0;
}

static int gs_push_consts_from_args(const GsAst *ast, GsModule *mod, gs_u16 first_arg, gs_u8 argc, gs_u16 *off, GsDiag *diag)
{
    gs_u8 i;
    gs_u16 start;
    start = mod->const_count;

    for (i = 0; i < argc; ++i)
    {
        gs_u16 ai;
        const GsValueAst *v;
        GsDynValue dv;
        ai = (gs_u16)(first_arg + i);
        if (ai >= ast->arg_count)
        {
            gs_diag_set(diag, 0, 0, 312, "bad arg index");
            return 0;
        }

        v = &ast->values[ast->args[ai].value_idx];
        dv.kind = GS_DYN_NONE;
        dv.u.f32 = 0.0f;

        if (v->kind == GS_VAL_F32)
        {
            dv.kind = GS_DYN_F32;
            dv.u.f32 = v->u.f32;
        }
        else if (v->kind == GS_VAL_BOOL)
        {
            dv.kind = GS_DYN_BOOL;
            dv.u.boolean = v->u.boolean;
        }
        else if (v->kind == GS_VAL_SYM || v->kind == GS_VAL_TAG)
        {
            dv.kind = GS_DYN_SYM;
            dv.u.sym = v->u.sym;
        }
        else
        {
            gs_diag_set(diag, 0, 0, 313, "unsupported command arg type");
            return 0;
        }

        if (mod->const_count >= GS_MAX_CONSTS)
        {
            gs_diag_set(diag, 0, 0, 314, "constant pool overflow");
            return 0;
        }
        mod->consts[mod->const_count++] = dv;
    }

    *off = start;
    return 1;
}

static int gs_compile_conditions(const GsAst *ast, GsSymtab *st, const GsRuleAst *r, GsIrInstr *ir, gs_u16 *ir_count, gs_u16 *jumps, gs_u16 *jump_count, GsDiag *diag)
{
    gs_u16 c;
    gs_u16 nj;

    nj = 0;
    c = r->first_cond;

    while (c != GS_INVALID_U16)
    {
        const GsCondAst *cond;
        gs_u16 jpos;

        cond = &ast->conds[c];

        if (cond->kind == GS_COND_ENTER)
        {
            if (!gs_emit_ir(ir, ir_count, GS_IR_TEST_ENTER_TAG, 0, cond->tag_sym, 0, 0, 0.0f, diag)) return 0;
            jpos = *ir_count;
            if (!gs_emit_ir(ir, ir_count, GS_IR_JZ, 0, 0, 0, 0, 0.0f, diag)) return 0;
            jumps[nj++] = jpos;
        }
        else if (cond->kind == GS_COND_EXIT)
        {
            if (!gs_emit_ir(ir, ir_count, GS_IR_TEST_EXIT_TAG, 0, cond->tag_sym, 0, 0, 0.0f, diag)) return 0;
            jpos = *ir_count;
            if (!gs_emit_ir(ir, ir_count, GS_IR_JZ, 0, 0, 0, 0, 0.0f, diag)) return 0;
            jumps[nj++] = jpos;
        }
        else
        {
            const GsValueAst *v;
            gs_u16 signal_sym;
            gs_u8 op;
            gs_u8 branch;

            signal_sym = gs_path_last_sym(ast, cond->lhs);
            v = &ast->values[cond->rhs_value_idx];
            op = GS_IR_NOP;
            branch = GS_IR_JZ;

            if (v->kind == GS_VAL_BOOL)
            {
                if (cond->cmp == GS_CMP_EQ || cond->cmp == GS_CMP_NE)
                {
                    op = GS_IR_TEST_EQ_BOOL;
                    branch = (cond->cmp == GS_CMP_NE) ? GS_IR_JNZ : GS_IR_JZ;
                    if (!gs_emit_ir(ir, ir_count, op, 0, signal_sym, (gs_u16)v->u.boolean, 0, 0.0f, diag)) return 0;
                }
                else
                {
                    gs_diag_set(diag, r->line, 1, 315, "bad boolean comparator");
                    return 0;
                }
            }
            else if (v->kind == GS_VAL_SYM)
            {
                if (cond->cmp == GS_CMP_EQ || cond->cmp == GS_CMP_NE)
                {
                    op = GS_IR_TEST_EQ_SYM;
                    branch = (cond->cmp == GS_CMP_NE) ? GS_IR_JNZ : GS_IR_JZ;
                    if (!gs_emit_ir(ir, ir_count, op, 0, signal_sym, v->u.sym, 0, 0.0f, diag)) return 0;
                }
                else
                {
                    gs_diag_set(diag, r->line, 1, 316, "bad symbol comparator");
                    return 0;
                }
            }
            else if (v->kind == GS_VAL_F32)
            {
                switch (cond->cmp)
                {
                case GS_CMP_EQ: op = GS_IR_TEST_EQ_F32; break;
                case GS_CMP_LT: op = GS_IR_TEST_LT_F32; break;
                case GS_CMP_LE: op = GS_IR_TEST_LE_F32; break;
                case GS_CMP_GT: op = GS_IR_TEST_GT_F32; break;
                case GS_CMP_GE: op = GS_IR_TEST_GE_F32; break;
                case GS_CMP_NE:
                    op = GS_IR_TEST_EQ_F32;
                    branch = GS_IR_JNZ;
                    break;
                }
                if (!gs_emit_ir(ir, ir_count, op, 0, signal_sym, 0, 0, v->u.f32, diag)) return 0;
            }
            else
            {
                gs_diag_set(diag, r->line, 1, 317, "unsupported condition rhs");
                return 0;
            }

            jpos = *ir_count;
            if (!gs_emit_ir(ir, ir_count, branch, 0, 0, 0, 0, 0.0f, diag)) return 0;
            jumps[nj++] = jpos;
        }

        c = cond->next;
    }

    *jump_count = nj;
    (void)st;
    return 1;
}

static int gs_compile_effects(const GsAst *ast, GsSymtab *st, GsBinder *binder, GsModule *mod, const GsRuleAst *r, GsIrInstr *ir, gs_u16 *ir_count, GsDiag *diag)
{
    gs_u16 e;

    e = r->first_eff;
    while (e != GS_INVALID_U16)
    {
        const GsEffectAst *eff;
        eff = &ast->effects[e];

        if (eff->kind == GS_EFF_CALL)
        {
            int cmd_index;
            gs_u16 off;

            cmd_index = gs_find_cmd_index(binder, eff->call_sym);
            if (cmd_index < 0)
            {
                gs_diag_set(diag, r->line, 1, 318, "unknown command");
                return 0;
            }

            if (!gs_push_consts_from_args(ast, mod, eff->first_arg, eff->arg_count, &off, diag))
                return 0;

            if (!gs_emit_ir(ir, ir_count, GS_IR_CALL, 0, (gs_u16)cmd_index, off, eff->arg_count, 0.0f, diag))
                return 0;
        }
        else
        {
            gs_u8 scope;
            gs_u16 index;
            const GsPropBind *pb;
            const GsValueAst *v;
            gs_f32 n;
            gs_u8 op;

            if (!gs_resolve_target(ast, st, binder, mod, eff->target, &scope, &index, &pb))
            {
                gs_diag_set(diag, r->line, 1, 319, "cannot resolve effect target");
                return 0;
            }

            v = &ast->values[eff->value_idx];

            if (pb->storage_kind == GS_STORE_F32 || pb->storage_kind == GS_STORE_MASS)
            {
                if (!gs_convert_f32(binder, pb, v, &n, diag, r->line))
                    return 0;
                op = GS_IR_SET_F32;
                if (eff->kind == GS_EFF_ADD) op = GS_IR_ADD_F32;
                else if (eff->kind == GS_EFF_SUB) op = GS_IR_SUB_F32;
                else if (eff->kind == GS_EFF_MUL) op = GS_IR_MUL_F32;
                else if (eff->kind == GS_EFF_DIV) op = GS_IR_DIV_F32;
                else if (eff->kind == GS_EFF_NOISE) op = GS_IR_NOISE_F32;
                if (!gs_emit_ir(ir, ir_count, op, scope, pb->offset, index, 0, n, diag))
                    return 0;
            }
            else if (pb->storage_kind == GS_STORE_BOOL)
            {
                if (eff->kind != GS_EFF_SET || v->kind != GS_VAL_BOOL)
                {
                    gs_diag_set(diag, r->line, 1, 320, "bad boolean effect");
                    return 0;
                }
                if (!gs_emit_ir(ir, ir_count, GS_IR_SET_BOOL, scope, pb->offset, index, v->u.boolean, 0.0f, diag))
                    return 0;
            }
            else if (pb->storage_kind == GS_STORE_SYM)
            {
                if (eff->kind != GS_EFF_SET || v->kind != GS_VAL_SYM)
                {
                    gs_diag_set(diag, r->line, 1, 321, "bad symbol effect");
                    return 0;
                }
                if (!gs_emit_ir(ir, ir_count, GS_IR_SET_SYM, scope, pb->offset, index, v->u.sym, 0.0f, diag))
                    return 0;
            }
            else
            {
                gs_diag_set(diag, r->line, 1, 322, "unsupported effect storage");
                return 0;
            }
        }

        e = eff->next;
    }

    return 1;
}

void gs_module_init(GsModule *mod)
{
    memset(mod, 0, sizeof(*mod));
}

int gs_build_module(const GsAst *ast, GsSymtab *st, GsBinder *binder, GsModule *mod, GsIrInstr *ir, gs_u16 *ir_count, GsDiag *diag)
{
    gs_u16 i;

    gs_module_init(mod);
    *ir_count = 0;

    for (i = 0; i < ast->decl_count; ++i)
    {
        const GsDeclAst *d;

        d = &ast->decls[i];

        if (d->kind == GS_DECL_WORLD)
        {
            if (!gs_apply_decl_props(ast, binder, d, &mod->world, GS_SCOPE_WORLD, diag))
                return 0;
        }
        else if (d->kind == GS_DECL_MATERIAL)
        {
            GsMaterial *m;

            if (mod->material_count >= GS_MAX_MATERIALS)
            {
                gs_diag_set(diag, d->line, 1, 323, "too many materials");
                return 0;
            }
            m = &mod->materials[mod->material_count++];
            memset(m, 0, sizeof(*m));
            m->name_sym = d->name_sym;
            if (!gs_apply_decl_props(ast, binder, d, m, GS_SCOPE_MATERIAL, diag))
                return 0;
        }
        else if (d->kind == GS_DECL_BODY)
        {
            GsBodyDef *b;

            if (mod->body_count >= GS_MAX_BODIES)
            {
                gs_diag_set(diag, d->line, 1, 324, "too many bodies");
                return 0;
            }
            b = &mod->bodies[mod->body_count++];
            memset(b, 0, sizeof(*b));
            b->name_sym = d->name_sym;
            if (!gs_apply_decl_props(ast, binder, d, b, GS_SCOPE_BODYDEF, diag))
                return 0;
        }
        else if (d->kind == GS_DECL_ZONE)
        {
            GsZoneDef *z;

            if (mod->zone_count >= GS_MAX_ZONES)
            {
                gs_diag_set(diag, d->line, 1, 325, "too many zones");
                return 0;
            }
            z = &mod->zones[mod->zone_count++];
            memset(z, 0, sizeof(*z));
            z->name_sym = d->name_sym;
            if (d->selector_value_idx != GS_INVALID_U16)
            {
                const GsValueAst *sv;
                sv = &ast->values[d->selector_value_idx];
                if (sv->kind == GS_VAL_AXISSET)
                    z->axes = sv->u.axisset;
            }
            if (!gs_apply_decl_props(ast, binder, d, z, GS_SCOPE_ZONEDEF, diag))
                return 0;
        }
    }

    for (i = 0; i < ast->rule_count; ++i)
    {
        const GsRuleAst *r;
        gs_u16 start;
        gs_u16 jumps[GS_MAX_CONDS];
        gs_u16 jump_count;
        gs_u16 j;

        r = &ast->rules[i];

        if (mod->rule_count >= GS_MAX_RULES)
        {
            gs_diag_set(diag, r->line, 1, 326, "too many rules");
            return 0;
        }

        start = *ir_count;
        mod->rules[mod->rule_count].name_sym = r->name_sym;
        mod->rules[mod->rule_count].bc_off = start;

        if (!gs_compile_conditions(ast, st, r, ir, ir_count, jumps, &jump_count, diag))
            return 0;
        if (!gs_compile_effects(ast, st, binder, mod, r, ir, ir_count, diag))
            return 0;
        if (!gs_emit_ir(ir, ir_count, GS_IR_HALT, 0, 0, 0, 0, 0.0f, diag))
            return 0;

        for (j = 0; j < jump_count; ++j)
            ir[jumps[j]].a = *ir_count;

        mod->rules[mod->rule_count].bc_count = (gs_u16)(*ir_count - start);
        mod->rule_count = (gs_u16)(mod->rule_count + 1u);
    }

    return 1;
}
