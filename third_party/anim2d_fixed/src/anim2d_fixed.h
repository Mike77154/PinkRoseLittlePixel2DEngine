#ifndef ANIM2D_FIXED_H
#define ANIM2D_FIXED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <limits.h>

#if UCHAR_MAX != 255U
#error "anim2d_fixed requires 8-bit unsigned char."
#endif

#if USHRT_MAX != 65535U
#error "anim2d_fixed requires 16-bit unsigned short."
#endif

#if ULONG_MAX == 4294967295UL
typedef signed long anim2d_s32;
typedef unsigned long anim2d_u32;
#elif UINT_MAX == 4294967295U
typedef signed int anim2d_s32;
typedef unsigned int anim2d_u32;
#else
#error "anim2d_fixed requires one native 32-bit integer type."
#endif

typedef signed short anim2d_s16;
typedef unsigned short anim2d_u16;
typedef unsigned char anim2d_u8;
typedef anim2d_s32 anim2d_fp;

#define ANIM2D_FP_SHIFT 16
#define ANIM2D_FP_ONE   ((anim2d_fp)1 << ANIM2D_FP_SHIFT)
#define ANIM2D_FP_HALF  (ANIM2D_FP_ONE >> 1)
#define ANIM2D_FP_ZERO  ((anim2d_fp)0)
#define ANIM2D_FP_FROM_INT(v) ((anim2d_fp)(v) * ANIM2D_FP_ONE)
#define ANIM2D_FP_TO_INT(v)   ((int)((v) >> ANIM2D_FP_SHIFT))

#define ANIM2D_RGBA(r, g, b, a) \
    ((((anim2d_u32)(r) & 255U) << 24) | \
     (((anim2d_u32)(g) & 255U) << 16) | \
     (((anim2d_u32)(b) & 255U) << 8)  | \
     ((anim2d_u32)(a) & 255U))

#define ANIM2D_GET_R(px) ((anim2d_u8)(((px) >> 24) & 255U))
#define ANIM2D_GET_G(px) ((anim2d_u8)(((px) >> 16) & 255U))
#define ANIM2D_GET_B(px) ((anim2d_u8)(((px) >> 8) & 255U))
#define ANIM2D_GET_A(px) ((anim2d_u8)((px) & 255U))

#define ANIM2D_DRAW_FLIP_X  1
#define ANIM2D_DRAW_FLIP_Y  2
#define ANIM2D_DRAW_OPAQUE  4

#define ANIM2D_CLIP_ONCE     0
#define ANIM2D_CLIP_LOOP     1
#define ANIM2D_CLIP_PINGPONG 2

#ifndef ANIM2D_SCENE_MAX_ITEMS
#define ANIM2D_SCENE_MAX_ITEMS 128
#endif

typedef struct anim2d_surface_t {
    int width;
    int height;
    int stride_pixels;
    anim2d_u32 *pixels;
} anim2d_surface_t;

typedef struct anim2d_rect_t {
    int x;
    int y;
    int w;
    int h;
} anim2d_rect_t;

typedef struct anim2d_frame_t {
    const anim2d_surface_t *surface;
    anim2d_rect_t rect;
    int pivot_x;
    int pivot_y;
} anim2d_frame_t;

typedef struct anim2d_color_t {
    anim2d_u8 r;
    anim2d_u8 g;
    anim2d_u8 b;
    anim2d_u8 a;
} anim2d_color_t;

typedef struct anim2d_keyframe_t {
    const anim2d_frame_t *frame;
    anim2d_u16 duration_ticks;
    anim2d_u16 user_tag;
} anim2d_keyframe_t;

typedef struct anim2d_clip_t {
    const anim2d_keyframe_t *keys;
    anim2d_u16 key_count;
    anim2d_u16 total_ticks;
    anim2d_u8 loop_mode;
} anim2d_clip_t;

typedef struct anim2d_player_t {
    const anim2d_clip_t *clip;
    anim2d_u16 key_index;
    anim2d_u16 tick_in_key;
    anim2d_u16 loops_completed;
    anim2d_u8 playing;
    anim2d_u8 reverse;
    anim2d_u8 ended;
} anim2d_player_t;

typedef struct anim2d_instance_t {
    anim2d_player_t player;
    anim2d_fp x;
    anim2d_fp y;
    anim2d_fp scale_x;
    anim2d_fp scale_y;
    anim2d_color_t modulate;
    anim2d_u8 flags;
    anim2d_s16 sort_key;
    const anim2d_frame_t *override_frame;
} anim2d_instance_t;

