#ifndef VS2D_VISUAL_STACK_H
#define VS2D_VISUAL_STACK_H

#ifdef __cplusplus
extern "C" {
#endif

#include "img.h"
#include "graphic_receival.h"
#include "gr_apix.h"
#include "rendimental.h"
#include "vs2d_fixed_arena.h"

#ifndef VS2D_TEXTURE_SLOT_CAP
#define VS2D_TEXTURE_SLOT_CAP 64
#endif

#ifndef VS2D_MAX_TEXTURES
#define VS2D_MAX_TEXTURES VS2D_TEXTURE_SLOT_CAP
#endif

typedef enum VS2D_Status {
    VS2D_STATUS_OK = 0,
    VS2D_STATUS_WARN_LAYER_IGNORED,
    VS2D_STATUS_WARN_TEXT_UNSUPPORTED,
    VS2D_STATUS_ERR_TARGET_UNAVAILABLE,
    VS2D_STATUS_ERR_TEXTURE_LIMIT,
    VS2D_STATUS_ERR_TEXTURE_FORMAT,
    VS2D_STATUS_ERR_TEXTURE_MEMORY,
    VS2D_STATUS_ERR_TEXTURE_BIND,
    VS2D_STATUS_ERR_TEXTURE_UPLOAD,
    VS2D_STATUS_ERR_TEXTURE_NOT_FOUND,
    VS2D_STATUS_ERR_INTERNAL
} VS2D_Status;

typedef struct VS2D_Config {
    int logical_width;
    int logical_height;
    int initial_cmd_capacity;
    unsigned long initial_cmd_arena_bytes;
    /* Runtime slot limit inside VS2D_TEXTURE_SLOT_CAP / VS2D_MAX_TEXTURES. */
    unsigned short max_textures;
} VS2D_Config;

typedef struct VS2D_Memory {
    void *gr_memory;
    unsigned long gr_memory_size;

    void *ren_memory;
    unsigned long ren_memory_size;

    void *texture_memory;
    unsigned long texture_memory_size;
} VS2D_Memory;

typedef struct VS2D_TextureSlot {
    int in_use;
    GR_TexId tex_id;
    IMG_Surface surface;
    void *storage;
    unsigned long storage_bytes;
    unsigned long storage_offset;
} VS2D_TextureSlot;

typedef struct VS2D_RuntimeState {
    int initialized;
    VS2D_Status last_error;
    VS2D_Status last_warning;
    unsigned long warning_count;
    unsigned long ignored_layer_commands;
    unsigned long ignored_text_commands;
} VS2D_RuntimeState;

typedef struct VS2D_MemoryState {
    VS2D_Arena gr_arena;
    VS2D_Arena ren_arena;
} VS2D_MemoryState;

typedef struct VS2D_BackendRefs {
    GRX_Context *grx;
    GR_Context *gr;
    Ren_Instance *ren;
} VS2D_BackendRefs;

typedef struct VS2D_RenderState {
    Ren_SoftFB_View softfb_view;
    IMG_Surface target_surface;
    GR_Caps caps;
    int blend_mode;
    int scissor_enabled;
    IMG_Rect scissor_rect;
    gr_num transform[6];
    int current_layer;
} VS2D_RenderState;

typedef struct VS2D_TextureBank {
    unsigned char *memory;
    unsigned long capacity;
    unsigned short active_limit;
    VS2D_TextureSlot slots[VS2D_TEXTURE_SLOT_CAP];
} VS2D_TextureBank;

typedef struct VS2D_Stack {
    VS2D_RuntimeState runtime;
    VS2D_Config cfg;
    VS2D_MemoryState memory;
    VS2D_BackendRefs backends;
    VS2D_RenderState render;
    VS2D_TextureBank texture_bank;
} VS2D_Stack;

typedef void (*VS2D_FrameCallback)(VS2D_Stack *stack, void *user_data);

void vs2d_config_init(VS2D_Config *cfg);
int vs2d_stack_init(VS2D_Stack *stack,
                    const VS2D_Config *cfg,
                    const VS2D_Memory *memory);
void vs2d_stack_shutdown(VS2D_Stack *stack);

GRX_Result vs2d_stack_begin_frame(VS2D_Stack *stack);
GRX_Result vs2d_stack_end_frame(VS2D_Stack *stack);
GRX_Result vs2d_stack_run_frame(VS2D_Stack *stack,
                                VS2D_FrameCallback frame_cb,
                                void *user_data);

GR_Context *vs2d_stack_gr(VS2D_Stack *stack);
GRX_Context *vs2d_stack_grx(VS2D_Stack *stack);
Ren_Instance *vs2d_stack_ren(VS2D_Stack *stack);
IMG_Surface *vs2d_stack_target(VS2D_Stack *stack);
const Ren_SoftFB_View *vs2d_stack_view(const VS2D_Stack *stack);

VS2D_Status vs2d_stack_last_error(const VS2D_Stack *stack);
VS2D_Status vs2d_stack_last_warning(const VS2D_Stack *stack);
void vs2d_stack_clear_status(VS2D_Stack *stack);
const char *vs2d_status_string(VS2D_Status status);
unsigned short vs2d_stack_texture_limit(const VS2D_Stack *stack);
unsigned short vs2d_stack_texture_hard_cap(void);

#ifdef __cplusplus
}
#endif

#endif
