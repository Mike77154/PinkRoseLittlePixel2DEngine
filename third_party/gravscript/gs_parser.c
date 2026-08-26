#include <string.h>
#include "gs_parser.h"

static const GsToken *gs_peek(GsParser *ps)
{
    if (ps->at >= ps->count)
        return &ps->tok[ps->count - 1u];
    return &ps->tok[ps->at];
}

static const GsToken *gs_prev(GsParser *ps)
{
    if (ps->at == 0u)
        return &ps->tok[0];
    return &ps->tok[ps->at - 1u];
}

static int gs_match(GsParser *ps, gs_u8 kind)
{
    if (gs_peek(ps)->kind == kind)
    {
        ps->at = (gs_u16)(ps->at + 1u);
        return 1;
    }
    return 0;
}

static int gs_expect(GsParser *ps, gs_u8 kind, const char *msg)
{
    if (!gs_match(ps, kind))
    {
        const GsToken *tk;
        tk = gs_peek(ps);
        gs_diag_set(ps->diag, tk->line, tk->col, 201, msg);
        return 0;
    }
    return 1;
}



static int gs_is_name_kind(gs_u8 kind)
{
    switch (kind)
    {
    case GS_TOK_ID:
    case GS_TOK_K_WORLD:
    case GS_TOK_K_MATERIAL:
    case GS_TOK_K_BODY:
    case GS_TOK_K_ZONE:
    case GS_TOK_K_RULE:
    case GS_TOK_K_WHEN:
    case GS_TOK_K_AND:
    case GS_TOK_K_CALL:
    case GS_TOK_K_ENTERS:
    case GS_TOK_K_EXITS:
        return 1;
    default:
        return 0;
    }
}

static int gs_match_name(GsParser *ps)
{
    if (gs_is_name_kind(gs_peek(ps)->kind))
    {
        ps->at = (gs_u16)(ps->at + 1u);
        return 1;
    }
    return 0;
}

static int gs_expect_name(GsParser *ps, const char *msg)
{
    if (!gs_match_name(ps))
    {
        const GsToken *tk;
        tk = gs_peek(ps);
        gs_diag_set(ps->diag, tk->line, tk->col, 201, msg);
        return 0;
    }
    return 1;
}

static int gs_parse_scalar(GsParser *ps, gs_f32 *out, const char *msg)
{
    if (gs_match(ps, GS_TOK_NUMBER))
    {
        *out = gs_prev(ps)->f32;
        return 1;
    }
    if (gs_match(ps, GS_TOK_MOD_SUB))
    {
        *out = -gs_prev(ps)->f32;
        return 1;
    }
    if (gs_match(ps, GS_TOK_MOD_ADD))
    {
        *out = gs_prev(ps)->f32;
        return 1;
    }

    gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 200, msg);
    return 0;
}

static gs_u16 gs_ast_add_value(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->value_count >= GS_MAX_VALUES)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 202, "value pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->value_count;
    ps->ast->value_count = (gs_u16)(ps->ast->value_count + 1u);
    memset(&ps->ast->values[idx], 0, sizeof(ps->ast->values[idx]));
    ps->ast->values[idx].unit_sym = GS_INVALID_U16;
    return idx;
}

static gs_u16 gs_ast_add_prop(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->prop_count >= GS_MAX_PROPS)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 203, "prop pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->prop_count;
    ps->ast->prop_count = (gs_u16)(ps->ast->prop_count + 1u);
    memset(&ps->ast->props[idx], 0, sizeof(ps->ast->props[idx]));
    ps->ast->props[idx].next = GS_INVALID_U16;
    return idx;
}

static gs_u16 gs_ast_add_decl(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->decl_count >= GS_MAX_DECLS)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 204, "decl pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->decl_count;
    ps->ast->decl_count = (gs_u16)(ps->ast->decl_count + 1u);
    memset(&ps->ast->decls[idx], 0, sizeof(ps->ast->decls[idx]));
    ps->ast->decls[idx].name_sym = GS_INVALID_U16;
    ps->ast->decls[idx].selector_value_idx = GS_INVALID_U16;
    ps->ast->decls[idx].first_prop = GS_INVALID_U16;
    return idx;
}

