#include "primitive2d_bridge89.h"

static void p2db89_zero(void *ptr, unsigned int n)
{
    unsigned char *b;
    unsigned int i;
    b = (unsigned char *)ptr;
    for (i = 0U; i < n; ++i) b[i] = 0U;
}

void p2db89_init(Primitive2DBridge89 *ctx)
{
    if (!ctx) return;
    p2db89_zero(ctx, (unsigned int)sizeof(*ctx));
}

void p2db89_set_provider(Primitive2DBridge89 *ctx, const P2DB89_DrawProvider *provider)
{
    if (!ctx) return;
    if (provider) ctx->provider = *provider;
    else p2db89_zero(&ctx->provider, (unsigned int)sizeof(ctx->provider));
}

void p2db89_transform_defaults(P2DB89_Transform *t)
{
    if (!t) return;
    t->x = 0;
    t->y = 0;
    t->width = 32;
    t->height = 32;
    t->rotation_turn = 0U;
}

void p2db89_style_defaults(P2DB89_Style *s)
{
    if (!s) return;
    s->color = 0xFFFFFFUL;
    s->stroke_width = 1;
    s->fill = 1U;
    s->stroke = 0U;
}

static P2DB89_Point p2db89_map(const P2DB89_Transform *t, p2d89_q14 qx, p2d89_q14 qy)
{
    P2DB89_Point p;
    p2d89_q14 sn;
    p2d89_q14 cs;
    p2d89_q14 rx;
    p2d89_q14 ry;
    p2db89_i32 cx;
    p2db89_i32 cy;
    p2d89_sincos_turn(t->rotation_turn, &sn, &cs);
    rx = (p2d89_q14)(p2d89_mul_q14(qx, cs) - p2d89_mul_q14(qy, sn));
    ry = (p2d89_q14)(p2d89_mul_q14(qx, sn) + p2d89_mul_q14(qy, cs));
    cx = t->x + t->width / 2;
    cy = t->y + t->height / 2;
    p.x = cx + ((p2db89_i32)rx * t->width) / (2 * P2D89_ONE);
    p.y = cy + ((p2db89_i32)ry * t->height) / (2 * P2D89_ONE);
    return p;
}

static int p2db89_add_point(Primitive2DBridge89 *ctx, P2DB89_Point p)
{
    if (ctx->point_count >= P2DB89_MAX_POINTS) return 0;
    ctx->points[ctx->point_count++] = p;
    return 1;
}

static int p2db89_begin_subpath(Primitive2DBridge89 *ctx, P2DB89_Point p)
{
    P2DB89_Subpath *s;
    if (ctx->subpath_count >= P2DB89_MAX_SUBPATHS) return 0;
    s = &ctx->subpaths[ctx->subpath_count++];
    s->first = ctx->point_count;
    s->count = 0U;
    s->closed = 0U;
    if (!p2db89_add_point(ctx, p)) return 0;
    s->count = 1U;
    return 1;
}

static int p2db89_append(Primitive2DBridge89 *ctx, P2DB89_Point p)
{
    if (ctx->subpath_count == 0U) return p2db89_begin_subpath(ctx, p);
    if (!p2db89_add_point(ctx, p)) return 0;
    ctx->subpaths[ctx->subpath_count - 1U].count++;
    return 1;
}

static P2DB89_Point p2db89_current(const Primitive2DBridge89 *ctx)
{
    P2DB89_Point p;
    p.x = 0;
    p.y = 0;
    if (ctx->point_count) p = ctx->points[ctx->point_count - 1U];
    return p;
}

static P2DB89_Point p2db89_lerp_quad(P2DB89_Point p0, P2DB89_Point p1,
                                      P2DB89_Point p2, int k, int n)
{
    P2DB89_Point p;
    int a;
    int b;
    int c;
    int den;
    a = (n - k) * (n - k);
    b = 2 * (n - k) * k;
    c = k * k;
    den = n * n;
    p.x = (a * p0.x + b * p1.x + c * p2.x) / den;
    p.y = (a * p0.y + b * p1.y + c * p2.y) / den;
    return p;
}

