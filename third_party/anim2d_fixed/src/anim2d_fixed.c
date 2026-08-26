#include "anim2d_fixed.h"

static anim2d_fp anim2d_fp_mul_int(anim2d_fp value, int count)
{
    return (anim2d_fp)(value * (anim2d_fp)count);
}

static int anim2d_clamp_int(int value, int min_value, int max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

static int anim2d_scale_255(int value, int alpha)
{
    return (value * alpha + 127) / 255;
}

static anim2d_u16 anim2d_safe_duration(const anim2d_clip_t *clip, anim2d_u16 index)
{
    anim2d_u16 duration;

    if (clip == 0 || clip->keys == 0 || clip->key_count == 0) {
        return 1;
    }

    duration = clip->keys[index].duration_ticks;
    if (duration == 0) {
        duration = 1;
    }
    return duration;
}

static anim2d_u32 anim2d_apply_modulate(anim2d_u32 pixel, anim2d_color_t modulate)
{
    int r;
    int g;
    int b;
    int a;

    if (modulate.r == 255 && modulate.g == 255 &&
        modulate.b == 255 && modulate.a == 255) {
        return pixel;
    }

    r = anim2d_scale_255((int)ANIM2D_GET_R(pixel), (int)modulate.r);
    g = anim2d_scale_255((int)ANIM2D_GET_G(pixel), (int)modulate.g);
    b = anim2d_scale_255((int)ANIM2D_GET_B(pixel), (int)modulate.b);
    a = anim2d_scale_255((int)ANIM2D_GET_A(pixel), (int)modulate.a);

    return ANIM2D_RGBA(r, g, b, a);
}

static anim2d_u32 anim2d_blend_pixel(anim2d_u32 dst, anim2d_u32 src, int force_opaque)
{
    int sr;
    int sg;
    int sb;
    int sa;
    int dr;
    int dg;
    int db;
    int da;
    int inv_sa;
    int out_a;
    int out_pr;
    int out_pg;
    int out_pb;
    int dpr;
    int dpg;
    int dpb;
    int out_r;
    int out_g;
    int out_b;

    sr = (int)ANIM2D_GET_R(src);
    sg = (int)ANIM2D_GET_G(src);
    sb = (int)ANIM2D_GET_B(src);
    sa = (int)ANIM2D_GET_A(src);

    if (sa <= 0) {
        return dst;
    }

    if (force_opaque || sa >= 255) {
        return ANIM2D_RGBA(sr, sg, sb, 255);
    }

    dr = (int)ANIM2D_GET_R(dst);
    dg = (int)ANIM2D_GET_G(dst);
    db = (int)ANIM2D_GET_B(dst);
    da = (int)ANIM2D_GET_A(dst);

    inv_sa = 255 - sa;
    out_a = sa + anim2d_scale_255(da, inv_sa);

    if (out_a <= 0) {
        return ANIM2D_RGBA(0, 0, 0, 0);
    }

    dpr = dr * da;
    dpg = dg * da;
    dpb = db * da;

    out_pr = sr * sa + anim2d_scale_255(dpr, inv_sa);
    out_pg = sg * sa + anim2d_scale_255(dpg, inv_sa);
    out_pb = sb * sa + anim2d_scale_255(dpb, inv_sa);

    out_r = (out_pr + (out_a / 2)) / out_a;
    out_g = (out_pg + (out_a / 2)) / out_a;
    out_b = (out_pb + (out_a / 2)) / out_a;

    return ANIM2D_RGBA(out_r, out_g, out_b, out_a);
}

static void anim2d_player_finish(anim2d_player_t *player, anim2d_u16 frame_index)
{
    player->key_index = frame_index;
    player->tick_in_key = 0;
    player->playing = 0;
    player->ended = 1;
    player->reverse = 0;
}

static void anim2d_player_step_forward(anim2d_player_t *player)
{
    anim2d_u16 count;
    anim2d_u8 loop_mode;

    count = player->clip->key_count;
    loop_mode = player->clip->loop_mode;

    if (count <= 1) {
        if (loop_mode == ANIM2D_CLIP_ONCE) {
            anim2d_player_finish(player, 0);
        } else {
            player->loops_completed = (anim2d_u16)(player->loops_completed + 1);
            player->key_index = 0;
        }
        return;
    }

    if (player->key_index + 1 < count) {
        player->key_index = (anim2d_u16)(player->key_index + 1);
        return;
    }

    if (loop_mode == ANIM2D_CLIP_ONCE) {
        anim2d_player_finish(player, (anim2d_u16)(count - 1));
    } else if (loop_mode == ANIM2D_CLIP_PINGPONG) {
        player->loops_completed = (anim2d_u16)(player->loops_completed + 1);
        player->reverse = 1;
        player->key_index = (anim2d_u16)(count - 2);
    } else {
        player->loops_completed = (anim2d_u16)(player->loops_completed + 1);
        player->key_index = 0;
    }
}

static void anim2d_player_step_backward(anim2d_player_t *player)
{
    anim2d_u16 count;

    count = player->clip->key_count;

    if (count <= 1) {
        player->key_index = 0;
        return;
    }

    if (player->key_index > 0) {
        player->key_index = (anim2d_u16)(player->key_index - 1);
        return;
    }

    player->loops_completed = (anim2d_u16)(player->loops_completed + 1);
    player->reverse = 0;
    player->key_index = 1;
}

anim2d_color_t anim2d_color_make(anim2d_u8 r, anim2d_u8 g, anim2d_u8 b, anim2d_u8 a)
{
    anim2d_color_t color;
    color.r = r;
    color.g = g;
    color.b = b;
    color.a = a;
    return color;
}

anim2d_fp anim2d_fp_from_ratio(anim2d_s32 num, anim2d_s32 den)
{
    int negative;
    anim2d_u32 abs_num;
    anim2d_u32 abs_den;
    anim2d_u32 scaled;

    if (den == 0) {
        return ANIM2D_FP_ZERO;
    }

    negative = 0;
    if (num < 0) {
        negative = !negative;
        abs_num = (anim2d_u32)(-num);
    } else {
        abs_num = (anim2d_u32)num;
    }

    if (den < 0) {
        negative = !negative;
        abs_den = (anim2d_u32)(-den);
    } else {
        abs_den = (anim2d_u32)den;
    }

    scaled = (anim2d_u32)((abs_num << ANIM2D_FP_SHIFT) / abs_den);

    if (negative) {
        return (anim2d_fp)(-((anim2d_s32)scaled));
    }
    return (anim2d_fp)scaled;
}

anim2d_fp anim2d_fp_abs(anim2d_fp v)
{
    if (v < 0) {
        return (anim2d_fp)(-v);
    }
    return v;
}

int anim2d_fp_to_int_round(anim2d_fp v)
{
    if (v >= 0) {
        return (int)((v + ANIM2D_FP_HALF) >> ANIM2D_FP_SHIFT);
    }
    return (int)(-(((-v) + ANIM2D_FP_HALF) >> ANIM2D_FP_SHIFT));
}

void anim2d_surface_init(anim2d_surface_t *surface, int width, int height, int stride_pixels, anim2d_u32 *pixels)
{
    if (surface == 0) {
        return;
    }
    surface->width = width;
    surface->height = height;
    surface->stride_pixels = stride_pixels;
    surface->pixels = pixels;
}

void anim2d_surface_clear(anim2d_surface_t *surface, anim2d_u32 rgba)
{
    int y;
    int x;
    anim2d_u32 *row;

    if (surface == 0 || surface->pixels == 0) {
        return;
    }

    for (y = 0; y < surface->height; ++y) {
        row = surface->pixels + y * surface->stride_pixels;
        for (x = 0; x < surface->width; ++x) {
            row[x] = rgba;
        }
    }
}

void anim2d_surface_fill_rect(anim2d_surface_t *surface, int x, int y, int w, int h, anim2d_u32 rgba)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int yy;
    int xx;
    anim2d_u32 *row;

    if (surface == 0 || surface->pixels == 0 || w <= 0 || h <= 0) {
        return;
    }

    x0 = anim2d_clamp_int(x, 0, surface->width);
    y0 = anim2d_clamp_int(y, 0, surface->height);
    x1 = anim2d_clamp_int(x + w, 0, surface->width);
    y1 = anim2d_clamp_int(y + h, 0, surface->height);

    for (yy = y0; yy < y1; ++yy) {
        row = surface->pixels + yy * surface->stride_pixels;
        for (xx = x0; xx < x1; ++xx) {
            row[xx] = rgba;
        }
    }
}

