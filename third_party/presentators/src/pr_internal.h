#ifndef PR_INTERNAL_H
#define PR_INTERNAL_H

#include "../include/presentators/presentators.h"

#define PR_MAX_DIRTY_RECTS 16
#define PR_MAX_DIRTY_TILES 256

typedef struct PR_BackendOps {
    const char *name;
    int  (*create)(PR_Presenter *presenter);
    void (*destroy)(PR_Presenter *presenter);
    int  (*resize)(PR_Presenter *presenter, int width, int height);
    int  (*present)(PR_Presenter *presenter, const PR_TargetDesc *stage);
    int  (*present_region)(PR_Presenter *presenter,
                           const PR_TargetDesc *stage,
                           const PR_RectI *region);
    int  (*present_regions)(PR_Presenter *presenter,
                            const PR_TargetDesc *stage,
                            const PR_RectI *regions,
                            int region_count);
} PR_BackendOps;

struct PR_Presenter {
    PR_BackendKind backend_kind;
    PR_NativeSurface surface;
    PR_OutputPolicy policy;
    PR_PostFXDesc postfx;
    PR_BackendCaps caps;
    PR_TargetDesc stage;
    void *stage_pixels;
    PR_RectI dirty_rect;
    PR_RectI dirty_rects[PR_MAX_DIRTY_RECTS];
    PR_RectI dirty_tiles[PR_MAX_DIRTY_TILES];
    int dirty_valid;
    int dirty_count;
    int dirty_tile_count;
    int tile_width;
    int tile_height;
    const PR_BackendOps *ops;
    void *backend_state;
};

int    pr_pixel_format_bytes(PR_PixelFormat format);
int    pr_validate_frame_desc(const PR_FrameDesc *frame);
int    pr_validate_target_desc(const PR_TargetDesc *target);
void   pr_sanitize_output_policy(PR_OutputPolicy *policy);
pr_u32 pr_pack_argb(pr_u8 a, pr_u8 r, pr_u8 g, pr_u8 b);
pr_u8  pr_color_a(pr_u32 color);
pr_u8  pr_color_r(pr_u32 color);
pr_u8  pr_color_g(pr_u32 color);
pr_u8  pr_color_b(pr_u32 color);
pr_u32 pr_modulate_color(pr_u32 src, pr_u32 modulate);
pr_u32 pr_blend_over(pr_u32 dst, pr_u32 src);
int    pr_read_pixel(const PR_FrameDesc *frame, int x, int y, pr_u32 *out_color);
int    pr_copy_stage_to_target(const PR_TargetDesc *src_stage, PR_TargetDesc *dst_target);
int    pr_copy_stage_to_target_region(const PR_TargetDesc *src_stage,
                                      PR_TargetDesc *dst_target,
                                      const PR_RectI *region);
int    pr_copy_stage_to_target_postfx_region(const PR_TargetDesc *src_stage,
                                             PR_TargetDesc *dst_target,
                                             const PR_RectI *region,
                                             const PR_PostFXDesc *postfx);
int    pr_reallocate_stage(PR_Presenter *presenter, int width, int height);
void   pr_presenter_clear_dirty(PR_Presenter *presenter);
void   pr_presenter_add_dirty_rect(PR_Presenter *presenter, const PR_RectI *rect);
void   pr_presenter_add_dirty_box(PR_Presenter *presenter,
                                  int x,
                                  int y,
                                  int w,
                                  int h);
void   pr_compose_stage_ex(PR_Presenter *presenter,
                           const PR_FrameDesc *source,
                           const PR_CommandList *commands,
                           unsigned int flags);
int    pr_command_batch_key_compatible(const PR_Command *a, const PR_Command *b);

const PR_BackendOps *pr_backend_ops_null(void);
const PR_BackendOps *pr_backend_ops_memory(void);
const PR_BackendOps *pr_backend_ops_win32_gdi(void);
const PR_BackendOps *pr_backend_ops_win32_gl(void);
const PR_BackendOps *pr_backend_ops_win32_dx9(void);
const PR_BackendOps *pr_backend_ops_win32_d3d11(void);
const PR_BackendOps *pr_backend_ops_vulkan(void);

#endif
