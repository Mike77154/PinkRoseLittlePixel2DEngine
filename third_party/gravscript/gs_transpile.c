#include <stdio.h>
#include <string.h>
#include "gs_transpile.h"

typedef struct GsOutBuf
{
    char  *buf;
    gs_u32 cap;
    gs_u32 at;
} GsOutBuf;

static int gs_out_ch(GsOutBuf *o, char ch)
{
    if (o->at + 1u >= o->cap)
        return 0;
    o->buf[o->at++] = ch;
    o->buf[o->at] = '\0';
    return 1;
}

static int gs_out_str(GsOutBuf *o, const char *s)
{
    while (*s)
    {
        if (!gs_out_ch(o, *s++))
            return 0;
    }
    return 1;
}

static int gs_out_fmt_f32(GsOutBuf *o, gs_f32 v)
{
    char tmp[64];
    sprintf(tmp, "%.3f", (double)v);
    return gs_out_str(o, tmp);
}

static int gs_out_sym(GsOutBuf *o, GsSymtab *st, gs_u16 sym)
{
    return gs_out_str(o, gs_sym_cstr(st, sym));
}

static int gs_emit_value(GsOutBuf *o, const GsValueAst *v, GsSymtab *st)
{
    gs_u8 i;

    switch (v->kind)
    {
    case GS_VAL_F32:
        if (!gs_out_fmt_f32(o, v->u.f32)) return 0;
        if (v->unit_sym != GS_INVALID_U16)
        {
            if (!gs_out_ch(o, ' ')) return 0;
            if (!gs_out_sym(o, st, v->unit_sym)) return 0;
        }
        return 1;

    case GS_VAL_BOOL:
        return gs_out_str(o, v->u.boolean ? "yes" : "no");

    case GS_VAL_SYM:
        return gs_out_sym(o, st, v->u.sym);

    case GS_VAL_TAG:
        if (!gs_out_ch(o, '#')) return 0;
        return gs_out_sym(o, st, v->u.sym);

    case GS_VAL_RANGE:
        if (!gs_out_fmt_f32(o, v->u.range.lo)) return 0;
        if (!gs_out_str(o, "..")) return 0;
        return gs_out_fmt_f32(o, v->u.range.hi);

    case GS_VAL_AXISSET:
        for (i = 0; i < v->u.axisset.count; ++i)
        {
            if (i > 0u)
            {
                if (!gs_out_str(o, ", ")) return 0;
            }
            if (!gs_out_sym(o, st, v->u.axisset.axis_sym[i])) return 0;
            if (!gs_out_ch(o, ':')) return 0;
            if (!gs_out_fmt_f32(o, v->u.axisset.lo[i])) return 0;
            if (!gs_out_str(o, "..")) return 0;
            if (!gs_out_fmt_f32(o, v->u.axisset.hi[i])) return 0;
        }
        return 1;

    case GS_VAL_SHAPE:
        if (v->u.shape.kind == GS_SHAPE_BOX)
        {
            if (!gs_out_str(o, "box(")) return 0;
            if (!gs_out_fmt_f32(o, v->u.shape.a)) return 0;
            if (!gs_out_str(o, ", ")) return 0;
            if (!gs_out_fmt_f32(o, v->u.shape.b)) return 0;
            if (!gs_out_str(o, ", ")) return 0;
            if (!gs_out_fmt_f32(o, v->u.shape.c)) return 0;
            return gs_out_ch(o, ')');
        }
        if (v->u.shape.kind == GS_SHAPE_CAPSULE)
        {
            if (!gs_out_str(o, "capsule(")) return 0;
            if (!gs_out_fmt_f32(o, v->u.shape.a)) return 0;
            if (!gs_out_str(o, ", ")) return 0;
            if (!gs_out_fmt_f32(o, v->u.shape.b)) return 0;
            return gs_out_ch(o, ')');
        }
        if (!gs_out_str(o, "sphere(")) return 0;
        if (!gs_out_fmt_f32(o, v->u.shape.a)) return 0;
        return gs_out_ch(o, ')');

    case GS_VAL_AUTO:
        return gs_out_str(o, "auto");

    default:
        return gs_out_str(o, "<?>");
    }
}

