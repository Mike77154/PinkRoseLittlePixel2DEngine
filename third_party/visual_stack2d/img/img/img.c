/* img.c - Visual source abstraction + raster pipeline core */

#include "img.h"

#include <string.h>

static int img_surface_is_valid(const IMG_Surface *surface)
{
    if (!surface)
        return 0;
    if (!surface->pixels)
        return 0;
    if (surface->width == 0 || surface->height == 0)
        return 0;
    if (img_bytes_per_pixel(surface->format) == 0)
        return 0;
    if (surface->pitch < img_min_pitch(surface->width, surface->format))
        return 0;
    return 1;
}

static unsigned char img_luma(unsigned char r,
                              unsigned char g,
                              unsigned char b)
{
    unsigned long y;

    y = ((unsigned long)r * 77UL) +
        ((unsigned long)g * 150UL) +
        ((unsigned long)b * 29UL);
    return (unsigned char)(y >> 8);
}

static unsigned char img_scale_5_to_8(unsigned int v)
{
    return (unsigned char)((v * 255U + 15U) / 31U);
}

static unsigned char img_scale_6_to_8(unsigned int v)
{
    return (unsigned char)((v * 255U + 31U) / 63U);
}

static unsigned int img_scale_8_to_5(unsigned char v)
{
    return (unsigned int)(((unsigned int)v * 31U + 127U) / 255U);
}

static unsigned int img_scale_8_to_6(unsigned char v)
{
    return (unsigned int)(((unsigned int)v * 63U + 127U) / 255U);
}

static unsigned char *img_pixel_ptr(const IMG_Surface *surface, int x, int y)
{
    unsigned char *base;
    unsigned short bpp;

    base = (unsigned char *)surface->pixels;
    bpp = img_bytes_per_pixel(surface->format);
    return base + ((unsigned long)y * surface->pitch) +
           ((unsigned long)x * (unsigned long)bpp);
}

static unsigned long img_blend_rgba(unsigned long dst_rgba,
                                    unsigned long src_rgba)
{
    unsigned long sr;
    unsigned long sg;
    unsigned long sb;
    unsigned long sa;
    unsigned long dr;
    unsigned long dg;
    unsigned long db;
    unsigned long da;
    unsigned long inv;
    unsigned long out_r;
    unsigned long out_g;
    unsigned long out_b;
    unsigned long out_a;

    sa = (unsigned long)IMG_RGBA_A(src_rgba);
    if (sa >= 255UL)
        return src_rgba;
    if (sa == 0UL)
        return dst_rgba;

    sr = (unsigned long)IMG_RGBA_R(src_rgba);
    sg = (unsigned long)IMG_RGBA_G(src_rgba);
    sb = (unsigned long)IMG_RGBA_B(src_rgba);
    dr = (unsigned long)IMG_RGBA_R(dst_rgba);
    dg = (unsigned long)IMG_RGBA_G(dst_rgba);
    db = (unsigned long)IMG_RGBA_B(dst_rgba);
    da = (unsigned long)IMG_RGBA_A(dst_rgba);

    inv = 255UL - sa;

    out_r = (sr * sa + dr * inv + 127UL) / 255UL;
    out_g = (sg * sa + dg * inv + 127UL) / 255UL;
    out_b = (sb * sa + db * inv + 127UL) / 255UL;
    out_a = sa + ((da * inv + 127UL) / 255UL);
    if (out_a > 255UL)
        out_a = 255UL;

    return IMG_RGBA(out_r, out_g, out_b, out_a);
}

