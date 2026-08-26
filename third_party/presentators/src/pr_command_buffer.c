#include "../include/presentators/pr_command_buffer.h"
#include "../include/presentators/pr_surface.h"
#include "../include/presentators/pr_presenter.h"

#include <stdlib.h>
#include <string.h>


static PR_CommandMaterialClass pr_command_material_class(const PR_Command *command)
{
    if (!command) {
        return PR_MATERIAL_NONE;
    }

    switch (command->kind) {
        case PR_CMD_CLEAR:
        case PR_CMD_FILL_RECT:
        case PR_CMD_FRAME_RECT:
        case PR_CMD_LINE:
            return PR_MATERIAL_SOLID_COLOR;

        case PR_CMD_BLIT:
            if (command->u.blit.filter_mode == PR_FILTER_BILINEAR) {
                return (command->u.blit.modulate == 0xFFFFFFFFu) ?
                       PR_MATERIAL_TEXTURE_LINEAR :
                       PR_MATERIAL_TEXTURE_LINEAR_MODULATED;
            }
            return (command->u.blit.modulate == 0xFFFFFFFFu) ?
                   PR_MATERIAL_TEXTURE_NEAREST :
                   PR_MATERIAL_TEXTURE_NEAREST_MODULATED;

        default:
            break;
    }

    return PR_MATERIAL_NONE;
}

int pr_command_batch_key_compatible(const PR_Command *a, const PR_Command *b)
{
    if (!a || !b || a->kind != b->kind) {
        return 0;
    }
    if (pr_command_material_class(a) != pr_command_material_class(b)) {
        return 0;
    }

    switch (a->kind) {
        case PR_CMD_CLEAR:
            return a->u.clear.color == b->u.clear.color;

        case PR_CMD_FILL_RECT:
            return a->u.fill_rect.color == b->u.fill_rect.color;

        case PR_CMD_FRAME_RECT:
            return a->u.frame_rect.color == b->u.frame_rect.color &&
                   a->u.frame_rect.thickness == b->u.frame_rect.thickness;

        case PR_CMD_LINE:
            return a->u.line.color == b->u.line.color;

        case PR_CMD_BLIT:
            return a->u.blit.source.pixels == b->u.blit.source.pixels &&
                   a->u.blit.source.width == b->u.blit.source.width &&
                   a->u.blit.source.height == b->u.blit.source.height &&
                   a->u.blit.source.stride_bytes == b->u.blit.source.stride_bytes &&
                   a->u.blit.source.format == b->u.blit.source.format &&
                   a->u.blit.modulate == b->u.blit.modulate &&
                   a->u.blit.filter_mode == b->u.blit.filter_mode;

        default:
            break;
    }

    return 0;
}

void pr_command_buffer_init(PR_CommandBuffer *buffer)
{
    if (!buffer) {
        return;
    }

    buffer->items = (PR_Command *)0;
    buffer->count = 0;
    buffer->capacity = 0;
}

void pr_command_buffer_reset(PR_CommandBuffer *buffer)
{
    if (!buffer) {
        return;
    }

    buffer->count = 0;
}

void pr_command_buffer_destroy(PR_CommandBuffer *buffer)
{
    if (!buffer) {
        return;
    }

    if (buffer->items) {
        free(buffer->items);
    }
    buffer->items = (PR_Command *)0;
    buffer->count = 0;
    buffer->capacity = 0;
}

