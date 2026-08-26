#include "gr_apix.h"

#include <stdlib.h> /* malloc/realloc/free */
#include <string.h> /* memcpy/strlen */
#include <math.h>   /* sin/cos */
#include <limits.h> /* INT_MAX */

/* ---------------------------
   Helpers públicos pequeños
--------------------------- */

int gr_pixfmt_bytes_per_pixel(int fmt)
{
    switch (fmt)
    {
    case GR_PIXFMT_RGBA8888: return 4;
    case GR_PIXFMT_RGB565:   return 2;
    case GR_PIXFMT_INDEX8:   return 1;
    default: return 0;
    }
}

void gr_caps_init(GR_Caps *caps)
{
    if (!caps) return;
    memset(caps, 0, sizeof(*caps));
    caps->family = GR_BACKEND_FAMILY_UNKNOWN;
    caps->tile_w = 8;
    caps->tile_h = 8;
}

void gr_caps_make_framebuffer(GR_Caps *caps)
{
    if (!caps) return;
    gr_caps_init(caps);
    caps->family = GR_BACKEND_FAMILY_FRAMEBUFFER;
    caps->has_framebuffer = 1;

    caps->supports_textures = 1;
    caps->supports_text = 1;
    caps->supports_scissor = 1;

    caps->supports_alpha = 1;
    caps->supports_additive = 1;

    caps->supports_rotate = 1;
    caps->supports_scale = 1;
    caps->supports_affine = 1;

    caps->max_colors = 0;
    caps->max_tex_w = 0;
    caps->max_tex_h = 0;

    caps->max_sprites = 0;
    caps->max_sprites_per_scanline = 0;
    caps->vram_upload_budget_bytes_per_frame = 0;
}

void gr_caps_make_tile_ppu(GR_Caps *caps)
{
    if (!caps) return;
    gr_caps_init(caps);
    caps->family = GR_BACKEND_FAMILY_TILE_PPU;
    caps->has_tiles = 1;
    caps->has_oam_sprites = 1;

    /* por defecto, permitimos texturas como "fuente" para tiles/sprites */
    caps->supports_textures = 1;
    caps->supports_text = 1;
    caps->supports_scissor = 0;

    caps->supports_alpha = 0;
    caps->supports_additive = 0;

    caps->supports_rotate = 0;
    caps->supports_scale = 0;
    caps->supports_affine = 0;
}

void gr_caps_make_poly2d(GR_Caps *caps)
{
    if (!caps) return;
    gr_caps_init(caps);
    caps->family = GR_BACKEND_FAMILY_POLY2D;

    caps->supports_textures = 1;
    caps->supports_text = 1;
    caps->supports_scissor = 1;

    caps->supports_alpha = 1;
    caps->supports_additive = 1;

    caps->supports_rotate = 1;
    caps->supports_scale = 1;
    caps->supports_affine = 1;
}

/* ---------------------------
   Helpers internos
--------------------------- */

#ifndef GR_APIX_MAX
#define GR_APIX_MAX(a,b) ((a)>(b)?(a):(b))
#endif

static void *gr__def_alloc(void *user, size_t size) { (void)user; return malloc(size); }
static void *gr__def_realloc(void *user, void *ptr, size_t size) { (void)user; return realloc(ptr, size); }
static void  gr__def_free(void *user, void *ptr) { (void)user; free(ptr); }

typedef struct GR__Alloc {
    void *user;
    GR_AllocFn alloc;
    GR_ReallocFn realloc;
    GR_FreeFn free;
} GR__Alloc;

static GR__Alloc gr__allocator_from_public(const GR_Allocator *a)
{
    GR__Alloc out;
    if (a && a->alloc && a->realloc && a->free)
    {
        out.user = a->user;
        out.alloc = a->alloc;
        out.realloc = a->realloc;
        out.free = a->free;
    }
    else
    {
        out.user = 0;
        out.alloc = gr__def_alloc;
        out.realloc = gr__def_realloc;
        out.free = gr__def_free;
    }
    return out;
}

static int gr__checked_add_size(size_t a, size_t b, size_t *out)
{
    if (!out) return 0;
    if (a > (size_t)(~(size_t)0) - b) return 0;
    *out = a + b;
    return 1;
}

static size_t gr__align_up(size_t x, size_t a)
{
    size_t m = a - 1u;
    return (x + m) & ~m;
}

static int gr__transform_is_translation_only(const gr_num m[6])
{
    if (!m) return 1;
    if (m[0] != GR_FIXED_ONE) return 0;
    if (m[1] != 0) return 0;
    if (m[2] != 0) return 0;
    if (m[3] != GR_FIXED_ONE) return 0;
    return 1;
}

/* ---------------------------
   Contexto
--------------------------- */

struct GR_Context {
    gr_num width, height;

    GR_BackendSubmit submit;
    void *user_data;

    GR_BackendGetCaps get_caps;
    GR_Caps caps;

    GR_FallbackPolicy fallback_policy;

    GR_Command *cmds;
    int cmd_count;
    int cmd_capacity;