static gs_u16 gs_ast_add_cond(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->cond_count >= GS_MAX_CONDS)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 205, "cond pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->cond_count;
    ps->ast->cond_count = (gs_u16)(ps->ast->cond_count + 1u);
    memset(&ps->ast->conds[idx], 0, sizeof(ps->ast->conds[idx]));
    ps->ast->conds[idx].next = GS_INVALID_U16;
    ps->ast->conds[idx].rhs_value_idx = GS_INVALID_U16;
    ps->ast->conds[idx].tag_sym = GS_INVALID_U16;
    return idx;
}

static gs_u16 gs_ast_add_effect(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->effect_count >= GS_MAX_EFFECTS)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 206, "effect pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->effect_count;
    ps->ast->effect_count = (gs_u16)(ps->ast->effect_count + 1u);
    memset(&ps->ast->effects[idx], 0, sizeof(ps->ast->effects[idx]));
    ps->ast->effects[idx].next = GS_INVALID_U16;
    ps->ast->effects[idx].value_idx = GS_INVALID_U16;
    ps->ast->effects[idx].call_sym = GS_INVALID_U16;
    ps->ast->effects[idx].first_arg = GS_INVALID_U16;
    return idx;
}

static gs_u16 gs_ast_add_arg(GsParser *ps, gs_u16 value_idx)
{
    gs_u16 idx;
    if (ps->ast->arg_count >= GS_MAX_ARGS)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 207, "arg pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->arg_count;
    ps->ast->arg_count = (gs_u16)(ps->ast->arg_count + 1u);
    ps->ast->args[idx].value_idx = value_idx;
    return idx;
}

static gs_u16 gs_ast_add_rule(GsParser *ps)
{
    gs_u16 idx;
    if (ps->ast->rule_count >= GS_MAX_RULES)
    {
        gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 208, "rule pool overflow");
        return GS_INVALID_U16;
    }
    idx = ps->ast->rule_count;
    ps->ast->rule_count = (gs_u16)(ps->ast->rule_count + 1u);
    memset(&ps->ast->rules[idx], 0, sizeof(ps->ast->rules[idx]));
    ps->ast->rules[idx].first_cond = GS_INVALID_U16;
    ps->ast->rules[idx].first_eff = GS_INVALID_U16;
    return idx;
}

static int gs_parse_path(GsParser *ps, GsPathRef *out)
{
    gs_u16 first;
    gs_u8 count;

    if (!gs_expect_name(ps, "expected identifier"))
        return 0;

    first = ps->ast->path_seg_count;
    count = 0;

    do
    {
        if (ps->ast->path_seg_count >= GS_MAX_PATH_SEGS)
        {
            gs_diag_set(ps->diag, gs_prev(ps)->line, gs_prev(ps)->col, 209, "path pool overflow");
            return 0;
        }
        ps->ast->path_segs[ps->ast->path_seg_count].sym = gs_prev(ps)->sym;
        ps->ast->path_seg_count = (gs_u16)(ps->ast->path_seg_count + 1u);
        count = (gs_u8)(count + 1u);

        if (!gs_match(ps, GS_TOK_DOT))
            break;

        if (!gs_expect_name(ps, "expected identifier after '.'"))
            return 0;
    } while (1);

    out->first_seg = first;
    out->seg_count = count;
    return 1;
}