static int gs_emit_path(GsOutBuf *o, const GsAst *ast, GsPathRef path, GsSymtab *st)
{
    gs_u8 i;
    for (i = 0; i < path.seg_count; ++i)
    {
        if (i > 0u)
        {
            if (!gs_out_ch(o, '.')) return 0;
        }
        if (!gs_out_sym(o, st, ast->path_segs[path.first_seg + i].sym)) return 0;
    }
    return 1;
}

int gs_transpile_canonical(const GsAst *ast, GsSymtab *st, char *out, gs_u32 cap, gs_u32 *used, GsDiag *diag)
{
    GsOutBuf o;
    gs_u16 i;

    gs_diag_clear(diag);
    o.buf = out;
    o.cap = cap;
    o.at = 0;
    if (cap == 0u)
        return 0;
    o.buf[0] = '\0';

    for (i = 0; i < ast->decl_count; ++i)
    {
        const GsDeclAst *d;
        gs_u16 p;

        d = &ast->decls[i];
        if (d->kind == GS_DECL_WORLD)
        {
            if (!gs_out_str(&o, "world:\n")) return 0;
        }
        else if (d->kind == GS_DECL_MATERIAL)
        {
            if (!gs_out_str(&o, "material ")) return 0;
            if (!gs_out_sym(&o, st, d->name_sym)) return 0;
            if (!gs_out_str(&o, ":\n")) return 0;
        }
        else if (d->kind == GS_DECL_BODY)
        {
            if (!gs_out_str(&o, "body ")) return 0;
            if (!gs_out_sym(&o, st, d->name_sym)) return 0;
            if (!gs_out_str(&o, ":\n")) return 0;
        }
        else
        {
            if (!gs_out_str(&o, "zone ")) return 0;
            if (!gs_out_sym(&o, st, d->name_sym)) return 0;
            if (d->selector_value_idx != GS_INVALID_U16)
            {
                if (!gs_out_str(&o, " @ ")) return 0;
                if (!gs_emit_value(&o, &ast->values[d->selector_value_idx], st)) return 0;
            }
            if (!gs_out_str(&o, ":\n")) return 0;
        }

        p = d->first_prop;
        while (p != GS_INVALID_U16)
        {
            if (!gs_out_str(&o, "    ")) return 0;
            if (!gs_out_sym(&o, st, ast->props[p].key_sym)) return 0;
            if (!gs_out_str(&o, ": ")) return 0;
            if (!gs_emit_value(&o, &ast->values[ast->props[p].value_idx], st)) return 0;
            if (!gs_out_ch(&o, '\n')) return 0;
            p = ast->props[p].next;
        }
        if (!gs_out_ch(&o, '\n')) return 0;
    }

    for (i = 0; i < ast->rule_count; ++i)
    {
        const GsRuleAst *r;
        gs_u16 c;
        gs_u16 e;
        gs_u16 first;

        r = &ast->rules[i];
        if (!gs_out_str(&o, "rule ")) return 0;
        if (!gs_out_sym(&o, st, r->name_sym)) return 0;
        if (!gs_out_str(&o, ":\n    when ")) return 0;

        c = r->first_cond;
        first = 1;
        while (c != GS_INVALID_U16)
        {
            const GsCondAst *cond;
            cond = &ast->conds[c];

            if (!first)
            {
                if (!gs_out_str(&o, " and ")) return 0;
            }
            first = 0;

            if (!gs_emit_path(&o, ast, cond->lhs, st)) return 0;

            if (cond->kind == GS_COND_ENTER)
            {
                if (!gs_out_str(&o, " enters #")) return 0;
                if (!gs_out_sym(&o, st, cond->tag_sym)) return 0;
            }
            else if (cond->kind == GS_COND_EXIT)
            {
                if (!gs_out_str(&o, " exits #")) return 0;
                if (!gs_out_sym(&o, st, cond->tag_sym)) return 0;
            }
            else
            {
                const char *cmp;
                if (cond->cmp == GS_CMP_EQ) cmp = " == ";
                else if (cond->cmp == GS_CMP_NE) cmp = " != ";
                else if (cond->cmp == GS_CMP_LT) cmp = " < ";
                else if (cond->cmp == GS_CMP_LE) cmp = " <= ";
                else if (cond->cmp == GS_CMP_GT) cmp = " > ";
                else cmp = " >= ";

                if (!gs_out_str(&o, cmp)) return 0;
                if (!gs_emit_value(&o, &ast->values[cond->rhs_value_idx], st)) return 0;
            }

            c = cond->next;
        }
        if (!gs_out_ch(&o, '\n')) return 0;

        e = r->first_eff;
        while (e != GS_INVALID_U16)
        {
            const GsEffectAst *eff;
            eff = &ast->effects[e];

            if (!gs_out_str(&o, "    -> ")) return 0;
            if (eff->kind == GS_EFF_CALL)
            {
                gs_u8 ai;
                if (!gs_out_str(&o, "call ")) return 0;
                if (!gs_out_sym(&o, st, eff->call_sym)) return 0;
                if (!gs_out_ch(&o, '(')) return 0;
                for (ai = 0; ai < eff->arg_count; ++ai)
                {
                    if (ai > 0u)
                    {
                        if (!gs_out_str(&o, ", ")) return 0;
                    }
                    if (!gs_emit_value(&o, &ast->values[ast->args[eff->first_arg + ai].value_idx], st)) return 0;
                }
                if (!gs_out_ch(&o, ')')) return 0;
            }
            else
            {
                if (!gs_emit_path(&o, ast, eff->target, st)) return 0;
                if (eff->kind == GS_EFF_SET) { if (!gs_out_str(&o, " = ")) return 0; }
                else if (eff->kind == GS_EFF_ADD) { if (!gs_out_ch(&o, ' ')) return 0; if (!gs_out_str(&o, "+")) return 0; }
                else if (eff->kind == GS_EFF_SUB) { if (!gs_out_ch(&o, ' ')) return 0; if (!gs_out_str(&o, "-")) return 0; }
                else if (eff->kind == GS_EFF_MUL) { if (!gs_out_ch(&o, ' ')) return 0; if (!gs_out_str(&o, "x")) return 0; }
                else if (eff->kind == GS_EFF_DIV) { if (!gs_out_ch(&o, ' ')) return 0; if (!gs_out_str(&o, "/")) return 0; }
                else { if (!gs_out_ch(&o, ' ')) return 0; if (!gs_out_str(&o, "~")) return 0; }

                if (eff->kind != GS_EFF_SET)
                {
                    if (!gs_emit_value(&o, &ast->values[eff->value_idx], st)) return 0;
                }
                else
                {
                    if (!gs_emit_value(&o, &ast->values[eff->value_idx], st)) return 0;
                }
            }
            if (!gs_out_ch(&o, '\n')) return 0;
            e = eff->next;
        }
        if (!gs_out_ch(&o, '\n')) return 0;
    }

    *used = o.at;
    return 1;
}

