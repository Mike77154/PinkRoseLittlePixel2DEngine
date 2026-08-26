#ifndef PRESENTER_GL_H
#define PRESENTER_GL_H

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

typedef struct PresenterGL PresenterGL;

int  presenter_gl_create(PresenterGL **out_presenter, HWND hwnd, int cw, int ch);
void presenter_gl_destroy(PresenterGL *presenter);
int  presenter_gl_resize(PresenterGL *presenter, int cw, int ch);
int  presenter_gl_present_frame(PresenterGL *presenter,
                                const GFX_Color *fb,
                                int w,
                                int h,
                                int cw,
                                int ch);

int  presenter_gl_init(HWND hwnd);
void presenter_gl_shutdown(void);
int  presenter_gl_present(HWND hwnd,
                          const GFX_Color *fb,
                          int w,
                          int h,
                          int cw,
                          int ch);

#endif
