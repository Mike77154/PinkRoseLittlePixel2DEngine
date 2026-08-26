#ifndef PR_COMMAND_BUFFER_H
#define PR_COMMAND_BUFFER_H

#include "pr_commands.h"

PR_EXTERN_C_BEGIN

typedef enum PR_CommandMaterialClass {
    PR_MATERIAL_NONE = 0,
    PR_MATERIAL_SOLID_COLOR = 1,
    PR_MATERIAL_TEXTURE_NEAREST = 2,
    PR_MATERIAL_TEXTURE_LINEAR = 3,
    PR_MATERIAL_TEXTURE_NEAREST_MODULATED = 4,
    PR_MATERIAL_TEXTURE_LINEAR_MODULATED = 5
} PR_CommandMaterialClass;

typedef struct PR_CommandBatchDesc {
    PR_CommandKind kind;
    PR_CommandMaterialClass material_class;
    int first_index;
    int count;
} PR_CommandBatchDesc;

typedef struct PR_CommandBuffer {
    PR_Command *items;
    int count;
    int capacity;
} PR_CommandBuffer;

void pr_command_buffer_init(PR_CommandBuffer *buffer);
void pr_command_buffer_reset(PR_CommandBuffer *buffer);
void pr_command_buffer_destroy(PR_CommandBuffer *buffer);
int  pr_command_buffer_reserve(PR_CommandBuffer *buffer, int capacity);
int  pr_command_buffer_append(PR_CommandBuffer *buffer, const PR_Command *command);
void pr_command_buffer_to_list(const PR_CommandBuffer *buffer, PR_CommandList *out_list);

int pr_command_buffer_push_clear(PR_CommandBuffer *buffer, pr_u32 color);
int pr_command_buffer_push_fill_rect(PR_CommandBuffer *buffer,
                                     pr_fixed x,
                                     pr_fixed y,
                                     pr_fixed w,
                                     pr_fixed h,
                                     pr_u32 color);
int pr_command_buffer_push_frame_rect(PR_CommandBuffer *buffer,
                                      pr_fixed x,
                                      pr_fixed y,
                                      pr_fixed w,
                                      pr_fixed h,
                                      pr_fixed thickness,
                                      pr_u32 color);
int pr_command_buffer_push_line(PR_CommandBuffer *buffer,
                                pr_fixed x0,
                                pr_fixed y0,
                                pr_fixed x1,
                                pr_fixed y1,
                                pr_u32 color);
int pr_command_buffer_push_blit(PR_CommandBuffer *buffer,
                                const PR_FrameDesc *source,
                                pr_fixed x,
                                pr_fixed y,
                                pr_fixed w,
                                pr_fixed h,
                                pr_u32 modulate,
                                PR_FilterMode filter_mode);
int pr_command_buffer_push_blit_subrect(PR_CommandBuffer *buffer,
                                        const PR_FrameDesc *source,
                                        const PR_RectI *source_rect,
                                        pr_fixed x,
                                        pr_fixed y,
                                        pr_fixed w,
                                        pr_fixed h,
                                        pr_u32 modulate,
                                        PR_FilterMode filter_mode);

int pr_command_list_build_batches(const PR_CommandList *list,
                                  PR_CommandBatchDesc *out_batches,
                                  int max_batches,
                                  int *out_total_batches);

PR_EXTERN_C_END

#endif
