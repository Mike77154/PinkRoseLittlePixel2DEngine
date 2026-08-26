#ifndef PR_COMMANDS_H
#define PR_COMMANDS_H

#include "pr_fixed.h"
#include "pr_surface.h"

PR_EXTERN_C_BEGIN

typedef enum PR_CommandKind {
    PR_CMD_CLEAR = 1,
    PR_CMD_FILL_RECT = 2,
    PR_CMD_FRAME_RECT = 3,
    PR_CMD_LINE = 4,
    PR_CMD_BLIT = 5
} PR_CommandKind;

typedef struct PR_ClearCommand {
    pr_u32 color;
} PR_ClearCommand;

typedef struct PR_FillRectCommand {
    pr_fixed x;
    pr_fixed y;
    pr_fixed w;
    pr_fixed h;
    pr_u32 color;
} PR_FillRectCommand;

typedef struct PR_FrameRectCommand {
    pr_fixed x;
    pr_fixed y;
    pr_fixed w;
    pr_fixed h;
    pr_fixed thickness;
    pr_u32 color;
} PR_FrameRectCommand;

typedef struct PR_LineCommand {
    pr_fixed x0;
    pr_fixed y0;
    pr_fixed x1;
    pr_fixed y1;
    pr_u32 color;
} PR_LineCommand;

typedef struct PR_BlitCommand {
    PR_FrameDesc source;
    pr_fixed x;
    pr_fixed y;
    pr_fixed w;
    pr_fixed h;
    pr_u32 modulate;
    PR_FilterMode filter_mode;
} PR_BlitCommand;

typedef struct PR_Command {
    PR_CommandKind kind;
    union {
        PR_ClearCommand clear;
        PR_FillRectCommand fill_rect;
        PR_FrameRectCommand frame_rect;
        PR_LineCommand line;
        PR_BlitCommand blit;
    } u;
} PR_Command;

typedef struct PR_CommandList {
    const PR_Command *items;
    int count;
} PR_CommandList;

PR_EXTERN_C_END

#endif