static void img_unpack_pixel(const IMG_Surface *surface,
                             const unsigned char *src,
                             unsigned long *rgba_out)
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    unsigned int px;
    unsigned int idx;
    const unsigned char *palette;

    r = 0;
    g = 0;
    b = 0;
    a = 255;

    switch (surface->format)
    {
        case IMG_FMT_INDEXED8:
            idx = (unsigned int)src[0];
            palette = (const unsigned char *)surface->palette;
            if (palette)
            {
                palette = palette + (idx * 4U);
                r = palette[0];
                g = palette[1];
                b = palette[2];
                a = palette[3];
            }
            else
            {
                r = (unsigned char)idx;
                g = (unsigned char)idx;
                b = (unsigned char)idx;
            }
            break;

        case IMG_FMT_GRAY8:
            r = src[0];
            g = src[0];
            b = src[0];
            break;

        case IMG_FMT_RGB565:
            px = (unsigned int)src[0] | ((unsigned int)src[1] << 8);
            r = img_scale_5_to_8((px >> 11) & 31U);
            g = img_scale_6_to_8((px >> 5) & 63U);
            b = img_scale_5_to_8(px & 31U);
            break;

        case IMG_FMT_RGB888:
            r = src[0];
            g = src[1];
            b = src[2];
            break;

        case IMG_FMT_BGR888:
            b = src[0];
            g = src[1];
            r = src[2];
            break;

        case IMG_FMT_RGBA8888:
            r = src[0];
            g = src[1];
            b = src[2];
            a = src[3];
            break;

        case IMG_FMT_BGRA8888:
            b = src[0];
            g = src[1];
            r = src[2];
            a = src[3];
            break;

        case IMG_FMT_ARGB8888:
            a = src[0];
            r = src[1];
            g = src[2];
            b = src[3];
            break;

        default:
            break;
    }

    *rgba_out = IMG_RGBA(r, g, b, a);
}

static void img_pack_pixel(const IMG_Surface *surface,
                           unsigned char *dst,
                           unsigned long rgba)
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    unsigned int px;

    r = IMG_RGBA_R(rgba);
    g = IMG_RGBA_G(rgba);
    b = IMG_RGBA_B(rgba);
    a = IMG_RGBA_A(rgba);

    switch (surface->format)
    {
        case IMG_FMT_INDEXED8:
            dst[0] = img_luma(r, g, b);
            break;

        case IMG_FMT_GRAY8:
            dst[0] = img_luma(r, g, b);
            break;

        case IMG_FMT_RGB565:
            px = (img_scale_8_to_5(r) << 11) |
                 (img_scale_8_to_6(g) << 5) |
                 (img_scale_8_to_5(b));
            dst[0] = (unsigned char)(px & 0xFFU);
            dst[1] = (unsigned char)((px >> 8) & 0xFFU);
            break;

        case IMG_FMT_RGB888:
            dst[0] = r;
            dst[1] = g;
            dst[2] = b;
            break;

        case IMG_FMT_BGR888:
            dst[0] = b;
            dst[1] = g;
            dst[2] = r;
            break;

        case IMG_FMT_RGBA8888:
            dst[0] = r;
            dst[1] = g;
            dst[2] = b;
            dst[3] = a;
            break;

        case IMG_FMT_BGRA8888:
            dst[0] = b;
            dst[1] = g;
            dst[2] = r;
            dst[3] = a;
            break;

        case IMG_FMT_ARGB8888:
            dst[0] = a;
            dst[1] = r;
            dst[2] = g;
            dst[3] = b;
            break;

        default:
            break;
    }
}

unsigned short img_bytes_per_pixel(IMG_PixelFormat format)
{
    switch (format)
    {
        case IMG_FMT_INDEXED8:
        case IMG_FMT_GRAY8:
            return 1;

        case IMG_FMT_RGB565:
            return 2;

        case IMG_FMT_RGB888:
        case IMG_FMT_BGR888:
            return 3;

        case IMG_FMT_RGBA8888:
        case IMG_FMT_BGRA8888:
        case IMG_FMT_ARGB8888:
            return 4;

        default:
            return 0;
    }
}

unsigned long img_min_pitch(unsigned short width, IMG_PixelFormat format)
{
    return (unsigned long)width * (unsigned long)img_bytes_per_pixel(format);
}

unsigned long img_surface_required_size(unsigned short width,
                                        unsigned short height,
                                        IMG_PixelFormat format,
                                        unsigned long pitch)
{
    unsigned long min_pitch;

    min_pitch = img_min_pitch(width, format);
    if (min_pitch == 0UL)
        return 0UL;

    if (pitch == 0UL)
        pitch = min_pitch;

    if (pitch < min_pitch)
        return 0UL;

    return pitch * (unsigned long)height;
}

void img_rect_make(IMG_Rect *rect, int x, int y,
                   unsigned short w, unsigned short h)
{
    if (!rect)
        return;
    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
}