    unsigned char *arena;
    size_t arena_size;
    size_t arena_capacity;

    GR_Result last_error;

    int next_tex_id;

    GR__Alloc A;
};

const char *gr_result_string(GR_Result r)
{
    switch (r)
    {
    case GR_OK: return "GR_OK";
    case GR_ERR_BAD_ARGUMENT: return "GR_ERR_BAD_ARGUMENT";
    case GR_ERR_OUT_OF_MEMORY: return "GR_ERR_OUT_OF_MEMORY";
    case GR_ERR_OVERFLOW: return "GR_ERR_OVERFLOW";
    case GR_ERR_UNSUPPORTED: return "GR_ERR_UNSUPPORTED";
    default: return "GR_ERR_UNKNOWN";
    }
}

static void gr__set_error(GR_Context *ctx, GR_Result r)
{
    if (!ctx) return;
    if (ctx->last_error == GR_OK) ctx->last_error = r;
}

GR_Result gr_last_error(const GR_Context *ctx)
{
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    return ctx->last_error;
}

void gr_clear_error(GR_Context *ctx)
{
    if (!ctx) return;
    ctx->last_error = GR_OK;
}

gr_num gr_context_width(const GR_Context *ctx)
{
    return ctx ? ctx->width : 0;
}

gr_num gr_context_height(const GR_Context *ctx)
{
    return ctx ? ctx->height : 0;
}

GR_FallbackPolicy gr_get_fallback_policy(const GR_Context *ctx)
{
    if (!ctx) return GR_FALLBACK_STRICT;
    return ctx->fallback_policy;
}

GR_Result gr_set_fallback_policy(GR_Context *ctx, GR_FallbackPolicy p)
{
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (p != GR_FALLBACK_STRICT && p != GR_FALLBACK_BEST_EFFORT && p != GR_FALLBACK_AUTO)
        return GR_ERR_BAD_ARGUMENT;
    ctx->fallback_policy = p;
    return GR_OK;
}

GR_Result gr_get_caps(const GR_Context *ctx, GR_Caps *out_caps)
{
    if (!ctx || !out_caps) return GR_ERR_BAD_ARGUMENT;
    *out_caps = ctx->caps;
    return GR_OK;
}

GR_Result gr_context_set_caps(GR_Context *ctx, const GR_Caps *caps)
{
    if (!ctx || !caps) return GR_ERR_BAD_ARGUMENT;
    ctx->caps = *caps;
    return GR_OK;
}

GR_Result gr_refresh_caps(GR_Context *ctx)
{
    GR_Caps tmp;
    int ok;

    if (!ctx) return GR_ERR_BAD_ARGUMENT;

    if (!ctx->get_caps)
        return GR_ERR_UNSUPPORTED;

    gr_caps_init(&tmp);
    ok = ctx->get_caps(ctx->user_data, &tmp);
    if (!ok)
        return GR_ERR_UNSUPPORTED;

    ctx->caps = tmp;
    return GR_OK;
}

static void *gr__arena_alloc(GR_Context *ctx, size_t size)
{
    unsigned char *p;
    size_t aligned, needed;

    if (!ctx) return 0;

    /* Alineamos a 8 bytes para punteros/structs */
    aligned = gr__align_up(ctx->arena_size, 8u);

    if (!gr__checked_add_size(aligned, size, &needed))
    {
        gr__set_error(ctx, GR_ERR_OVERFLOW);
        return 0;
    }

    if (needed > ctx->arena_capacity)
    {
        size_t new_cap = ctx->arena_capacity ? ctx->arena_capacity : 4096u;
        void *new_ptr;

        while (new_cap < needed)
        {
            size_t doubled;
            if (!gr__checked_add_size(new_cap, new_cap, &doubled))
            {
                gr__set_error(ctx, GR_ERR_OVERFLOW);
                return 0;
            }
            new_cap = doubled;
        }

        new_ptr = ctx->A.realloc(ctx->A.user, ctx->arena, new_cap);
        if (!new_ptr)
        {
            gr__set_error(ctx, GR_ERR_OUT_OF_MEMORY);
            return 0;
        }

        ctx->arena = (unsigned char*)new_ptr;
        ctx->arena_capacity = new_cap;
    }

    p = ctx->arena + aligned;
    ctx->arena_size = needed;
    return p;
}

static GR_Result gr__ensure_cmd_capacity(GR_Context *ctx, int additional)
{
    int needed, new_cap;
    GR_Command *new_cmds;

    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (additional < 0) return GR_ERR_BAD_ARGUMENT;

    needed = ctx->cmd_count + additional;
    if (needed <= ctx->cmd_capacity) return GR_OK;

    new_cap = ctx->cmd_capacity ? ctx->cmd_capacity : 256;
    while (new_cap < needed)
    {
        int doubled = new_cap * 2;
        if (doubled < new_cap) return GR_ERR_OVERFLOW; /* overflow int */
        new_cap = doubled;
    }

    new_cmds = (GR_Command*)ctx->A.realloc(ctx->A.user, ctx->cmds, (size_t)new_cap * sizeof(GR_Command));
    if (!new_cmds) return GR_ERR_OUT_OF_MEMORY;

    ctx->cmds = new_cmds;
    ctx->cmd_capacity = new_cap;
    return GR_OK;
}