static int gs_parse_axisset_after_axis(GsParser *ps, gs_u16 axis_sym, gs_f32 lo, gs_f32 hi, gs_u16 *out_idx)
{
    gs_u16 idx;
    GsValueAst *v;

    idx = gs_ast_add_value(ps);
    if (idx == GS_INVALID_U16)
        return 0;

    v = &ps->ast->values[idx];
    v->kind = GS_VAL_AXISSET;
    v->u.axisset.count = 0;

    v->u.axisset.axis_sym[0] = axis_sym;
    v->u.axisset.lo[0] = lo;
    v->u.axisset.hi[0] = hi;
    v->u.axisset.count = 1;

    while (gs_match(ps, GS_TOK_COMMA))
    {
        gs_u8 n;
        n = v->u.axisset.count;
        if (n >= 3u)
        {
            gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 210, "too many axis ranges");
            return 0;
        }
        if (!gs_expect_name(ps, "expected axis name"))
            return 0;
        v->u.axisset.axis_sym[n] = gs_prev(ps)->sym;
        if (!gs_expect(ps, GS_TOK_COLON, "expected ':'"))
            return 0;
        if (!gs_parse_scalar(ps, &v->u.axisset.lo[n], "expected number"))
            return 0;
        if (!gs_expect(ps, GS_TOK_DOTDOT, "expected '..'"))
            return 0;
        if (!gs_parse_scalar(ps, &v->u.axisset.hi[n], "expected number"))
            return 0;
        v->u.axisset.count = (gs_u8)(n + 1u);
    }

    *out_idx = idx;
    return 1;
}

static int gs_parse_shape_literal(GsParser *ps, gs_u16 *out_idx)
{
    gs_u16 idx;
    GsValueAst *v;
    gs_u8 argc;

    idx = gs_ast_add_value(ps);
    if (idx == GS_INVALID_U16)
        return 0;

    v = &ps->ast->values[idx];
    v->kind = GS_VAL_SHAPE;
    argc = 0;

    if (!gs_expect(ps, GS_TOK_LPAREN, "expected '('"))
        return 0;

    if (!gs_parse_scalar(ps, &v->u.shape.a, "expected number"))
        return 0;
    argc = 1;

    if (gs_match(ps, GS_TOK_COMMA))
    {
        if (!gs_parse_scalar(ps, &v->u.shape.b, "expected number"))
            return 0;
        argc = 2;

        if (gs_match(ps, GS_TOK_COMMA))
        {
            if (!gs_parse_scalar(ps, &v->u.shape.c, "expected number"))
                return 0;
            argc = 3;
        }
    }

    if (!gs_expect(ps, GS_TOK_RPAREN, "expected ')'"))
        return 0;

    if (argc == 1u) v->u.shape.kind = GS_SHAPE_SPHERE;
    else if (argc == 2u) v->u.shape.kind = GS_SHAPE_CAPSULE;
    else v->u.shape.kind = GS_SHAPE_BOX;

    *out_idx = idx;
    return 1;
}

