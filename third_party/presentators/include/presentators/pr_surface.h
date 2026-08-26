#ifndef PR_SURFACE_H
#define PR_SURFACE_H

#include "pr_types.h"

PR_EXTERN_C_BEGIN

typedef enum PR_PixelFormat {
    PR_PIXEL_XRGB8888 = 1,
    PR_PIXEL_ARGB8888 = 2,
    PR_PIXEL_RGB565   = 3,
    PR_PIXEL_A8       = 4
} PR_PixelFormat;

typedef struct PR_FrameDesc {
    const void *pixels;
    int width;
    int height;
    int stride_bytes;
    PR_PixelFormat format;
} PR_FrameDesc;

typedef struct PR_TargetDesc {
    void *pixels;
    int width;
    int height;
    int stride_bytes;
    PR_PixelFormat format;
} PR_TargetDesc;

typedef enum PR_ScaleMode {
    PR_SCALE_STRETCH = 0,
    PR_SCALE_FIT     = 1,
    PR_SCALE_FILL    = 2,
    PR_SCALE_INTEGER = 3,
    PR_SCALE_CENTER  = 4
} PR_ScaleMode;

typedef enum PR_FilterMode {
    PR_FILTER_NEAREST  = 0,
    PR_FILTER_BILINEAR = 1
} PR_FilterMode;

typedef enum PR_SamplerMode {
    PR_SAMPLER_FROM_FILTER = 0,
    PR_SAMPLER_NEAREST     = 1,
    PR_SAMPLER_LINEAR      = 2
} PR_SamplerMode;

typedef struct PR_OutputPolicy {
    PR_ScaleMode  scale_mode;
    PR_FilterMode filter_mode;
    pr_u32 clear_color;
    int rotation_quadrants;
    int flip_x;
    int flip_y;
    int allow_source_alpha;
    PR_SamplerMode present_sampler;
} PR_OutputPolicy;

typedef struct PR_RectI {
    int x;
    int y;
    int w;
    int h;
} PR_RectI;

void pr_output_policy_default(PR_OutputPolicy *policy);
int  pr_frame_desc_subrect(const PR_FrameDesc *source,
                           const PR_RectI *rect,
                           PR_FrameDesc *out_subframe);
int  pr_target_desc_subrect(PR_TargetDesc *target,
                            const PR_RectI *rect,
                            PR_TargetDesc *out_subtarget);

PR_EXTERN_C_END

#endif