/* Copia robusta de payloads dinámicos */
static GR_Result gr__deepcopy_command(GR_Context *ctx, GR_Command *dst, const GR_Command *src)
{
    if (!ctx || !dst || !src) return GR_ERR_BAD_ARGUMENT;

    *dst = *src;

    if (src->type == GR_CMD_POLYGON)
    {
        const GR_Vertex *v = src->data.polygon.verts;
        int count = src->data.polygon.count;
        size_t bytes;
        GR_Vertex *mem;

        if (count < 0) return GR_ERR_BAD_ARGUMENT;
        if (count == 0) { dst->data.polygon.verts = 0; dst->data.polygon.count = 0; return GR_OK; }

        if (!v) return GR_ERR_BAD_ARGUMENT;

        bytes = (size_t)count * sizeof(GR_Vertex);
        mem = (GR_Vertex*)gr__arena_alloc(ctx, bytes);
        if (!mem) return ctx->last_error ? ctx->last_error : GR_ERR_OUT_OF_MEMORY;

        memcpy(mem, v, bytes);
        dst->data.polygon.verts = mem;
    }
    else if (src->type == GR_CMD_TEXT)
    {
        const char *t = src->data.text.text ? src->data.text.text : "";
        size_t len = strlen(t);
        char *mem = (char*)gr__arena_alloc(ctx, len + 1u);
        if (!mem) return ctx->last_error ? ctx->last_error : GR_ERR_OUT_OF_MEMORY;

        memcpy(mem, t, len + 1u);
        dst->data.text.text = mem;
    }
    else if (src->type == GR_CMD_TEX_CREATE)
    {
        if (src->data.tex_create.pixels && src->data.tex_create.bytes)
        {
            void *mem = gr__arena_alloc(ctx, src->data.tex_create.bytes);
            if (!mem) return ctx->last_error ? ctx->last_error : GR_ERR_OUT_OF_MEMORY;
            memcpy(mem, src->data.tex_create.pixels, src->data.tex_create.bytes);
            dst->data.tex_create.pixels = mem;
        }
        else
        {
            dst->data.tex_create.pixels = 0;
            dst->data.tex_create.bytes = 0;
        }
    }
    else if (src->type == GR_CMD_TEX_UPDATE)
    {
        if (src->data.tex_update.pixels && src->data.tex_update.bytes)
        {
            void *mem = gr__arena_alloc(ctx, src->data.tex_update.bytes);
            if (!mem) return ctx->last_error ? ctx->last_error : GR_ERR_OUT_OF_MEMORY;
            memcpy(mem, src->data.tex_update.pixels, src->data.tex_update.bytes);
            dst->data.tex_update.pixels = mem;
        }
        else
        {
            dst->data.tex_update.pixels = 0;
            dst->data.tex_update.bytes = 0;
        }
    }

    return GR_OK;
}

/* Fallback genérico (core) */
static GR_Result gr__coerce_or_drop(GR_Context *ctx, GR_Command *out, const GR_Command *in, int *drop)
{
    int mode;
    int supported;

    if (!ctx || !out || !in || !drop) return GR_ERR_BAD_ARGUMENT;

    *drop = 0;
    *out = *in;

    /* NOP siempre ok */
    if (in->type == GR_CMD_NOP)
        return GR_OK;

    /* Recursos: texturas */
    if (in->type == GR_CMD_TEX_CREATE || in->type == GR_CMD_TEX_UPDATE || in->type == GR_CMD_TEX_DESTROY)
    {
        supported = ctx->caps.supports_textures != 0;
        if (!supported)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;
            *drop = 1;
            return GR_OK;
        }
    }

    /* Scissor */
    if (in->type == GR_CMD_SET_SCISSOR || in->type == GR_CMD_CLEAR_SCISSOR)
    {
        supported = ctx->caps.supports_scissor != 0;
        if (!supported)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;
            *drop = 1;
            return GR_OK;
        }
    }

    /* Texto */
    if (in->type == GR_CMD_TEXT)
    {
        supported = ctx->caps.supports_text != 0;
        if (!supported)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;
            *drop = 1;
            return GR_OK;
        }
    }

    /* Sprite: si no hay texturas, degradamos a quad sólido */
    if (in->type == GR_CMD_SPRITE)
    {
        supported = ctx->caps.supports_textures != 0;
        if (!supported)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;

            out->type = GR_CMD_PRIMITIVE;
            out->data.primitive.prim = GR_PRIM_QUAD;
            out->data.primitive.filled = 1;
            out->data.primitive.v[0] = in->data.sprite.v[0];
            out->data.primitive.v[1] = in->data.sprite.v[1];
            out->data.primitive.v[2] = in->data.sprite.v[2];
            out->data.primitive.v[3] = in->data.sprite.v[3];
            /* color: homogenizamos */
            out->data.primitive.v[1].color = in->data.sprite.v[0].color;
            out->data.primitive.v[2].color = in->data.sprite.v[0].color;
            out->data.primitive.v[3].color = in->data.sprite.v[0].color;
        }
    }

    /* Blend: si no hay alpha/additive, degradamos */
    if (in->type == GR_CMD_SET_BLEND)
    {
        mode = in->data.blend.mode;

        if (mode == GR_BLEND_ADD && !ctx->caps.supports_additive)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;

            /* degradamos a alpha si se puede, si no, opaque */
            if (ctx->caps.supports_alpha)
                out->data.blend.mode = GR_BLEND_ALPHA;
            else
                out->data.blend.mode = GR_BLEND_OPAQUE;
        }
        else if (mode == GR_BLEND_ALPHA && !ctx->caps.supports_alpha)
        {
            if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                return GR_ERR_UNSUPPORTED;
            out->data.blend.mode = GR_BLEND_OPAQUE;
        }
    }

    /* Transform: si no hay affine, degradamos a translate-only */
    if (in->type == GR_CMD_SET_TRANSFORM)
    {
        if (!ctx->caps.supports_affine)
        {
            if (!gr__transform_is_translation_only(in->data.transform.m))
            {
                if (ctx->fallback_policy == GR_FALLBACK_STRICT)
                    return GR_ERR_UNSUPPORTED;

                /* mantenemos m4/m5 y forzamos identidad */
                out->data.transform.m[0] = GR_FIXED_ONE;
                out->data.transform.m[1] = 0;
                out->data.transform.m[2] = 0;
                out->data.transform.m[3] = GR_FIXED_ONE;
            }
        }
    }

    return GR_OK;
}