void img_surface_reset(IMG_Surface *surface)
{
    if (!surface)
        return;

    surface->width = 0;
    surface->height = 0;
    surface->format = IMG_FMT_UNKNOWN;
    surface->pixels = 0;
    surface->pitch = 0UL;
    surface->palette = 0;
    surface->userdata = 0;
    surface->flags = 0UL;
}

int img_surface_wrap(IMG_Surface *out,
                     unsigned short width,
                     unsigned short height,
                     IMG_PixelFormat format,
                     void *pixels,
                     unsigned long pitch,
                     void *palette,
                     void *userdata)
{
    unsigned long min_pitch;

    if (!out || !pixels)
        return IMG_ERR_INVALID;
    if (width == 0 || height == 0)
        return IMG_ERR_INVALID;

    min_pitch = img_min_pitch(width, format);
    if (min_pitch == 0UL)
        return IMG_ERR_UNSUPPORTED;

    if (pitch == 0UL)
        pitch = min_pitch;
    if (pitch < min_pitch)
        return IMG_ERR_TOO_SMALL;

    out->width = width;
    out->height = height;
    out->format = format;
    out->pixels = pixels;
    out->pitch = pitch;
    out->palette = palette;
    out->userdata = userdata;
    out->flags = 0UL;

    return IMG_OK;
}

int img_surface_bind(IMG_Surface *out,
                     void *pixel_buffer,
                     unsigned long pixel_buffer_size,
                     unsigned short width,
                     unsigned short height,
                     IMG_PixelFormat format,
                     void *palette,
                     void *userdata)
{
    unsigned long need;
    unsigned long pitch;

    if (!out || !pixel_buffer)
        return IMG_ERR_INVALID;

    pitch = img_min_pitch(width, format);
    need = img_surface_required_size(width, height, format, pitch);
    if (need == 0UL)
        return IMG_ERR_UNSUPPORTED;
    if (pixel_buffer_size < need)
        return IMG_ERR_TOO_SMALL;

    return img_surface_wrap(out, width, height, format,
                            pixel_buffer, pitch, palette, userdata);
}

int img_surface_copy(IMG_Surface *out,
                     void *pixel_buffer,
                     unsigned long pixel_buffer_size,
                     const IMG_Surface *src)
{
    return img_convert(out, pixel_buffer, pixel_buffer_size,
                       src ? src->format : IMG_FMT_UNKNOWN, src);
}

int img_read_pixel(const IMG_Surface *surface,
                   int x,
                   int y,
                   unsigned long *rgba_out)
{
    unsigned char *ptr;

    if (!rgba_out)
        return IMG_ERR_INVALID;
    if (!img_surface_is_valid(surface))
        return IMG_ERR_INVALID;
    if (x < 0 || y < 0)
        return IMG_ERR_RANGE;
    if (x >= (int)surface->width || y >= (int)surface->height)
        return IMG_ERR_RANGE;

    ptr = img_pixel_ptr(surface, x, y);
    img_unpack_pixel(surface, ptr, rgba_out);
    return IMG_OK;
}

int img_write_pixel(IMG_Surface *surface,
                    int x,
                    int y,
                    unsigned long rgba,
                    IMG_BlendMode mode)
{
    unsigned char *ptr;
    unsigned long dst_rgba;

    if (!img_surface_is_valid(surface))
        return IMG_ERR_INVALID;
    if (x < 0 || y < 0)
        return IMG_ERR_RANGE;
    if (x >= (int)surface->width || y >= (int)surface->height)
        return IMG_ERR_RANGE;

    ptr = img_pixel_ptr(surface, x, y);

    if (mode == IMG_BLEND_ALPHA)
    {
        img_unpack_pixel(surface, ptr, &dst_rgba);
        rgba = img_blend_rgba(dst_rgba, rgba);
    }

    img_pack_pixel(surface, ptr, rgba);
    return IMG_OK;
}

void img_source_reset(IMG_Source *src)
{
    if (!src)
        return;

    src->kind = IMG_SOURCE_NONE;
    src->hint = IMG_HINT_ANY;
    src->data = 0;
    src->size = 0UL;
    src->read = 0;
    src->read_user = 0;
    src->width = 0;
    src->height = 0;
    src->format = IMG_FMT_UNKNOWN;
    src->pixels = 0;
    src->pitch = 0UL;
    src->palette = 0;
    src->userdata = 0;
}