void anim2d_surface_draw_checker(anim2d_surface_t *surface, int cell, anim2d_u32 a, anim2d_u32 b)
{
    int y;
    int x;
    int band_x;
    int band_y;
    anim2d_u32 *row;

    if (surface == 0 || surface->pixels == 0) {
        return;
    }

    if (cell <= 0) {
        cell = 1;
    }

    for (y = 0; y < surface->height; ++y) {
        row = surface->pixels + y * surface->stride_pixels;
        band_y = (y / cell) & 1;
        for (x = 0; x < surface->width; ++x) {
            band_x = (x / cell) & 1;
            row[x] = ((band_x ^ band_y) != 0) ? a : b;
        }
    }
}

int anim2d_build_frames_from_grid(
    const anim2d_surface_t *surface,
    int origin_x,
    int origin_y,
    int frame_w,
    int frame_h,
    int columns,
    int rows,
    int spacing_x,
    int spacing_y,
    int pivot_x,
    int pivot_y,
    anim2d_frame_t *out_frames,
    int out_capacity)
{
    int row;
    int col;
    int index;
    int x;
    int y;

    if (surface == 0 || out_frames == 0 || out_capacity <= 0 ||
        frame_w <= 0 || frame_h <= 0 || columns <= 0 || rows <= 0) {
        return 0;
    }

    index = 0;
    for (row = 0; row < rows; ++row) {
        y = origin_y + row * (frame_h + spacing_y);
        for (col = 0; col < columns; ++col) {
            x = origin_x + col * (frame_w + spacing_x);
            if (index >= out_capacity) {
                return index;
            }
            out_frames[index].surface = surface;
            out_frames[index].rect.x = x;
            out_frames[index].rect.y = y;
            out_frames[index].rect.w = frame_w;
            out_frames[index].rect.h = frame_h;
            out_frames[index].pivot_x = pivot_x;
            out_frames[index].pivot_y = pivot_y;
            ++index;
        }
    }

    return index;
}