GR_Result gr_reserve_commands(GR_Context *ctx, int additional_cmds)
{
    GR_Result r;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    r = gr__ensure_cmd_capacity(ctx, additional_cmds);
    if (r != GR_OK) gr__set_error(ctx, r);
    return r;
}

GR_Result gr_reserve_arena(GR_Context *ctx, size_t additional_bytes)
{
    size_t aligned, needed;

    if (!ctx) return GR_ERR_BAD_ARGUMENT;

    aligned = gr__align_up(ctx->arena_size, 8u);
    if (!gr__checked_add_size(aligned, additional_bytes, &needed))
    {
        gr__set_error(ctx, GR_ERR_OVERFLOW);
        return GR_ERR_OVERFLOW;
    }

    if (needed <= ctx->arena_capacity) return GR_OK;

    /* forzamos crecimiento a needed */
    {
        size_t new_cap = ctx->arena_capacity ? ctx->arena_capacity : 4096u;
        void *new_ptr;

        while (new_cap < needed)
        {
            size_t doubled;
            if (!gr__checked_add_size(new_cap, new_cap, &doubled))
            {
                gr__set_error(ctx, GR_ERR_OVERFLOW);
                return GR_ERR_OVERFLOW;
            }
            new_cap = doubled;
        }

        new_ptr = ctx->A.realloc(ctx->A.user, ctx->arena, new_cap);
        if (!new_ptr)
        {
            gr__set_error(ctx, GR_ERR_OUT_OF_MEMORY);
            return GR_ERR_OUT_OF_MEMORY;
        }

        ctx->arena = (unsigned char*)new_ptr;
        ctx->arena_capacity = new_cap;
    }

    return GR_OK;
}

GR_Result gr_context_set_backend(GR_Context *ctx, GR_BackendSubmit submit, void *user_data)
{
    if (!ctx || !submit) return GR_ERR_BAD_ARGUMENT;
    ctx->submit = submit;
    ctx->user_data = user_data;
    ctx->get_caps = 0;
    gr_caps_make_framebuffer(&ctx->caps);
    return GR_OK;
}

GR_Result gr_context_set_backend_ex(GR_Context *ctx, GR_BackendSubmit submit, void *user_data, GR_BackendGetCaps get_caps, const GR_Caps *caps_override)
{
    if (!ctx || !submit) return GR_ERR_BAD_ARGUMENT;

    ctx->submit = submit;
    ctx->user_data = user_data;
    ctx->get_caps = get_caps;

    if (caps_override)
        ctx->caps = *caps_override;
    else if (get_caps)
        (void)gr_refresh_caps(ctx);
    else
        gr_caps_make_framebuffer(&ctx->caps);

    return GR_OK;
}