int img_source_from_encoded_memory(IMG_Source *src,
                                   const void *data,
                                   unsigned long size,
                                   IMG_FormatHint hint)
{
    if (!src || !data || size == 0UL)
        return IMG_ERR_INVALID;

    img_source_reset(src);
    src->kind = IMG_SOURCE_ENCODED_MEMORY;
    src->hint = hint;
    src->data = data;
    src->size = size;
    return IMG_OK;
}

int img_source_from_callback(IMG_Source *src,
                             IMG_ReadFn read,
                             unsigned long total_size,
                             IMG_FormatHint hint,
                             void *user)
{
    if (!src || !read)
        return IMG_ERR_INVALID;

    img_source_reset(src);
    src->kind = IMG_SOURCE_READ_CALLBACK;
    src->hint = hint;
    src->read = read;
    src->read_user = user;
    src->size = total_size;
    return IMG_OK;
}

int img_source_from_raw_pixels(IMG_Source *src,
                               unsigned short width,
                               unsigned short height,
                               IMG_PixelFormat format,
                               void *pixels,
                               unsigned long pitch,
                               void *palette,
                               void *userdata)
{
    unsigned long min_pitch;

    if (!src || !pixels)
        return IMG_ERR_INVALID;
    if (width == 0 || height == 0)
        return IMG_ERR_INVALID;

    min_pitch = img_min_pitch(width, format);
    if (min_pitch == 0UL)
        return IMG_ERR_UNSUPPORTED;
    if (pitch == 0UL)
        pitch = min_pitch;
    if (pitch < min_pitch)
        return IMG_ERR_TOO_SMALL;

    img_source_reset(src);
    src->kind = IMG_SOURCE_RAW_PIXELS;
    src->hint = IMG_HINT_RAW;
    src->width = width;
    src->height = height;
    src->format = format;
    src->pixels = pixels;
    src->pitch = pitch;
    src->palette = palette;
    src->userdata = userdata;
    return IMG_OK;
}

int img_source_from_surface(IMG_Source *src,
                            const IMG_Surface *surface)
{
    if (!surface)
        return IMG_ERR_INVALID;
    if (!img_surface_is_valid(surface))
        return IMG_ERR_INVALID;

    return img_source_from_raw_pixels(src,
                                      surface->width,
                                      surface->height,
                                      surface->format,
                                      surface->pixels,
                                      surface->pitch,
                                      surface->palette,
                                      surface->userdata);
}

unsigned long img_source_read(const IMG_Source *src,
                              void *dst,
                              unsigned long offset,
                              unsigned long size)
{
    unsigned long available;
    unsigned char *out;
    const unsigned char *in;

    if (!src || size == 0UL)
        return 0UL;

    switch (src->kind)
    {
        case IMG_SOURCE_ENCODED_MEMORY:
            if (offset >= src->size)
                return 0UL;
            available = src->size - offset;
            if (size > available)
                size = available;
            if (!dst)
                return size;
            out = (unsigned char *)dst;
            in = (const unsigned char *)src->data + offset;
            memcpy(out, in, (size_t)size);
            return size;

        case IMG_SOURCE_READ_CALLBACK:
            return src->read(dst, offset, size, src->read_user);

        default:
            return 0UL;
    }
}

void img_pipeline_init(IMG_Pipeline *pipeline)
{
    int i;

    if (!pipeline)
        return;

    pipeline->loader_count = 0;
    for (i = 0; i < IMG_MAX_LOADERS; ++i)
    {
        pipeline->loaders[i].load = 0;
        pipeline->loaders[i].name = 0;
        pipeline->loaders[i].hint = IMG_HINT_ANY;
        pipeline->loaders[i].source_mask = 0UL;
    }
}