int gs_transpile_c_header(const GsModule *mod, GsSymtab *st, char *out, gs_u32 cap, gs_u32 *used, GsDiag *diag)
{
    GsOutBuf o;
    gs_u16 i;
    char tmp[128];

    gs_diag_clear(diag);
    o.buf = out;
    o.cap = cap;
    o.at = 0;
    if (cap == 0u)
        return 0;
    o.buf[0] = '\0';

    if (!gs_out_str(&o, "/* generated GravScript module */\n")) return 0;
    if (!gs_out_str(&o, "static const GsInstr g_module_bc[] =\n{\n")) return 0;

    for (i = 0; i < mod->bc_count; ++i)
    {
        sprintf(tmp, "    { %u, %u, %u, %u, %u, %.3ff },\n",
                (unsigned)mod->bc[i].op,
                (unsigned)mod->bc[i].scope,
                (unsigned)mod->bc[i].a,
                (unsigned)mod->bc[i].b,
                (unsigned)mod->bc[i].c,
                (double)mod->bc[i].imm);
        if (!gs_out_str(&o, tmp)) return 0;
    }
    if (!gs_out_str(&o, "};\n\n")) return 0;

    if (!gs_out_str(&o, "/* rules */\n")) return 0;
    for (i = 0; i < mod->rule_count; ++i)
    {
        if (!gs_out_str(&o, "/* ")) return 0;
        if (!gs_out_sym(&o, st, mod->rules[i].name_sym)) return 0;
        if (!gs_out_str(&o, " */\n")) return 0;
    }

    *used = o.at;
    return 1;
}