typedef struct anim2d_scene_t {
    anim2d_instance_t *items[ANIM2D_SCENE_MAX_ITEMS];
    int count;
} anim2d_scene_t;

anim2d_color_t anim2d_color_make(anim2d_u8 r, anim2d_u8 g, anim2d_u8 b, anim2d_u8 a);

anim2d_fp anim2d_fp_from_ratio(anim2d_s32 num, anim2d_s32 den);
anim2d_fp anim2d_fp_abs(anim2d_fp v);
int anim2d_fp_to_int_round(anim2d_fp v);

void anim2d_surface_init(anim2d_surface_t *surface, int width, int height, int stride_pixels, anim2d_u32 *pixels);
void anim2d_surface_clear(anim2d_surface_t *surface, anim2d_u32 rgba);
void anim2d_surface_fill_rect(anim2d_surface_t *surface, int x, int y, int w, int h, anim2d_u32 rgba);
void anim2d_surface_draw_checker(anim2d_surface_t *surface, int cell, anim2d_u32 a, anim2d_u32 b);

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
    int out_capacity);

int anim2d_build_frames_from_rects(
    const anim2d_surface_t *surface,
    const anim2d_rect_t *rects,
    int rect_count,
    int pivot_x,
    int pivot_y,
    anim2d_frame_t *out_frames,
    int out_capacity);

int anim2d_build_frames_from_surfaces(
    const anim2d_surface_t *const *surfaces,
    int surface_count,
    int pivot_x,
    int pivot_y,
    anim2d_frame_t *out_frames,
    int out_capacity);

int anim2d_build_clip_constant(
    const anim2d_frame_t *frames,
    int frame_count,
    anim2d_u16 duration_ticks,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode);

int anim2d_build_clip_variable(
    const anim2d_frame_t *frames,
    const anim2d_u16 *durations,
    const anim2d_u16 *tags,
    int frame_count,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode);

int anim2d_build_clip_from_indices(
    const anim2d_frame_t *frame_bank,
    const anim2d_u16 *indices,
    const anim2d_u16 *durations,
    const anim2d_u16 *tags,
    int key_count,
    anim2d_keyframe_t *out_keys,
    int out_capacity,
    anim2d_clip_t *out_clip,
    anim2d_u8 loop_mode);

int anim2d_clip_compute_total_ticks(anim2d_clip_t *clip);

void anim2d_player_init(anim2d_player_t *player, const anim2d_clip_t *clip);
void anim2d_player_reset(anim2d_player_t *player);
void anim2d_player_set_clip(anim2d_player_t *player, const anim2d_clip_t *clip);
void anim2d_player_play(anim2d_player_t *player);
void anim2d_player_stop(anim2d_player_t *player);
void anim2d_player_update(anim2d_player_t *player, anim2d_u16 ticks);
const anim2d_frame_t *anim2d_player_current_frame(const anim2d_player_t *player);
anim2d_u16 anim2d_player_current_tag(const anim2d_player_t *player);

void anim2d_instance_init(anim2d_instance_t *instance, const anim2d_clip_t *clip);
void anim2d_instance_set_position(anim2d_instance_t *instance, anim2d_fp x, anim2d_fp y);
void anim2d_instance_set_scale(anim2d_instance_t *instance, anim2d_fp sx, anim2d_fp sy);
void anim2d_instance_update(anim2d_instance_t *instance, anim2d_u16 ticks);
const anim2d_frame_t *anim2d_instance_frame(const anim2d_instance_t *instance);

void anim2d_draw_frame(
    anim2d_surface_t *dst,
    const anim2d_frame_t *frame,
    anim2d_fp x,
    anim2d_fp y,
    anim2d_fp scale_x,
    anim2d_fp scale_y,
    anim2d_color_t modulate,
    anim2d_u8 flags);

void anim2d_draw_instance(anim2d_surface_t *dst, const anim2d_instance_t *instance);

void anim2d_scene_reset(anim2d_scene_t *scene);
int anim2d_scene_push(anim2d_scene_t *scene, anim2d_instance_t *instance);
void anim2d_scene_update(anim2d_scene_t *scene, anim2d_u16 ticks);
void anim2d_scene_draw(anim2d_surface_t *dst, const anim2d_scene_t *scene);

#ifdef __cplusplus
}
#endif

#endif