GR_Context *gr_create_context_ex(const GR_ContextConfig *cfg)
{
    GR_Context *ctx;
    GR__Alloc A;
    int cmd_cap;
    size_t arena_cap;
    GR_FallbackPolicy fp;

    if (!cfg || !cfg->submit) return 0;
    if (cfg->width <= 0 || cfg->height <= 0) return 0;

    A = gr__allocator_from_public(&cfg->allocator);

    ctx = (GR_Context*)A.alloc(A.user, sizeof(GR_Context));
    if (!ctx) return 0;

    ctx->width = cfg->width;
    ctx->height = cfg->height;
    ctx->submit = cfg->submit;
    ctx->user_data = cfg->user_data;

    ctx->get_caps = cfg->get_caps;

    gr_caps_make_framebuffer(&ctx->caps);
    if (cfg->caps)
        ctx->caps = *cfg->caps;
    else if (cfg->get_caps)
        (void)gr_refresh_caps(ctx);

    fp = cfg->fallback_policy;
    if (fp != GR_FALLBACK_STRICT && fp != GR_FALLBACK_BEST_EFFORT && fp != GR_FALLBACK_AUTO)
        fp = GR_FALLBACK_AUTO;
    ctx->fallback_policy = fp;

    ctx->cmd_count = 0;
    ctx->cmd_capacity = 0;
    ctx->cmds = 0;

    ctx->arena = 0;
    ctx->arena_size = 0;
    ctx->arena_capacity = 0;

    ctx->last_error = GR_OK;

    ctx->next_tex_id = 1;

    ctx->A = A;

    cmd_cap = (cfg->initial_cmd_capacity > 0) ? cfg->initial_cmd_capacity : 256;
    arena_cap = (cfg->initial_arena_capacity > 0) ? cfg->initial_arena_capacity : 4096u;

    ctx->cmds = (GR_Command*)A.alloc(A.user, (size_t)cmd_cap * sizeof(GR_Command));
    if (!ctx->cmds)
    {
        A.free(A.user, ctx);
        return 0;
    }
    ctx->cmd_capacity = cmd_cap;

    ctx->arena = (unsigned char*)A.alloc(A.user, arena_cap);
    if (!ctx->arena)
    {
        A.free(A.user, ctx->cmds);
        A.free(A.user, ctx);
        return 0;
    }
    ctx->arena_capacity = arena_cap;

    return ctx;
}

GR_Context *gr_create_context(gr_num w, gr_num h, GR_BackendSubmit submit, void *ud)
{
    GR_ContextConfig cfg;
    cfg.width = w;
    cfg.height = h;
    cfg.submit = submit;
    cfg.user_data = ud;

    cfg.get_caps = 0;
    cfg.caps = 0;
    cfg.fallback_policy = GR_FALLBACK_AUTO;

    cfg.initial_cmd_capacity = 256;
    cfg.initial_arena_capacity = 4096u;
    cfg.allocator.user = 0;
    cfg.allocator.alloc = 0;
    cfg.allocator.realloc = 0;
    cfg.allocator.free = 0;
    return gr_create_context_ex(&cfg);
}

void gr_destroy_context(GR_Context *ctx)
{
    if (!ctx) return;
    if (ctx->cmds) ctx->A.free(ctx->A.user, ctx->cmds);
    if (ctx->arena) ctx->A.free(ctx->A.user, ctx->arena);
    ctx->A.free(ctx->A.user, ctx);
}

GR_Result gr_submit_command(GR_Context *ctx, const GR_Command *cmd)
{
    GR_Result r;
    GR_Command tmp;
    int drop;
    GR_Command coerced;

    if (!ctx || !cmd) return GR_ERR_BAD_ARGUMENT;

    r = gr__ensure_cmd_capacity(ctx, 1);
    if (r != GR_OK)
    {
        gr__set_error(ctx, r);
        return r;
    }

    r = gr__coerce_or_drop(ctx, &coerced, cmd, &drop);
    if (r != GR_OK)
    {
        gr__set_error(ctx, r);
        return r;
    }
    if (drop)
        return GR_OK;

    r = gr__deepcopy_command(ctx, &tmp, &coerced);
    if (r != GR_OK)
    {
        gr__set_error(ctx, r);
        return r;
    }

    ctx->cmds[ctx->cmd_count++] = tmp;
    return GR_OK;
}

void gr_clear(GR_Context *ctx, GR_Color color)
{
    GR_Command cmd;
    if (!ctx) return;
    cmd.type = GR_CMD_CLEAR;
    cmd.data.clear.color = color;
    (void)gr_submit_command(ctx, &cmd);
}

void gr_draw_primitive(GR_Context *ctx, const GR_Command *cmd)
{
    if (!ctx || !cmd) return;
    (void)gr_submit_command(ctx, cmd);
}

void gr_present(GR_Context *ctx)
{
    int i;
    if (!ctx || !ctx->submit) return;

    for (i = 0; i < ctx->cmd_count; ++i)
        ctx->submit(ctx->user_data, &ctx->cmds[i]);

    ctx->cmd_count = 0;
    ctx->arena_size = 0;
}

/* ---------------------------
   Convenience commands (state)
--------------------------- */