int img_pipeline_register_loader(IMG_Pipeline *pipeline,
                                 IMG_LoadFn fn,
                                 const char *name,
                                 IMG_FormatHint hint,
                                 unsigned long source_mask)
{
    int i;

    if (!pipeline || !fn)
        return IMG_ERR_INVALID;

    if (pipeline->loader_count >= IMG_MAX_LOADERS)
        return IMG_ERR_NO_MEMORY;

    if (source_mask == 0UL)
    {
        source_mask = IMG_SOURCE_MASK(IMG_SOURCE_ENCODED_MEMORY) |
                      IMG_SOURCE_MASK(IMG_SOURCE_READ_CALLBACK);
    }

    i = pipeline->loader_count;
    pipeline->loaders[i].load = fn;
    pipeline->loaders[i].name = name;
    pipeline->loaders[i].hint = hint;
    pipeline->loaders[i].source_mask = source_mask;
    pipeline->loader_count = pipeline->loader_count + 1;

    return IMG_OK;
}

int img_pipeline_load(IMG_Pipeline *pipeline,
                      IMG_Surface *out,
                      void *pixel_buffer,
                      unsigned long pixel_buffer_size,
                      const IMG_Source *src,
                      void *user)
{
    int i;
    int result;
    int last_error;
    IMG_Loader *loader;
    unsigned long source_bit;

    if (!out || !src)
        return IMG_ERR_INVALID;

    img_surface_reset(out);

    if (src->kind == IMG_SOURCE_RAW_PIXELS)
    {
        return img_surface_wrap(out,
                                src->width,
                                src->height,
                                src->format,
                                src->pixels,
                                src->pitch,
                                src->palette,
                                src->userdata);
    }

    if (!pipeline)
        return IMG_ERR_UNSUPPORTED;
    if (pipeline->loader_count <= 0)
        return IMG_ERR_UNSUPPORTED;

    source_bit = IMG_SOURCE_MASK(src->kind);
    last_error = IMG_ERR_UNSUPPORTED;

    if (src->hint != IMG_HINT_ANY)
    {
        for (i = 0; i < pipeline->loader_count; ++i)
        {
            loader = &pipeline->loaders[i];
            if (!loader->load)
                continue;
            if ((loader->source_mask & source_bit) == 0UL)
                continue;
            if (!(loader->hint == src->hint || loader->hint == IMG_HINT_ANY))
                continue;

            result = loader->load(out, pixel_buffer, pixel_buffer_size, src, user);
            if (result == IMG_OK)
                return IMG_OK;
            if (result != IMG_ERR_UNSUPPORTED)
                last_error = result;
        }
    }

    for (i = 0; i < pipeline->loader_count; ++i)
    {
        loader = &pipeline->loaders[i];
        if (!loader->load)
            continue;
        if ((loader->source_mask & source_bit) == 0UL)
            continue;

        result = loader->load(out, pixel_buffer, pixel_buffer_size, src, user);
        if (result == IMG_OK)
            return IMG_OK;
        if (result != IMG_ERR_UNSUPPORTED)
            last_error = result;
    }

    return last_error;
}

int img_clear(IMG_Surface *dst, unsigned long rgba)
{
    return img_fill_rect(dst, 0, rgba);
}

int img_fill_rect(IMG_Surface *dst,
                  const IMG_Rect *rect,
                  unsigned long rgba)
{
    int x0;
    int y0;
    int w;
    int h;
    int x;
    int y;

    if (!img_surface_is_valid(dst))
        return IMG_ERR_INVALID;

    if (rect)
    {
        x0 = rect->x;
        y0 = rect->y;
        w = (int)rect->w;
        h = (int)rect->h;
    }
    else
    {
        x0 = 0;
        y0 = 0;
        w = (int)dst->width;
        h = (int)dst->height;
    }

    if (w <= 0 || h <= 0)
        return IMG_OK;

    if (x0 < 0)
    {
        w += x0;
        x0 = 0;
    }
    if (y0 < 0)
    {
        h += y0;
        y0 = 0;
    }
    if (x0 >= (int)dst->width || y0 >= (int)dst->height)
        return IMG_OK;
    if (x0 + w > (int)dst->width)
        w = (int)dst->width - x0;
    if (y0 + h > (int)dst->height)
        h = (int)dst->height - y0;
    if (w <= 0 || h <= 0)
        return IMG_OK;

    for (y = 0; y < h; ++y)
    {
        for (x = 0; x < w; ++x)
        {
            img_write_pixel(dst, x0 + x, y0 + y, rgba, IMG_BLEND_COPY);
        }
    }

    return IMG_OK;
}

