#ifndef PRESENTER_DX9_H
#define PRESENTER_DX9_H

#include "include/presentators/pr_types.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
typedef void *HWND;
#endif

#ifndef PR_GFX_COLOR_DEFINED
#define PR_GFX_COLOR_DEFINED 1
typedef pr_u32 GFX_Color;
#endif

typedef struct PresenterDX9 PresenterDX9;

int  presenter_dx9_create(PresenterDX9 **out_presenter, HWND hwnd, int cw, int ch);
void presenter_dx9_destroy(PresenterDX9 *presenter);
int  presenter_dx9_resize(PresenterDX9 *presenter, int cw, int ch);
int  presenter_dx9_present_frame(PresenterDX9 *presenter,
                                 const GFX_Color *fb,
                                 int w,
                                 int h,
                                 int cw,
                                 int ch);

int  presenter_dx9_init(HWND hwnd);
void presenter_dx9_shutdown(void);
int  presenter_dx9_present(HWND hwnd,
                           const GFX_Color *fb,
                           int w,
                           int h,
                           int cw,
                           int ch);

#endif