int anim2d_build_frames_from_rects(
    const anim2d_surface_t *surface,
    const anim2d_rect_t *rects,
    int rect_count,
    int pivot_x,
    int pivot_y,
    anim2d_frame_t *out_frames,
    int out_capacity)
{
    int i;

    if (surface == 0 || rects == 0 || out_frames == 0 ||
        rect_count <= 0 || out_capacity < rect_count) {
        return 0;
    }

    for (i = 0; i < rect_count; ++i) {
        out_frames[i].surface = surface;
        out_frames[i].rect = rects[i];
        out_frames[i].pivot_x = pivot_x;
        out_frames[i].pivot_y = pivot_y;
    }

    return rect_count;
}

int anim2d_build_frames_from_surfaces(
    const anim2d_surface_t *const *surfaces,
    int surface_count,
    int pivot_x,
    int pivot_y,
    anim2d_frame_t *out_frames,
    int out_capacity)
{
    int i;

    if (surfaces == 0 || out_frames == 0 || surface_count <= 0 ||
        out_capacity < surface_count) {
        return 0;
    }

    for (i = 0; i < surface_count; ++i) {
        if (surfaces[i] == 0) {
            return 0;
        }
        out_frames[i].surface = surfaces[i];
        out_frames[i].rect.x = 0;
        out_frames[i].rect.y = 0;
        out_frames[i].rect.w = surfaces[i]->width;
        out_frames[i].rect.h = surfaces[i]->height;
        out_frames[i].pivot_x = pivot_x;
        out_frames[i].pivot_y = pivot_y;
    }

    return surface_count;
}

int anim2d_build_clip_constant(
    const anim2d_frame_t *frames,
    int frame_count,
    anim2d_u16 duration_ticks,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode)
{
    int i;

    if (frames == 0 || out_keys == 0 || out_clip == 0 ||
        frame_count <= 0 || out_capacity < frame_count) {
        return 0;
    }

    if (duration_ticks == 0) {
        duration_ticks = 1;
    }

    for (i = 0; i < frame_count; ++i) {
        out_keys[i].frame = frames + i;
        out_keys[i].duration_ticks = duration_ticks;
        out_keys[i].user_tag = (anim2d_u16)i;
    }

    out_clip->keys = out_keys;
    out_clip->key_count = (anim2d_u16)frame_count;
    out_clip->loop_mode = loop_mode;
    out_clip->total_ticks = 0;
    anim2d_clip_compute_total_ticks(out_clip);
    return frame_count;
}

