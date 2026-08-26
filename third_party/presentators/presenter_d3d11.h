#ifndef PRESENTER_D3D11_H
#define PRESENTER_D3D11_H

#include "include/presentators/pr_presenter.h"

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

typedef struct PresenterD3D11 PresenterD3D11;

int  presenter_d3d11_create(PresenterD3D11 **out_presenter, HWND hwnd, int cw, int ch);
void presenter_d3d11_destroy(PresenterD3D11 *presenter);
int  presenter_d3d11_resize(PresenterD3D11 *presenter, int cw, int ch);
int  presenter_d3d11_present_frame(PresenterD3D11 *presenter,
                                   const GFX_Color *fb,
                                   int w,
                                   int h,
                                   int cw,
                                   int ch);
int  presenter_d3d11_set_policy(PresenterD3D11 *presenter, const PR_OutputPolicy *policy);
int  presenter_d3d11_set_postfx(PresenterD3D11 *presenter, const PR_PostFXDesc *postfx);

int  presenter_d3d11_init(HWND hwnd);
void presenter_d3d11_shutdown(void);
int  presenter_d3d11_present(HWND hwnd,
                             const GFX_Color *fb,
                             int w,
                             int h,
                             int cw,
                             int ch);

#endif
