#ifndef PRESENTER_VK_WRAP_H
#define PRESENTER_VK_WRAP_H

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

typedef struct PresenterVKWrap PresenterVKWrap;

int  presenter_vk_wrap_create(PresenterVKWrap **out_presenter, HWND hwnd, int cw, int ch);
void presenter_vk_wrap_destroy(PresenterVKWrap *presenter);
int  presenter_vk_wrap_resize_instance(PresenterVKWrap *presenter, int cw, int ch);
int  presenter_vk_wrap_present_frame(PresenterVKWrap *presenter,
                                     const GFX_Color *fb,
                                     int w,
                                     int h,
                                     int cw,
                                     int ch);

int  presenter_vk_wrap_init(HWND hwnd);
void presenter_vk_wrap_shutdown(void);
int  presenter_vk_wrap_resize(int cw, int ch);
int  presenter_vk_wrap_present(HWND hwnd,
                               const GFX_Color *fb,
                               int w,
                               int h,
                               int cw,
                               int ch);

#endif