int anim2d_build_clip_variable(
    const anim2d_frame_t *frames,
    const anim2d_u16 *durations,
    const anim2d_u16 *tags,
    int frame_count,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode)
{
    int i;
    anim2d_u16 duration;

    if (frames == 0 || out_keys == 0 || out_clip == 0 ||
        frame_count <= 0 || out_capacity < frame_count) {
        return 0;
    }

    for (i = 0; i < frame_count; ++i) {
        duration = 1;
        if (durations != 0) {
            duration = durations[i];
            if (duration == 0) {
                duration = 1;
            }
        }
        out_keys[i].frame = frames + i;
        out_keys[i].duration_ticks = duration;
        out_keys[i].user_tag = (tags != 0) ? tags[i] : (anim2d_u16)i;
    }

    out_clip->keys = out_keys;
    out_clip->key_count = (anim2d_u16)frame_count;
    out_clip->loop_mode = loop_mode;
    out_clip->total_ticks = 0;
    anim2d_clip_compute_total_ticks(out_clip);
    return frame_count;
}

int anim2d_build_clip_from_indices(
    const anim2d_frame_t *frame_bank,
    const anim2d_u16 *indices,
    const anim2d_u16 *durations,
    const anim2d_u16 *tags,
    int key_count,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode)
{
    int i;
    anim2d_u16 duration;

    if (frame_bank == 0 || indices == 0 || out_keys == 0 || out_clip == 0 ||
        key_count <= 0 || out_capacity < key_count) {
        return 0;
    }

    for (i = 0; i < key_count; ++i) {
        duration = 1;
        if (durations != 0) {
            duration = durations[i];
            if (duration == 0) {
                duration = 1;
            }
        }
        out_keys[i].frame = frame_bank + indices[i];
        out_keys[i].duration_ticks = duration;
        out_keys[i].user_tag = (tags != 0) ? tags[i] : indices[i];
    }

    out_clip->keys = out_keys;
    out_clip->key_count = (anim2d_u16)key_count;
    out_clip->loop_mode = loop_mode;
    out_clip->total_ticks = 0;
    anim2d_clip_compute_total_ticks(out_clip);
    return key_count;
}

int anim2d_clip_compute_total_ticks(anim2d_clip_t *clip)
{
    int i;
    anim2d_u32 total;

    if (clip == 0 || clip->keys == 0 || clip->key_count == 0) {
        return 0;
    }

    total = 0;
    for (i = 0; i < clip->key_count; ++i) {
        total += (anim2d_u32)anim2d_safe_duration(clip, (anim2d_u16)i);
    }
    clip->total_ticks = (anim2d_u16)total;
    return (int)clip->total_ticks;
}

void anim2d_player_init(anim2d_player_t *player, const anim2d_clip_t *clip)
{
    if (player == 0) {
        return;
    }
    player->clip = clip;
    anim2d_player_reset(player);
}

void anim2d_player_reset(anim2d_player_t *player)
{
    if (player == 0) {
        return;
    }
    player->key_index = 0;
    player->tick_in_key = 0;
    player->loops_completed = 0;
    player->playing = (anim2d_u8)((player->clip != 0) ? 1 : 0);
    player->reverse = 0;
    player->ended = 0;
}

void anim2d_player_set_clip(anim2d_player_t *player, const anim2d_clip_t *clip)
{
    if (player == 0) {
        return;
    }
    player->clip = clip;
    anim2d_player_reset(player);
}

void anim2d_player_play(anim2d_player_t *player)
{
    if (player == 0 || player->clip == 0 || player->clip->key_count == 0) {
        return;
    }
    player->playing = 1;
    player->ended = 0;
}

void anim2d_player_stop(anim2d_player_t *player)
{
    if (player == 0) {
        return;
    }
    player->playing = 0;
}

void anim2d_player_update(anim2d_player_t *player, anim2d_u16 ticks)
{
    anim2d_u16 duration;
    anim2d_u16 remaining;

    if (player == 0 || player->clip == 0 || player->clip->keys == 0 ||
        player->clip->key_count == 0 || player->playing == 0 || ticks == 0) {
        return;
    }

    while (ticks > 0 && player->playing != 0) {
        duration = anim2d_safe_duration(player->clip, player->key_index);
        remaining = (anim2d_u16)(duration - player->tick_in_key);

        if (ticks < remaining) {
            player->tick_in_key = (anim2d_u16)(player->tick_in_key + ticks);
            ticks = 0;
        } else {
            ticks = (anim2d_u16)(ticks - remaining);
            player->tick_in_key = 0;

            if (player->reverse == 0) {
                anim2d_player_step_forward(player);
            } else {
                anim2d_player_step_backward(player);
            }
        }
    }
}