static P2DB89_Point p2db89_lerp_cubic(P2DB89_Point p0, P2DB89_Point p1,
                                       P2DB89_Point p2, P2DB89_Point p3,
                                       int k, int n)
{
    P2DB89_Point p;
    int a;
    int b;
    int c;
    int d;
    int den;
    int nk;
    nk = n - k;
    a = nk * nk * nk;
    b = 3 * nk * nk * k;
    c = 3 * nk * k * k;
    d = k * k * k;
    den = n * n * n;
    p.x = (a * p0.x + b * p1.x + c * p2.x + d * p3.x) / den;
    p.y = (a * p0.y + b * p1.y + c * p2.y + d * p3.y) / den;
    return p;
}

typedef struct P2DB89_Collector_s {
    Primitive2DBridge89 *ctx;
    const P2DB89_Transform *t;
} P2DB89_Collector;

static int p2db89_collect(void *user, const P2D89_Command *c)
{
    P2DB89_Collector *a;
    P2DB89_Point p0;
    P2DB89_Point p1;
    P2DB89_Point p2;
    P2DB89_Point p3;
    int k;
    a = (P2DB89_Collector *)user;
    if (!a || !c) return 0;
    if (c->opcode == P2D89_OP_POINT) {
        p1 = p2db89_map(a->t, c->x1, c->y1);
        return p2db89_begin_subpath(a->ctx, p1);
    }
    if (c->opcode == P2D89_OP_MOVE) {
        p1 = p2db89_map(a->t, c->x1, c->y1);
        return p2db89_begin_subpath(a->ctx, p1);
    }
    if (c->opcode == P2D89_OP_LINE) {
        p1 = p2db89_map(a->t, c->x1, c->y1);
        return p2db89_append(a->ctx, p1);
    }
    if (c->opcode == P2D89_OP_QUAD) {
        p0 = p2db89_current(a->ctx);
        p1 = p2db89_map(a->t, c->x1, c->y1);
        p2 = p2db89_map(a->t, c->x2, c->y2);
        for (k = 1; k <= P2DB89_CURVE_STEPS; ++k) {
            if (!p2db89_append(a->ctx, p2db89_lerp_quad(p0, p1, p2, k, P2DB89_CURVE_STEPS))) return 0;
        }
        return 1;
    }
    if (c->opcode == P2D89_OP_CUBIC) {
        p0 = p2db89_current(a->ctx);
        p1 = p2db89_map(a->t, c->x1, c->y1);
        p2 = p2db89_map(a->t, c->x2, c->y2);
        p3 = p2db89_map(a->t, c->x3, c->y3);
        for (k = 1; k <= P2DB89_CURVE_STEPS; ++k) {
            if (!p2db89_append(a->ctx, p2db89_lerp_cubic(p0, p1, p2, p3, k, P2DB89_CURVE_STEPS))) return 0;
        }
        return 1;
    }
    if (c->opcode == P2D89_OP_CLOSE) {
        if (a->ctx->subpath_count) a->ctx->subpaths[a->ctx->subpath_count - 1U].closed = 1U;
        return 1;
    }
    return 1;
}

static void p2db89_sort(p2db89_i32 *a, unsigned int n)
{
    unsigned int i;
    unsigned int j;
    p2db89_i32 v;
    for (i = 1U; i < n; ++i) {
        v = a[i];
        j = i;
        while (j > 0U && a[j - 1U] > v) {
            a[j] = a[j - 1U];
            --j;
        }
        a[j] = v;
    }
}

