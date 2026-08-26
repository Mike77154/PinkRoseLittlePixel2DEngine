#ifndef VK_PRESENTER_H
#define VK_PRESENTER_H

#include "include/presentators/pr_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VkPresenter VkPresenter;

int          vk_presenter_create_sized(VkPresenter **out_presenter,
                                       void *native_window,
                                       int width,
                                       int height);
VkPresenter *vk_presenter_create(void *native_window);
void         vk_presenter_destroy(VkPresenter *presenter);
int          vk_presenter_resize(VkPresenter *presenter, int width, int height);
int          vk_presenter_present(VkPresenter *presenter,
                                  const pr_u32 *src_00rrggbb,
                                  int src_w,
                                  int src_h);
int          vk_presenter_is_ready(const VkPresenter *presenter);

#ifdef __cplusplus
}
#endif

#endif