const anim2d_frame_t *anim2d_player_current_frame(const anim2d_player_t *player)
{
    if (player == 0 || player->clip == 0 || player->clip->keys == 0 ||
        player->clip->key_count == 0 || player->key_index >= player->clip->key_count) {
        return 0;
    }
    return player->clip->keys[player->key_index].frame;
}

anim2d_u16 anim2d_player_current_tag(const anim2d_player_t *player)
{
    if (player == 0 || player->clip == 0 || player->clip->keys == 0 ||
        player->clip->key_count == 0 || player->key_index >= player->clip->key_count) {
        return 0;
    }
    return player->clip->keys[player->key_index].user_tag;
}

void anim2d_instance_init(anim2d_instance_t *instance, const anim2d_clip_t *clip)
{
    if (instance == 0) {
        return;
    }

    anim2d_player_init(&instance->player, clip);
    instance->x = ANIM2D_FP_ZERO;
    instance->y = ANIM2D_FP_ZERO;
    instance->scale_x = ANIM2D_FP_ONE;
    instance->scale_y = ANIM2D_FP_ONE;
    instance->modulate = anim2d_color_make(255, 255, 255, 255);
    instance->flags = 0;
    instance->sort_key = 0;
    instance->override_frame = 0;
}

void anim2d_instance_set_position(anim2d_instance_t *instance, anim2d_fp x, anim2d_fp y)
{
    if (instance == 0) {
        return;
    }
    instance->x = x;
    instance->y = y;
}

void anim2d_instance_set_scale(anim2d_instance_t *instance, anim2d_fp sx, anim2d_fp sy)
{
    if (instance == 0) {
        return;
    }
    instance->scale_x = sx;
    instance->scale_y = sy;
}

void anim2d_instance_update(anim2d_instance_t *instance, anim2d_u16 ticks)
{
    if (instance == 0) {
        return;
    }
    anim2d_player_update(&instance->player, ticks);
}

const anim2d_frame_t *anim2d_instance_frame(const anim2d_instance_t *instance)
{
    if (instance == 0) {
        return 0;
    }
    if (instance->override_frame != 0) {
        return instance->override_frame;
    }
    return anim2d_player_current_frame(&instance->player);
}