static void p2db89_fill(Primitive2DBridge89 *ctx, const P2DB89_Style *style)
{
    unsigned int s;
    unsigned int i;
    unsigned int n;
    int miny;
    int maxy;
    int y;
    P2DB89_Subpath *sp;
    P2DB89_Point a;
    P2DB89_Point b;
    int num;
    int den;
    if (!ctx->provider.fill_span) return;
    miny = 2147483647;
    maxy = -2147483647;
    for (s = 0U; s < ctx->subpath_count; ++s) {
        sp = &ctx->subpaths[s];
        if (!sp->closed || sp->count < 3U) continue;
        for (i = 0U; i < sp->count; ++i) {
            a = ctx->points[sp->first + i];
            if (a.y < miny) miny = a.y;
            if (a.y > maxy) maxy = a.y;
        }
    }
    if (miny > maxy) return;
    for (y = miny; y <= maxy; ++y) {
        n = 0U;
        for (s = 0U; s < ctx->subpath_count; ++s) {
            sp = &ctx->subpaths[s];
            if (!sp->closed || sp->count < 3U) continue;
            for (i = 0U; i < sp->count; ++i) {
                a = ctx->points[sp->first + i];
                b = ctx->points[sp->first + ((i + 1U) % sp->count)];
                if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                    if (n < P2DB89_MAX_INTERSECTIONS) {
                        den = b.y - a.y;
                        num = (y - a.y) * (b.x - a.x);
                        ctx->intersections[n++] = a.x + num / den;
                    }
                }
            }
        }
        p2db89_sort(ctx->intersections, n);
        for (i = 0U; i + 1U < n; i += 2U) {
            (void)ctx->provider.fill_span(ctx->provider.user, y,
                                          ctx->intersections[i], ctx->intersections[i + 1U],
                                          style->color);
        }
        if (y == 2147483647) break;
    }
}

static void p2db89_stroke(Primitive2DBridge89 *ctx, const P2DB89_Style *style)
{
    unsigned int s;
    unsigned int i;
    P2DB89_Subpath *sp;
    P2DB89_Point a;
    P2DB89_Point b;
    int w;
    w = style->stroke_width > 0 ? style->stroke_width : 1;
    for (s = 0U; s < ctx->subpath_count; ++s) {
        sp = &ctx->subpaths[s];
        if (sp->count == 1U) {
            a = ctx->points[sp->first];
            if (ctx->provider.draw_point) {
                (void)ctx->provider.draw_point(ctx->provider.user, a.x, a.y, style->color, w);
            }
            continue;
        }
        for (i = 0U; i + 1U < sp->count; ++i) {
            a = ctx->points[sp->first + i];
            b = ctx->points[sp->first + i + 1U];
            if (ctx->provider.draw_line) {
                (void)ctx->provider.draw_line(ctx->provider.user, a.x, a.y, b.x, b.y, style->color, w);
            }
        }
        if (sp->closed && sp->count > 2U && ctx->provider.draw_line) {
            a = ctx->points[sp->first + sp->count - 1U];
            b = ctx->points[sp->first];
            (void)ctx->provider.draw_line(ctx->provider.user, a.x, a.y, b.x, b.y, style->color, w);
        }
    }
}

int p2db89_draw_id(Primitive2DBridge89 *ctx, P2D89_ShapeId id,
                   const P2DB89_Transform *transform, const P2DB89_Style *style)
{
    P2DB89_Transform td;
    P2DB89_Style sd;
    P2DB89_Collector c;
    P2D89_Provider p;
    const P2D89_ShapeInfo *info;
    int ok;
    if (!ctx || id >= P2D89_SHAPE_COUNT) return 0;
    if (!transform) {
        p2db89_transform_defaults(&td);
        transform = &td;
    }
    if (!style) {
        p2db89_style_defaults(&sd);
        style = &sd;
    }
    ctx->point_count = 0U;
    ctx->subpath_count = 0U;
    info = p2d89_shape_info(id);
    c.ctx = ctx;
    c.t = transform;
    p.emit = p2db89_collect;
    p.user = &c;
    ok = p2d89_emit_shape(id, &p);
    if (!ok) return 0;
    if (style->fill && info && !(info->flags & P2D89_FLAG_STROKE_ONLY)) p2db89_fill(ctx, style);
    if (style->stroke || (info && (info->flags & P2D89_FLAG_STROKE_ONLY))) p2db89_stroke(ctx, style);
    return 1;
}

int p2db89_draw_name(Primitive2DBridge89 *ctx, const char *name,
                     const P2DB89_Transform *transform, const P2DB89_Style *style)
{
    P2D89_ShapeId id;
    if (!name) return 0;
    id = p2d89_find_shape(name);
    if (id >= P2D89_SHAPE_COUNT) return 0;
    return p2db89_draw_id(ctx, id, transform, style);
}