int img_blit(IMG_Surface *dst,
             int dst_x,
             int dst_y,
             const IMG_Surface *src,
             const IMG_Rect *src_rect,
             IMG_BlendMode mode)
{
    int sx;
    int sy;
    int w;
    int h;
    int x;
    int y;
    unsigned short bpp;
    unsigned char *src_row;
    unsigned char *dst_row;
    unsigned long rgba;

    if (!img_surface_is_valid(dst) || !img_surface_is_valid(src))
        return IMG_ERR_INVALID;

    if (src_rect)
    {
        sx = src_rect->x;
        sy = src_rect->y;
        w = (int)src_rect->w;
        h = (int)src_rect->h;
    }
    else
    {
        sx = 0;
        sy = 0;
        w = (int)src->width;
        h = (int)src->height;
    }

    if (w <= 0 || h <= 0)
        return IMG_OK;

    if (sx < 0)
    {
        dst_x -= sx;
        w += sx;
        sx = 0;
    }
    if (sy < 0)
    {
        dst_y -= sy;
        h += sy;
        sy = 0;
    }
    if (sx >= (int)src->width || sy >= (int)src->height)
        return IMG_OK;
    if (sx + w > (int)src->width)
        w = (int)src->width - sx;
    if (sy + h > (int)src->height)
        h = (int)src->height - sy;

    if (dst_x < 0)
    {
        sx -= dst_x;
        w += dst_x;
        dst_x = 0;
    }
    if (dst_y < 0)
    {
        sy -= dst_y;
        h += dst_y;
        dst_y = 0;
    }
    if (dst_x >= (int)dst->width || dst_y >= (int)dst->height)
        return IMG_OK;
    if (dst_x + w > (int)dst->width)
        w = (int)dst->width - dst_x;
    if (dst_y + h > (int)dst->height)
        h = (int)dst->height - dst_y;

    if (w <= 0 || h <= 0)
        return IMG_OK;

    if (mode == IMG_BLEND_COPY && src->format == dst->format)
    {
        bpp = img_bytes_per_pixel(src->format);
        src_row = img_pixel_ptr(src, sx, sy);
        dst_row = img_pixel_ptr(dst, dst_x, dst_y);
        for (y = 0; y < h; ++y)
        {
            memmove(dst_row, src_row, (size_t)((unsigned long)w * (unsigned long)bpp));
            src_row += src->pitch;
            dst_row += dst->pitch;
        }
        return IMG_OK;
    }

    for (y = 0; y < h; ++y)
    {
        for (x = 0; x < w; ++x)
        {
            img_read_pixel(src, sx + x, sy + y, &rgba);
            img_write_pixel(dst, dst_x + x, dst_y + y, rgba, mode);
        }
    }

    return IMG_OK;
}