GR_Result gr_set_layer(GR_Context *ctx, int layer)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_SET_LAYER;
    cmd.data.layer.layer = layer;
    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_set_blend(GR_Context *ctx, int mode)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_SET_BLEND;
    cmd.data.blend.mode = mode;
    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_set_transform(GR_Context *ctx, const gr_num m[6])
{
    GR_Command cmd;
    int i;
    if (!ctx || !m) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_SET_TRANSFORM;
    for (i = 0; i < 6; ++i) cmd.data.transform.m[i] = m[i];
    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_set_scissor(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_SET_SCISSOR;
    cmd.data.scissor.rect.x = x;
    cmd.data.scissor.rect.y = y;
    cmd.data.scissor.rect.w = w;
    cmd.data.scissor.rect.h = h;
    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_clear_scissor(GR_Context *ctx)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_CLEAR_SCISSOR;
    cmd.data.scissor.rect.x = 0;
    cmd.data.scissor.rect.y = 0;
    cmd.data.scissor.rect.w = 0;
    cmd.data.scissor.rect.h = 0;
    return gr_submit_command(ctx, &cmd);
}

/* ---------------------------
   Texturas (comandos)
--------------------------- */

GR_TexId gr_tex_create(GR_Context *ctx, gr_num width, gr_num height, int format, const void *pixels, int stride_bytes)
{
    GR_Command cmd;
    int bpp;
    size_t row_bytes;
    size_t total;
    GR_TexId id;

    if (!ctx) return 0;
    if (width <= 0 || height <= 0) { gr__set_error(ctx, GR_ERR_BAD_ARGUMENT); return 0; }

    bpp = gr_pixfmt_bytes_per_pixel(format);
    if (bpp <= 0) { gr__set_error(ctx, GR_ERR_BAD_ARGUMENT); return 0; }

    if (ctx->next_tex_id <= 0 || ctx->next_tex_id == INT_MAX)
    {
        gr__set_error(ctx, GR_ERR_OVERFLOW);
        return 0;
    }

    id = (GR_TexId)ctx->next_tex_id++;
    cmd.type = GR_CMD_TEX_CREATE;
    cmd.data.tex_create.tex_id = id;
    cmd.data.tex_create.width = width;
    cmd.data.tex_create.height = height;
    cmd.data.tex_create.format = format;

    row_bytes = (size_t)width * (size_t)bpp;
    if (stride_bytes <= 0) stride_bytes = (int)row_bytes;

    cmd.data.tex_create.stride_bytes = stride_bytes;

    total = 0;
    if (pixels)
    {
        if (!gr__checked_add_size((size_t)stride_bytes * (size_t)height, 0u, &total))
        {
            gr__set_error(ctx, GR_ERR_OVERFLOW);
            return 0;
        }
        cmd.data.tex_create.pixels = pixels;
        cmd.data.tex_create.bytes = total;
    }
    else
    {
        cmd.data.tex_create.pixels = 0;
        cmd.data.tex_create.bytes = 0;
    }

    if (gr_submit_command(ctx, &cmd) != GR_OK)
        return 0;

    return id;
}

GR_Result gr_tex_update(GR_Context *ctx, GR_TexId tex_id, gr_num x, gr_num y, gr_num w, gr_num h, int format, const void *pixels, int stride_bytes)
{
    GR_Command cmd;
    int bpp;
    size_t row_bytes;
    size_t total;

    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (tex_id <= 0) return GR_ERR_BAD_ARGUMENT;
    if (w <= 0 || h <= 0) return GR_ERR_BAD_ARGUMENT;
    if (!pixels) return GR_ERR_BAD_ARGUMENT;

    bpp = gr_pixfmt_bytes_per_pixel(format);
    if (bpp <= 0) return GR_ERR_BAD_ARGUMENT;

    row_bytes = (size_t)w * (size_t)bpp;
    if (stride_bytes <= 0) stride_bytes = (int)row_bytes;

    if (!gr__checked_add_size((size_t)stride_bytes * (size_t)h, 0u, &total))
    {
        gr__set_error(ctx, GR_ERR_OVERFLOW);
        return GR_ERR_OVERFLOW;
    }

    cmd.type = GR_CMD_TEX_UPDATE;
    cmd.data.tex_update.tex_id = tex_id;
    cmd.data.tex_update.x = x;
    cmd.data.tex_update.y = y;
    cmd.data.tex_update.w = w;
    cmd.data.tex_update.h = h;
    cmd.data.tex_update.format = format;
    cmd.data.tex_update.stride_bytes = stride_bytes;
    cmd.data.tex_update.pixels = pixels;
    cmd.data.tex_update.bytes = total;

    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_tex_destroy(GR_Context *ctx, GR_TexId tex_id)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (tex_id <= 0) return GR_ERR_BAD_ARGUMENT;

    cmd.type = GR_CMD_TEX_DESTROY;
    cmd.data.tex_destroy.tex_id = tex_id;
    return gr_submit_command(ctx, &cmd);
}

/* ---------------------------
   Matrices FIXED 16.16
--------------------------- */

void gr_transform_identity(gr_num m[6])
{
    if (!m) return;
    m[0] = GR_FIXED_ONE; m[1] = 0;
    m[2] = 0;          m[3] = GR_FIXED_ONE;
    m[4] = 0;          m[5] = 0;
}

void gr_transform_translate(gr_num m[6], gr_num tx, gr_num ty)
{
    if (!m) return;
    gr_transform_identity(m);
    m[4] = tx;
    m[5] = ty;
}

void gr_transform_scale(gr_num m[6], double sx, double sy)
{
    if (!m) return;
    gr_transform_identity(m);
    m[0] = (gr_num)(sx * (double)GR_FIXED_ONE);
    m[3] = (gr_num)(sy * (double)GR_FIXED_ONE);
}

void gr_transform_rotate(gr_num m[6], double radians)
{
    double c, s;
    if (!m) return;
    c = cos(radians);
    s = sin(radians);
    m[0] = (gr_num)( c * (double)GR_FIXED_ONE);
    m[1] = (gr_num)( s * (double)GR_FIXED_ONE);
    m[2] = (gr_num)(-s * (double)GR_FIXED_ONE);
    m[3] = (gr_num)( c * (double)GR_FIXED_ONE);
    m[4] = 0;
    m[5] = 0;
}

void gr_transform_mul(gr_num out[6], const gr_num a[6], const gr_num b[6])
{
    /* out = a*b */
    /* (a and b are 16.16, so multiplications need scale back) */
    double a0,a1,a2,a3,a4,a5;
    double b0,b1,b2,b3,b4,b5;
    double o0,o1,o2,o3,o4,o5;

    if (!out || !a || !b) return;

    a0 = a[0] / (double)GR_FIXED_ONE; a1 = a[1] / (double)GR_FIXED_ONE;
    a2 = a[2] / (double)GR_FIXED_ONE; a3 = a[3] / (double)GR_FIXED_ONE;
    a4 = a[4] / (double)GR_FIXED_ONE; a5 = a[5] / (double)GR_FIXED_ONE;

    b0 = b[0] / (double)GR_FIXED_ONE; b1 = b[1] / (double)GR_FIXED_ONE;
    b2 = b[2] / (double)GR_FIXED_ONE; b3 = b[3] / (double)GR_FIXED_ONE;
    b4 = b[4] / (double)GR_FIXED_ONE; b5 = b[5] / (double)GR_FIXED_ONE;

    o0 = a0*b0 + a2*b1;
    o1 = a1*b0 + a3*b1;

    o2 = a0*b2 + a2*b3;
    o3 = a1*b2 + a3*b3;

    o4 = a0*b4 + a2*b5 + a4;
    o5 = a1*b4 + a3*b5 + a5;

    out[0] = (gr_num)(o0 * (double)GR_FIXED_ONE);
    out[1] = (gr_num)(o1 * (double)GR_FIXED_ONE);
    out[2] = (gr_num)(o2 * (double)GR_FIXED_ONE);
    out[3] = (gr_num)(o3 * (double)GR_FIXED_ONE);
    out[4] = (gr_num)(o4 * (double)GR_FIXED_ONE);
    out[5] = (gr_num)(o5 * (double)GR_FIXED_ONE);
}

/* ---------------------------
   Immediate draw helpers
--------------------------- */

static GR_Result gr__push_prim2(GR_Context *ctx, GR_PrimitiveType prim, int filled,
                               gr_num x0, gr_num y0, gr_num x1, gr_num y1,
                               GR_Color color)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    cmd.type = GR_CMD_PRIMITIVE;
    cmd.data.primitive.prim = prim;
    cmd.data.primitive.filled = filled;

    cmd.data.primitive.v[0].x = x0; cmd.data.primitive.v[0].y = y0; cmd.data.primitive.v[0].z = 0;
    cmd.data.primitive.v[0].u = 0;  cmd.data.primitive.v[0].v = 0;
    cmd.data.primitive.v[0].color = color;

    cmd.data.primitive.v[1] = cmd.data.primitive.v[0];
    cmd.data.primitive.v[1].x = x1; cmd.data.primitive.v[1].y = y1;

    return gr_submit_command(ctx, &cmd);
}