void anim2d_draw_frame(
    anim2d_surface_t *dst,
    const anim2d_frame_t *frame,
    anim2d_fp x,
    anim2d_fp y,
    anim2d_fp scale_x,
    anim2d_fp scale_y,
    anim2d_color_t modulate,
    anim2d_u8 flags)
{
    const anim2d_surface_t *src_surface;
    int src_w;
    int src_h;
    int dest_w;
    int dest_h;
    int dest_x;
    int dest_y;
    int clip_x0;
    int clip_y0;
    int clip_x1;
    int clip_y1;
    anim2d_fp step_x;
    anim2d_fp step_y;
    anim2d_fp sample_y;
    anim2d_fp sample_x;
    int dy;
    int dx;
    int src_y;
    int src_x;
    int src_row;
    anim2d_u32 src_pixel;
    anim2d_u32 *dst_row;
    int force_opaque;

    if (dst == 0 || frame == 0 || frame->surface == 0 ||
        dst->pixels == 0 || frame->surface->pixels == 0 ||
        scale_x <= 0 || scale_y <= 0) {
        return;
    }

    src_surface = frame->surface;
    src_w = frame->rect.w;
    src_h = frame->rect.h;

    if (src_w <= 0 || src_h <= 0) {
        return;
    }

    dest_w = anim2d_fp_to_int_round(anim2d_fp_mul_int(scale_x, src_w));
    dest_h = anim2d_fp_to_int_round(anim2d_fp_mul_int(scale_y, src_h));

    if (dest_w <= 0 || dest_h <= 0) {
        return;
    }

    dest_x = anim2d_fp_to_int_round(x - anim2d_fp_mul_int(scale_x, frame->pivot_x));
    dest_y = anim2d_fp_to_int_round(y - anim2d_fp_mul_int(scale_y, frame->pivot_y));

    clip_x0 = anim2d_clamp_int(dest_x, 0, dst->width);
    clip_y0 = anim2d_clamp_int(dest_y, 0, dst->height);
    clip_x1 = anim2d_clamp_int(dest_x + dest_w, 0, dst->width);
    clip_y1 = anim2d_clamp_int(dest_y + dest_h, 0, dst->height);

    if (clip_x0 >= clip_x1 || clip_y0 >= clip_y1) {
        return;
    }

    step_x = anim2d_fp_from_ratio((anim2d_s32)src_w, (anim2d_s32)dest_w);
    step_y = anim2d_fp_from_ratio((anim2d_s32)src_h, (anim2d_s32)dest_h);
    force_opaque = ((flags & ANIM2D_DRAW_OPAQUE) != 0);

    sample_y = anim2d_fp_mul_int(step_y, clip_y0 - dest_y);

    for (dy = clip_y0; dy < clip_y1; ++dy) {
        src_y = ANIM2D_FP_TO_INT(sample_y);
        src_y = anim2d_clamp_int(src_y, 0, src_h - 1);
        if ((flags & ANIM2D_DRAW_FLIP_Y) != 0) {
            src_y = src_h - 1 - src_y;
        }
        src_row = frame->rect.y + src_y;
        dst_row = dst->pixels + dy * dst->stride_pixels;

        sample_x = anim2d_fp_mul_int(step_x, clip_x0 - dest_x);

        for (dx = clip_x0; dx < clip_x1; ++dx) {
            src_x = ANIM2D_FP_TO_INT(sample_x);
            src_x = anim2d_clamp_int(src_x, 0, src_w - 1);
            if ((flags & ANIM2D_DRAW_FLIP_X) != 0) {
                src_x = src_w - 1 - src_x;
            }

            src_pixel = src_surface->pixels[src_row * src_surface->stride_pixels +
                                            frame->rect.x + src_x];
            src_pixel = anim2d_apply_modulate(src_pixel, modulate);
            dst_row[dx] = anim2d_blend_pixel(dst_row[dx], src_pixel, force_opaque);
            sample_x += step_x;
        }

        sample_y += step_y;
    }
}

void anim2d_draw_instance(anim2d_surface_t *dst, const anim2d_instance_t *instance)
{
    const anim2d_frame_t *frame;

    if (dst == 0 || instance == 0) {
        return;
    }

    frame = anim2d_instance_frame(instance);
    if (frame == 0) {
        return;
    }

    anim2d_draw_frame(
        dst,
        frame,
        instance->x,
        instance->y,
        instance->scale_x,
        instance->scale_y,
        instance->modulate,
        instance->flags);
}

void anim2d_scene_reset(anim2d_scene_t *scene)
{
    if (scene == 0) {
        return;
    }
    scene->count = 0;
}

int anim2d_scene_push(anim2d_scene_t *scene, anim2d_instance_t *instance)
{
    int insert_at;
    int i;

    if (scene == 0 || instance == 0 || scene->count >= ANIM2D_SCENE_MAX_ITEMS) {
        return 0;
    }

    insert_at = scene->count;
    while (insert_at > 0 &&
           scene->items[insert_at - 1] != 0 &&
           scene->items[insert_at - 1]->sort_key > instance->sort_key) {
        scene->items[insert_at] = scene->items[insert_at - 1];
        --insert_at;
    }

    scene->items[insert_at] = instance;
    ++scene->count;

    for (i = scene->count; i < ANIM2D_SCENE_MAX_ITEMS; ++i) {
        scene->items[i] = 0;
    }

    return 1;
}

void anim2d_scene_update(anim2d_scene_t *scene, anim2d_u16 ticks)
{
    int i;

    if (scene == 0) {
        return;
    }

    for (i = 0; i < scene->count; ++i) {
        if (scene->items[i] != 0) {
            anim2d_instance_update(scene->items[i], ticks);
        }
    }
}

void anim2d_scene_draw(anim2d_surface_t *dst, const anim2d_scene_t *scene)
{
    int i;

    if (dst == 0 || scene == 0) {
        return;
    }

    for (i = 0; i < scene->count; ++i) {
        if (scene->items[i] != 0) {
            anim2d_draw_instance(dst, scene->items[i]);
        }
    }
}