int pr_command_buffer_reserve(PR_CommandBuffer *buffer, int capacity)
{
    PR_Command *new_items;
    size_t bytes;

    if (!buffer || capacity < 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (capacity <= buffer->capacity) {
        return PR_OK;
    }

    bytes = (size_t)capacity * sizeof(PR_Command);
    new_items = (PR_Command *)malloc(bytes);
    if (!new_items) {
        return PR_ERR_OOM;
    }

    if (buffer->items && buffer->count > 0) {
        memcpy(new_items, buffer->items, (size_t)buffer->count * sizeof(PR_Command));
    }
    if (buffer->items) {
        free(buffer->items);
    }

    buffer->items = new_items;
    buffer->capacity = capacity;
    return PR_OK;
}

int pr_command_buffer_append(PR_CommandBuffer *buffer, const PR_Command *command)
{
    int new_capacity;
    int rc;

    if (!buffer || !command) {
        return PR_ERR_INVALID_ARG;
    }

    if (buffer->count >= buffer->capacity) {
        new_capacity = (buffer->capacity > 0) ? (buffer->capacity * 2) : 8;
        if (new_capacity <= buffer->count) {
            new_capacity = buffer->count + 1;
        }
        rc = pr_command_buffer_reserve(buffer, new_capacity);
        if (rc != PR_OK) {
            return rc;
        }
    }

    buffer->items[buffer->count] = *command;
    buffer->count += 1;
    return PR_OK;
}

void pr_command_buffer_to_list(const PR_CommandBuffer *buffer, PR_CommandList *out_list)
{
    if (!out_list) {
        return;
    }

    if (!buffer) {
        out_list->items = (const PR_Command *)0;
        out_list->count = 0;
        return;
    }

    out_list->items = buffer->items;
    out_list->count = buffer->count;
}

int pr_command_buffer_push_clear(PR_CommandBuffer *buffer, pr_u32 color)
{
    PR_Command command;

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_CLEAR;
    command.u.clear.color = color;
    return pr_command_buffer_append(buffer, &command);
}

int pr_command_buffer_push_fill_rect(PR_CommandBuffer *buffer,
                                     pr_fixed x,
                                     pr_fixed y,
                                     pr_fixed w,
                                     pr_fixed h,
                                     pr_u32 color)
{
    PR_Command command;

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_FILL_RECT;
    command.u.fill_rect.x = x;
    command.u.fill_rect.y = y;
    command.u.fill_rect.w = w;
    command.u.fill_rect.h = h;
    command.u.fill_rect.color = color;
    return pr_command_buffer_append(buffer, &command);
}

int pr_command_buffer_push_frame_rect(PR_CommandBuffer *buffer,
                                      pr_fixed x,
                                      pr_fixed y,
                                      pr_fixed w,
                                      pr_fixed h,
                                      pr_fixed thickness,
                                      pr_u32 color)
{
    PR_Command command;

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_FRAME_RECT;
    command.u.frame_rect.x = x;
    command.u.frame_rect.y = y;
    command.u.frame_rect.w = w;
    command.u.frame_rect.h = h;
    command.u.frame_rect.thickness = thickness;
    command.u.frame_rect.color = color;
    return pr_command_buffer_append(buffer, &command);
}

int pr_command_buffer_push_line(PR_CommandBuffer *buffer,
                                pr_fixed x0,
                                pr_fixed y0,
                                pr_fixed x1,
                                pr_fixed y1,
                                pr_u32 color)
{
    PR_Command command;

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_LINE;
    command.u.line.x0 = x0;
    command.u.line.y0 = y0;
    command.u.line.x1 = x1;
    command.u.line.y1 = y1;
    command.u.line.color = color;
    return pr_command_buffer_append(buffer, &command);
}

int pr_command_buffer_push_blit(PR_CommandBuffer *buffer,
                                const PR_FrameDesc *source,
                                pr_fixed x,
                                pr_fixed y,
                                pr_fixed w,
                                pr_fixed h,
                                pr_u32 modulate,
                                PR_FilterMode filter_mode)
{
    PR_Command command;

    if (!source || !source->pixels) {
        return PR_ERR_INVALID_ARG;
    }

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_BLIT;
    command.u.blit.source = *source;
    command.u.blit.x = x;
    command.u.blit.y = y;
    command.u.blit.w = w;
    command.u.blit.h = h;
    command.u.blit.modulate = modulate;
    command.u.blit.filter_mode = filter_mode;
    return pr_command_buffer_append(buffer, &command);
}

int pr_command_buffer_push_blit_subrect(PR_CommandBuffer *buffer,
                                        const PR_FrameDesc *source,
                                        const PR_RectI *source_rect,
                                        pr_fixed x,
                                        pr_fixed y,
                                        pr_fixed w,
                                        pr_fixed h,
                                        pr_u32 modulate,
                                        PR_FilterMode filter_mode)
{
    PR_FrameDesc subframe;
    int rc;

    rc = pr_frame_desc_subrect(source, source_rect, &subframe);
    if (rc != 0) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_command_buffer_push_blit(buffer,
                                       &subframe,
                                       x,
                                       y,
                                       w,
                                       h,
                                       modulate,
                                       filter_mode);
}


int pr_command_list_build_batches(const PR_CommandList *list,
                                  PR_CommandBatchDesc *out_batches,
                                  int max_batches,
                                  int *out_total_batches)
{
    int batch_count;
    int i;

    if (!list || list->count < 0 || (list->count > 0 && !list->items)) {
        return PR_ERR_INVALID_ARG;
    }
    if (max_batches < 0) {
        return PR_ERR_INVALID_ARG;
    }

    batch_count = 0;
    i = 0;
    while (i < list->count) {
        int start;
        int count;
        const PR_Command *seed;

        start = i;
        count = 1;
        seed = &list->items[start];
        i += 1;
        while (i < list->count && pr_command_batch_key_compatible(seed, &list->items[i])) {
            count += 1;
            i += 1;
        }

        if (out_batches && batch_count < max_batches) {
            out_batches[batch_count].kind = seed->kind;
            out_batches[batch_count].material_class = pr_command_material_class(seed);
            out_batches[batch_count].first_index = start;
            out_batches[batch_count].count = count;
        }
        batch_count += 1;
    }

    if (out_total_batches) {
        *out_total_batches = batch_count;
    }

    return PR_OK;
}