static GR_Result gr__push_rect(GR_Context *ctx, int filled, gr_num x, gr_num y, gr_num w, gr_num h, GR_Color color)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;

    cmd.type = GR_CMD_PRIMITIVE;
    cmd.data.primitive.prim = GR_PRIM_RECT;
    cmd.data.primitive.filled = filled;

    cmd.data.primitive.v[0].x = x;     cmd.data.primitive.v[0].y = y;     cmd.data.primitive.v[0].z = 0;
    cmd.data.primitive.v[1].x = x + w; cmd.data.primitive.v[1].y = y;     cmd.data.primitive.v[1].z = 0;
    cmd.data.primitive.v[2].x = x + w; cmd.data.primitive.v[2].y = y + h; cmd.data.primitive.v[2].z = 0;
    cmd.data.primitive.v[3].x = x;     cmd.data.primitive.v[3].y = y + h; cmd.data.primitive.v[3].z = 0;

    cmd.data.primitive.v[0].color = color;
    cmd.data.primitive.v[1].color = color;
    cmd.data.primitive.v[2].color = color;
    cmd.data.primitive.v[3].color = color;

    return gr_submit_command(ctx, &cmd);
}

static GR_Result gr__push_circle(GR_Context *ctx, int filled, gr_num cx, gr_num cy, gr_num r, GR_Color color)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;

    cmd.type = GR_CMD_PRIMITIVE;
    cmd.data.primitive.prim = GR_PRIM_CIRCLE;
    cmd.data.primitive.filled = filled;

    /* usamos v[0] como centro y v[1].x como radio */
    cmd.data.primitive.v[0].x = cx; cmd.data.primitive.v[0].y = cy; cmd.data.primitive.v[0].z = 0;
    cmd.data.primitive.v[1].x = r;  cmd.data.primitive.v[1].y = 0;  cmd.data.primitive.v[1].z = 0;

    cmd.data.primitive.v[0].color = color;
    cmd.data.primitive.v[1].color = color;

    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_draw_line(GR_Context *ctx, gr_num x0, gr_num y0, gr_num x1, gr_num y1, GR_Color color)
{
    return gr__push_prim2(ctx, GR_PRIM_LINE, 0, x0, y0, x1, y1, color);
}

