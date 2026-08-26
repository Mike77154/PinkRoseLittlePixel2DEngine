#ifndef PRESENTER_GDI_H
#define PRESENTER_GDI_H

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

typedef struct PresenterGDI PresenterGDI;

int  presenter_gdi_create(PresenterGDI **out_presenter, HWND hwnd, int cw, int ch);
void presenter_gdi_destroy(PresenterGDI *presenter);
int  presenter_gdi_resize(PresenterGDI *presenter, int cw, int ch);
int  presenter_gdi_present_frame(PresenterGDI *presenter,
                                 const GFX_Color *fb,
                                 int w,
                                 int h,
                                 int cw,
                                 int ch);

void presenter_gdi_shutdown(void);
int  presenter_gdi_present(HWND hwnd,
                           const GFX_Color *fb,
                           int w,
                           int h,
                           int cw,
                           int ch);

#endif