static int gs_parse_value(GsParser *ps, gs_u16 *out_idx)
{
    const GsToken *tk;
    gs_u16 idx;
    GsValueAst *v;

    tk = gs_peek(ps);

    if (tk->kind == GS_TOK_NUMBER || tk->kind == GS_TOK_MOD_SUB || tk->kind == GS_TOK_MOD_ADD)
    {
        gs_f32 n;
        if (!gs_parse_scalar(ps, &n, "expected number"))
            return 0;

        if (gs_match(ps, GS_TOK_DOTDOT))
        {
            gs_f32 hi;
            if (!gs_parse_scalar(ps, &hi, "expected range end"))
                return 0;
            idx = gs_ast_add_value(ps);
            if (idx == GS_INVALID_U16)
                return 0;
            v = &ps->ast->values[idx];
            v->kind = GS_VAL_RANGE;
            v->u.range.lo = n;
            v->u.range.hi = hi;
            *out_idx = idx;
            return 1;
        }

        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        v = &ps->ast->values[idx];
        v->kind = GS_VAL_F32;
        v->u.f32 = n;
        v->unit_sym = GS_INVALID_U16;
        v->unit_class = 0;

        if (gs_match(ps, GS_TOK_UNIT) || gs_match(ps, GS_TOK_ID))
            v->unit_sym = gs_prev(ps)->sym;

        *out_idx = idx;
        return 1;
    }

    if (gs_match(ps, GS_TOK_K_YES) || gs_match(ps, GS_TOK_K_ON))
    {
        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        ps->ast->values[idx].kind = GS_VAL_BOOL;
        ps->ast->values[idx].u.boolean = 1;
        *out_idx = idx;
        return 1;
    }

    if (gs_match(ps, GS_TOK_K_NO) || gs_match(ps, GS_TOK_K_OFF))
    {
        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        ps->ast->values[idx].kind = GS_VAL_BOOL;
        ps->ast->values[idx].u.boolean = 0;
        *out_idx = idx;
        return 1;
    }

    if (gs_match(ps, GS_TOK_K_AUTO))
    {
        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        ps->ast->values[idx].kind = GS_VAL_AUTO;
        *out_idx = idx;
        return 1;
    }

    if (gs_match(ps, GS_TOK_HASH))
    {
        if (!gs_expect(ps, GS_TOK_ID, "expected tag name"))
            return 0;
        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        ps->ast->values[idx].kind = GS_VAL_TAG;
        ps->ast->values[idx].u.sym = gs_prev(ps)->sym;
        *out_idx = idx;
        return 1;
    }

    if (gs_match(ps, GS_TOK_ID))
    {
        gs_u16 sym;
        sym = gs_prev(ps)->sym;

        if (gs_peek(ps)->kind == GS_TOK_LPAREN)
            return gs_parse_shape_literal(ps, out_idx);

        if (gs_match(ps, GS_TOK_COLON))
        {
            gs_f32 lo;
            gs_f32 hi;

            if (!gs_parse_scalar(ps, &lo, "expected number"))
                return 0;
            if (!gs_expect(ps, GS_TOK_DOTDOT, "expected '..'"))
                return 0;
            if (!gs_parse_scalar(ps, &hi, "expected number"))
                return 0;
            return gs_parse_axisset_after_axis(ps, sym, lo, hi, out_idx);
        }

        idx = gs_ast_add_value(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        ps->ast->values[idx].kind = GS_VAL_SYM;
        ps->ast->values[idx].u.sym = sym;
        *out_idx = idx;
        return 1;
    }

    gs_diag_set(ps->diag, tk->line, tk->col, 211, "expected value");
    return 0;
}

static int gs_parse_selector(GsParser *ps, gs_u16 *out_idx)
{
    if (!gs_expect_name(ps, "expected axis name"))
        return 0;
    if (gs_match(ps, GS_TOK_COLON))
    {
        gs_f32 lo;
        gs_f32 hi;
        gs_u16 axis_sym;

        axis_sym = ps->tok[ps->at - 2u].sym;
        if (!gs_parse_scalar(ps, &lo, "expected number"))
            return 0;
        if (!gs_expect(ps, GS_TOK_DOTDOT, "expected '..'"))
            return 0;
        if (!gs_parse_scalar(ps, &hi, "expected number"))
            return 0;

        return gs_parse_axisset_after_axis(ps, axis_sym, lo, hi, out_idx);
    }

    gs_diag_set(ps->diag, gs_prev(ps)->line, gs_prev(ps)->col, 212, "unsupported zone selector");
    return 0;
}

static int gs_parse_prop_block(GsParser *ps, gs_u16 *first_prop, gs_u16 *prop_count)
{
    gs_u16 first;
    gs_u16 prev;
    gs_u16 count;

    first = GS_INVALID_U16;
    prev = GS_INVALID_U16;
    count = 0;

    if (!gs_expect(ps, GS_TOK_NL, "expected newline"))
        return 0;
    if (!gs_expect(ps, GS_TOK_INDENT, "expected indented block"))
        return 0;

    while (gs_peek(ps)->kind != GS_TOK_DEDENT && gs_peek(ps)->kind != GS_TOK_EOF)
    {
        gs_u16 prop_idx;
        gs_u16 value_idx;

        if (gs_match(ps, GS_TOK_NL))
            continue;

        if (!gs_expect_name(ps, "expected property name"))
            return 0;
        prop_idx = gs_ast_add_prop(ps);
        if (prop_idx == GS_INVALID_U16)
            return 0;
        ps->ast->props[prop_idx].key_sym = gs_prev(ps)->sym;

        if (!gs_expect(ps, GS_TOK_COLON, "expected ':'"))
            return 0;
        if (!gs_parse_value(ps, &value_idx))
            return 0;
        ps->ast->props[prop_idx].value_idx = value_idx;

        if (!gs_expect(ps, GS_TOK_NL, "expected newline"))
            return 0;

        if (first == GS_INVALID_U16)
            first = prop_idx;
        if (prev != GS_INVALID_U16)
            ps->ast->props[prev].next = prop_idx;
        prev = prop_idx;
        count = (gs_u16)(count + 1u);
    }

    if (!gs_expect(ps, GS_TOK_DEDENT, "expected dedent"))
        return 0;

    *first_prop = first;
    *prop_count = count;
    return 1;
}

static int gs_parse_decl(GsParser *ps)
{
    gs_u16 idx;
    GsDeclAst *d;
    const GsToken *head;

    head = gs_peek(ps);

    if (gs_match(ps, GS_TOK_K_WORLD))
    {
        idx = gs_ast_add_decl(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        d = &ps->ast->decls[idx];
        d->kind = GS_DECL_WORLD;
        d->line = head->line;

        if (!gs_expect(ps, GS_TOK_COLON, "expected ':'"))
            return 0;

        return gs_parse_prop_block(ps, &d->first_prop, &d->prop_count);
    }

    if (gs_match(ps, GS_TOK_K_MATERIAL) || gs_match(ps, GS_TOK_K_BODY) || gs_match(ps, GS_TOK_K_ZONE))
    {
        gs_u8 keyword;
        keyword = gs_prev(ps)->kind;

        idx = gs_ast_add_decl(ps);
        if (idx == GS_INVALID_U16)
            return 0;
        d = &ps->ast->decls[idx];
        d->kind = (keyword == GS_TOK_K_MATERIAL) ? GS_DECL_MATERIAL :
                  (keyword == GS_TOK_K_BODY) ? GS_DECL_BODY : GS_DECL_ZONE;
        d->line = head->line;

        if (!gs_expect(ps, GS_TOK_ID, "expected name"))
            return 0;
        d->name_sym = gs_prev(ps)->sym;

        if (d->kind == GS_DECL_ZONE && gs_match(ps, GS_TOK_AT))
        {
            if (!gs_parse_selector(ps, &d->selector_value_idx))
                return 0;
        }

        if (!gs_expect(ps, GS_TOK_COLON, "expected ':'"))
            return 0;

        return gs_parse_prop_block(ps, &d->first_prop, &d->prop_count);
    }

    gs_diag_set(ps->diag, head->line, head->col, 213, "expected declaration");
    return 0;
}

static int gs_parse_cond_expr(GsParser *ps, gs_u16 *first_cond, gs_u16 *cond_count)
{
    gs_u16 first;
    gs_u16 prev;
    gs_u16 count;

    first = GS_INVALID_U16;
    prev = GS_INVALID_U16;
    count = 0;

    do
    {
        GsPathRef path;
        gs_u16 cond_idx;
        GsCondAst *c;

        if (!gs_parse_path(ps, &path))
            return 0;

        cond_idx = gs_ast_add_cond(ps);
        if (cond_idx == GS_INVALID_U16)
            return 0;
        c = &ps->ast->conds[cond_idx];
        c->lhs = path;

        if (gs_match(ps, GS_TOK_K_ENTERS))
        {
            c->kind = GS_COND_ENTER;
            if (!gs_expect(ps, GS_TOK_HASH, "expected '#'"))
                return 0;
            if (!gs_expect(ps, GS_TOK_ID, "expected tag"))
                return 0;
            c->tag_sym = gs_prev(ps)->sym;
        }
        else if (gs_match(ps, GS_TOK_K_EXITS))
        {
            c->kind = GS_COND_EXIT;
            if (!gs_expect(ps, GS_TOK_HASH, "expected '#'"))
                return 0;
            if (!gs_expect(ps, GS_TOK_ID, "expected tag"))
                return 0;
            c->tag_sym = gs_prev(ps)->sym;
        }
        else
        {
            c->kind = GS_COND_COMPARE;
            if (gs_match(ps, GS_TOK_EQEQ)) c->cmp = GS_CMP_EQ;
            else if (gs_match(ps, GS_TOK_NEQ)) c->cmp = GS_CMP_NE;
            else if (gs_match(ps, GS_TOK_LT)) c->cmp = GS_CMP_LT;
            else if (gs_match(ps, GS_TOK_LE)) c->cmp = GS_CMP_LE;
            else if (gs_match(ps, GS_TOK_GT)) c->cmp = GS_CMP_GT;
            else if (gs_match(ps, GS_TOK_GE)) c->cmp = GS_CMP_GE;
            else
            {
                gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 214, "expected comparison operator");
                return 0;
            }

            if (!gs_parse_value(ps, &c->rhs_value_idx))
                return 0;
        }

        if (first == GS_INVALID_U16)
            first = cond_idx;
        if (prev != GS_INVALID_U16)
            ps->ast->conds[prev].next = cond_idx;
        prev = cond_idx;
        count = (gs_u16)(count + 1u);
    } while (gs_match(ps, GS_TOK_K_AND));

    *first_cond = first;
    *cond_count = count;
    return 1;
}

static int gs_parse_effect_line(GsParser *ps, gs_u16 *eff_idx)
{
    gs_u16 idx;
    GsEffectAst *e;

    if (!gs_expect(ps, GS_TOK_ARROW, "expected '->'"))
        return 0;

    idx = gs_ast_add_effect(ps);
    if (idx == GS_INVALID_U16)
        return 0;
    e = &ps->ast->effects[idx];

    if (gs_match(ps, GS_TOK_K_CALL))
    {
        gs_u16 first_arg;
        gs_u8 argc;
        gs_u16 last_arg;

        e->kind = GS_EFF_CALL;
        first_arg = GS_INVALID_U16;
        last_arg = GS_INVALID_U16;
        argc = 0;

        if (!gs_expect(ps, GS_TOK_ID, "expected command name"))
            return 0;
        e->call_sym = gs_prev(ps)->sym;

        if (!gs_expect(ps, GS_TOK_LPAREN, "expected '('"))
            return 0;

        if (!gs_match(ps, GS_TOK_RPAREN))
        {
            do
            {
                gs_u16 value_idx;
                gs_u16 arg_idx;

                if (!gs_parse_value(ps, &value_idx))
                    return 0;
                arg_idx = gs_ast_add_arg(ps, value_idx);
                if (arg_idx == GS_INVALID_U16)
                    return 0;
                if (first_arg == GS_INVALID_U16)
                    first_arg = arg_idx;
                last_arg = arg_idx;
                (void)last_arg;
                argc = (gs_u8)(argc + 1u);
            } while (gs_match(ps, GS_TOK_COMMA));

            if (!gs_expect(ps, GS_TOK_RPAREN, "expected ')'"))
                return 0;
        }

        e->first_arg = first_arg;
        e->arg_count = argc;
    }
    else
    {
        gs_u16 value_idx;

        if (!gs_parse_path(ps, &e->target))
            return 0;

        if (gs_match(ps, GS_TOK_EQ))
        {
            e->kind = GS_EFF_SET;
            if (!gs_parse_value(ps, &value_idx))
                return 0;
            e->value_idx = value_idx;
        }
        else if (gs_match(ps, GS_TOK_MOD_ADD) || gs_match(ps, GS_TOK_MOD_SUB) ||
                 gs_match(ps, GS_TOK_MOD_MUL) || gs_match(ps, GS_TOK_MOD_DIV) ||
                 gs_match(ps, GS_TOK_MOD_NOISE))
        {
            value_idx = gs_ast_add_value(ps);
            if (value_idx == GS_INVALID_U16)
                return 0;
            ps->ast->values[value_idx].kind = GS_VAL_F32;
            ps->ast->values[value_idx].u.f32 = gs_prev(ps)->f32;
            e->value_idx = value_idx;

            switch (gs_prev(ps)->kind)
            {
            case GS_TOK_MOD_ADD: e->kind = GS_EFF_ADD; break;
            case GS_TOK_MOD_SUB: e->kind = GS_EFF_SUB; break;
            case GS_TOK_MOD_MUL: e->kind = GS_EFF_MUL; break;
            case GS_TOK_MOD_DIV: e->kind = GS_EFF_DIV; break;
            default:             e->kind = GS_EFF_NOISE; break;
            }
        }
        else
        {
            gs_diag_set(ps->diag, gs_peek(ps)->line, gs_peek(ps)->col, 215, "expected assignment expression");
            return 0;
        }
    }

    if (!gs_expect(ps, GS_TOK_NL, "expected newline"))
        return 0;

    *eff_idx = idx;
    return 1;
}

static int gs_parse_rule(GsParser *ps)
{
    gs_u16 rule_idx;
    GsRuleAst *r;
    gs_u16 prev_eff;
    gs_u16 eff_count;

    if (!gs_expect(ps, GS_TOK_K_RULE, "expected 'rule'"))
        return 0;

    rule_idx = gs_ast_add_rule(ps);
    if (rule_idx == GS_INVALID_U16)
        return 0;
    r = &ps->ast->rules[rule_idx];
    r->line = gs_prev(ps)->line;

    if (!gs_expect(ps, GS_TOK_ID, "expected rule name"))
        return 0;
    r->name_sym = gs_prev(ps)->sym;

    if (!gs_expect(ps, GS_TOK_COLON, "expected ':'"))
        return 0;
    if (!gs_expect(ps, GS_TOK_NL, "expected newline"))
        return 0;
    if (!gs_expect(ps, GS_TOK_INDENT, "expected indented block"))
        return 0;

    if (!gs_expect(ps, GS_TOK_K_WHEN, "expected 'when'"))
        return 0;
    if (!gs_parse_cond_expr(ps, &r->first_cond, &r->cond_count))
        return 0;
    if (!gs_expect(ps, GS_TOK_NL, "expected newline"))
        return 0;

    prev_eff = GS_INVALID_U16;
    eff_count = 0;
    while (gs_peek(ps)->kind == GS_TOK_ARROW || gs_peek(ps)->kind == GS_TOK_NL)
    {
        gs_u16 eff_idx;
        if (gs_match(ps, GS_TOK_NL))
            continue;
        if (!gs_parse_effect_line(ps, &eff_idx))
            return 0;
        if (r->first_eff == GS_INVALID_U16)
            r->first_eff = eff_idx;
        if (prev_eff != GS_INVALID_U16)
            ps->ast->effects[prev_eff].next = eff_idx;
        prev_eff = eff_idx;
        eff_count = (gs_u16)(eff_count + 1u);
    }
    r->eff_count = eff_count;

    if (!gs_expect(ps, GS_TOK_DEDENT, "expected dedent"))
        return 0;

    return 1;
}

void gs_parser_init(GsParser *ps, const GsToken *tok, gs_u16 count, GsAst *ast, GsDiag *diag)
{
    ps->tok = tok;
    ps->count = count;
    ps->at = 0;
    ps->ast = ast;
    ps->diag = diag;
    gs_ast_init(ast);
}

int gs_parse_module(GsParser *ps)
{
    while (gs_peek(ps)->kind != GS_TOK_EOF)
    {
        if (gs_match(ps, GS_TOK_NL))
            continue;

        if (gs_peek(ps)->kind == GS_TOK_K_RULE)
        {
            if (!gs_parse_rule(ps))
                return 0;
        }
        else
        {
            if (!gs_parse_decl(ps))
                return 0;
        }
    }

    return 1;
}