int img_scale_nearest(IMG_Surface *dst,
                      const IMG_Rect *dst_rect,
                      const IMG_Surface *src,
                      const IMG_Rect *src_rect,
                      IMG_BlendMode mode)
{
    int dx0;
    int dy0;
    int dw;
    int dh;
    int sx0;
    int sy0;
    int sw;
    int sh;
    int x;
    int y;
    IMG_Fixed step_x;
    IMG_Fixed step_y;
    IMG_Fixed src_x_fp;
    IMG_Fixed src_y_fp;
    unsigned long rgba;

    if (!img_surface_is_valid(dst) || !img_surface_is_valid(src))
        return IMG_ERR_INVALID;

    if (dst_rect)
    {
        dx0 = dst_rect->x;
        dy0 = dst_rect->y;
        dw = (int)dst_rect->w;
        dh = (int)dst_rect->h;
    }
    else
    {
        dx0 = 0;
        dy0 = 0;
        dw = (int)dst->width;
        dh = (int)dst->height;
    }

    if (src_rect)
    {
        sx0 = src_rect->x;
        sy0 = src_rect->y;
        sw = (int)src_rect->w;
        sh = (int)src_rect->h;
    }
    else
    {
        sx0 = 0;
        sy0 = 0;
        sw = (int)src->width;
        sh = (int)src->height;
    }

    if (dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0)
        return IMG_OK;

    if (sx0 < 0 || sy0 < 0)
        return IMG_ERR_RANGE;
    if (sx0 + sw > (int)src->width || sy0 + sh > (int)src->height)
        return IMG_ERR_RANGE;

    step_x = (IMG_Fixed)(((long)sw << IMG_FIXED_SHIFT) / (long)dw);
    step_y = (IMG_Fixed)(((long)sh << IMG_FIXED_SHIFT) / (long)dh);
    src_x_fp = 0;
    src_y_fp = 0;

    if (dx0 < 0)
    {
        src_x_fp = (IMG_Fixed)((long)(-dx0) * step_x);
        dw += dx0;
        dx0 = 0;
    }
    if (dy0 < 0)
    {
        src_y_fp = (IMG_Fixed)((long)(-dy0) * step_y);
        dh += dy0;
        dy0 = 0;
    }
    if (dx0 >= (int)dst->width || dy0 >= (int)dst->height)
        return IMG_OK;
    if (dx0 + dw > (int)dst->width)
        dw = (int)dst->width - dx0;
    if (dy0 + dh > (int)dst->height)
        dh = (int)dst->height - dy0;
    if (dw <= 0 || dh <= 0)
        return IMG_OK;

    for (y = 0; y < dh; ++y)
    {
        IMG_Fixed row_x_fp;
        int src_y;

        src_y = sy0 + IMG_FIXED_TO_INT(src_y_fp);
        if (src_y >= sy0 + sh)
            src_y = sy0 + sh - 1;

        row_x_fp = src_x_fp;
        for (x = 0; x < dw; ++x)
        {
            int src_x;

            src_x = sx0 + IMG_FIXED_TO_INT(row_x_fp);
            if (src_x >= sx0 + sw)
                src_x = sx0 + sw - 1;

            img_read_pixel(src, src_x, src_y, &rgba);
            img_write_pixel(dst, dx0 + x, dy0 + y, rgba, mode);
            row_x_fp = (IMG_Fixed)(row_x_fp + step_x);
        }

        src_y_fp = (IMG_Fixed)(src_y_fp + step_y);
    }

    return IMG_OK;
}

int img_convert(IMG_Surface *out,
                void *pixel_buffer,
                unsigned long pixel_buffer_size,
                IMG_PixelFormat dst_format,
                const IMG_Surface *src)
{
    unsigned long need;
    int x;
    int y;
    unsigned long rgba;
    int result;

    if (!out || !pixel_buffer || !src)
        return IMG_ERR_INVALID;
    if (!img_surface_is_valid(src))
        return IMG_ERR_INVALID;

    need = img_surface_required_size(src->width,
                                     src->height,
                                     dst_format,
                                     img_min_pitch(src->width, dst_format));
    if (need == 0UL)
        return IMG_ERR_UNSUPPORTED;
    if (pixel_buffer_size < need)
        return IMG_ERR_TOO_SMALL;

    result = img_surface_bind(out,
                              pixel_buffer,
                              pixel_buffer_size,
                              src->width,
                              src->height,
                              dst_format,
                              src->palette,
                              src->userdata);
    if (result != IMG_OK)
        return result;

    if (src->format == dst_format)
    {
        for (y = 0; y < (int)src->height; ++y)
        {
            memmove((unsigned char *)out->pixels + ((unsigned long)y * out->pitch),
                    (unsigned char *)src->pixels + ((unsigned long)y * src->pitch),
                    (size_t)img_min_pitch(src->width, src->format));
        }
        return IMG_OK;
    }

    for (y = 0; y < (int)src->height; ++y)
    {
        for (x = 0; x < (int)src->width; ++x)
        {
            img_read_pixel(src, x, y, &rgba);
            img_write_pixel(out, x, y, rgba, IMG_BLEND_COPY);
        }
    }

    return IMG_OK;
}

void img_sink_init(IMG_Sink *sink, IMG_PresentFn present, void *user)
{
    if (!sink)
        return;
    sink->present = present;
    sink->user = user;
}

int img_surface_present(const IMG_Surface *surface,
                        const IMG_Rect *src_rect,
                        IMG_Sink *sink,
                        int dst_x,
                        int dst_y)
{
    if (!img_surface_is_valid(surface))
        return IMG_ERR_INVALID;
    if (!sink || !sink->present)
        return IMG_ERR_INVALID;

    return sink->present(surface, src_rect, dst_x, dst_y, sink->user);
}