GR_Result gr_draw_rect(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h, GR_Color color)
{
    return gr__push_rect(ctx, 0, x, y, w, h, color);
}

GR_Result gr_fill_rect(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h, GR_Color color)
{
    return gr__push_rect(ctx, 1, x, y, w, h, color);
}

GR_Result gr_draw_circle(GR_Context *ctx, gr_num cx, gr_num cy, gr_num r, GR_Color color)
{
    return gr__push_circle(ctx, 0, cx, cy, r, color);
}

GR_Result gr_fill_circle(GR_Context *ctx, gr_num cx, gr_num cy, gr_num r, GR_Color color)
{
    return gr__push_circle(ctx, 1, cx, cy, r, color);
}

GR_Result gr_draw_polygon(GR_Context *ctx, const GR_Vertex *verts, int count)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (!verts || count <= 0) return GR_ERR_BAD_ARGUMENT;

    cmd.type = GR_CMD_POLYGON;
    cmd.data.polygon.verts = (GR_Vertex*)verts; /* gr_submit_command hace deep copy */
    cmd.data.polygon.count = count;

    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_draw_text(GR_Context *ctx, const char *text, gr_num x, gr_num y, GR_Color color)
{
    GR_Command cmd;
    if (!ctx) return GR_ERR_BAD_ARGUMENT;

    cmd.type = GR_CMD_TEXT;
    cmd.data.text.text = text ? text : "";
    cmd.data.text.x = x;
    cmd.data.text.y = y;
    cmd.data.text.color = color;

    return gr_submit_command(ctx, &cmd);
}

GR_Result gr_draw_sprite_ex(
    GR_Context *ctx, GR_TexId tex_id,
    gr_num dst_x, gr_num dst_y, gr_num dst_w, gr_num dst_h,
    gr_num src_x, gr_num src_y, gr_num src_w, gr_num src_h,
    GR_Color tint, int flags)
{
    GR_Command cmd;
    gr_num u0,u1,v0,v1;

    if (!ctx) return GR_ERR_BAD_ARGUMENT;
    if (tex_id <= 0) return GR_ERR_BAD_ARGUMENT;

    if (dst_w == 0 || dst_h == 0 || src_w == 0 || src_h == 0)
        return GR_ERR_BAD_ARGUMENT;

    u0 = src_x;
    u1 = src_x + src_w;
    v0 = src_y;
    v1 = src_y + src_h;

    if (flags & GR_SPRITE_FLIP_X)
    {
        gr_num t = u0; u0 = u1; u1 = t;
    }
    if (flags & GR_SPRITE_FLIP_Y)
    {
        gr_num t = v0; v0 = v1; v1 = t;
    }

    cmd.type = GR_CMD_SPRITE;
    cmd.data.sprite.tex_id = tex_id;

    cmd.data.sprite.v[0].x = dst_x;         cmd.data.sprite.v[0].y = dst_y;          cmd.data.sprite.v[0].z = 0;
    cmd.data.sprite.v[1].x = dst_x + dst_w; cmd.data.sprite.v[1].y = dst_y;          cmd.data.sprite.v[1].z = 0;
    cmd.data.sprite.v[2].x = dst_x + dst_w; cmd.data.sprite.v[2].y = dst_y + dst_h;  cmd.data.sprite.v[2].z = 0;
    cmd.data.sprite.v[3].x = dst_x;         cmd.data.sprite.v[3].y = dst_y + dst_h;  cmd.data.sprite.v[3].z = 0;

    cmd.data.sprite.v[0].u = u0; cmd.data.sprite.v[0].v = v0;
    cmd.data.sprite.v[1].u = u1; cmd.data.sprite.v[1].v = v0;
    cmd.data.sprite.v[2].u = u1; cmd.data.sprite.v[2].v = v1;
    cmd.data.sprite.v[3].u = u0; cmd.data.sprite.v[3].v = v1;

    cmd.data.sprite.v[0].color = tint;
    cmd.data.sprite.v[1].color = tint;
    cmd.data.sprite.v[2].color = tint;
    cmd.data.sprite.v[3].color = tint;

    return gr_submit_command(ctx, &cmd);
}
