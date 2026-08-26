#include "presenter_vk_wrap.h"
#include "vk_presenter.h"
#include "include/presentators/presentators.h"

#include <limits.h>
#include <stdlib.h>

struct PresenterVKWrap {
    VkPresenter *presenter;
    HWND hwnd;
    struct PresenterVKWrap *next_legacy;
};

static PresenterVKWrap *g_presenters = (PresenterVKWrap *)0;

static PresenterVKWrap *pr_find_legacy_presenter(HWND hwnd)
{
    PresenterVKWrap *node;

    node = g_presenters;
    while (node) {
        if (node->hwnd == hwnd) {
            return node;
        }
        node = node->next_legacy;
    }

    return (PresenterVKWrap *)0;
}

int presenter_vk_wrap_create(PresenterVKWrap **out_presenter, HWND hwnd, int cw, int ch)
{
    PresenterVKWrap *instance;
    int rc;

    if (!out_presenter || !hwnd || cw <= 0 || ch <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PresenterVKWrap *)0;
    instance = (PresenterVKWrap *)calloc(1u, sizeof(PresenterVKWrap));
    if (!instance) {
        return PR_ERR_OOM;
    }

    rc = vk_presenter_create_sized(&instance->presenter, (void *)hwnd, cw, ch);
    if (rc != PR_OK) {
        free(instance);
        return rc;
    }

    instance->hwnd = hwnd;
    *out_presenter = instance;
    return PR_OK;
}

void presenter_vk_wrap_destroy(PresenterVKWrap *presenter)
{
    if (!presenter) {
        return;
    }

    if (presenter->presenter) {
        vk_presenter_destroy(presenter->presenter);
    }
    free(presenter);
}

int presenter_vk_wrap_resize_instance(PresenterVKWrap *presenter, int cw, int ch)
{
    if (!presenter || !presenter->presenter) {
        return PR_ERR_INVALID_ARG;
    }

    return vk_presenter_resize(presenter->presenter, cw, ch);
}

int presenter_vk_wrap_present_frame(PresenterVKWrap *presenter,
                                    const GFX_Color *fb,
                                    int w,
                                    int h,
                                    int cw,
                                    int ch)
{
    int rc;

    if (!presenter || !presenter->presenter || !fb) {
        return PR_ERR_INVALID_ARG;
    }
    if (w <= 0 || h <= 0 || cw <= 0 || ch <= 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (w > (INT_MAX / 4)) {
        return PR_ERR_INVALID_ARG;
    }

    rc = presenter_vk_wrap_resize_instance(presenter, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    return vk_presenter_present(presenter->presenter, fb, w, h);
}

static int pr_ensure_legacy_presenter(PresenterVKWrap **out_presenter, HWND hwnd, int cw, int ch)
{
    PresenterVKWrap *instance;
    int rc;

    if (!out_presenter) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PresenterVKWrap *)0;
    instance = pr_find_legacy_presenter(hwnd);
    if (instance) {
        *out_presenter = instance;
        return PR_OK;
    }

    rc = presenter_vk_wrap_create(&instance, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    instance->next_legacy = g_presenters;
    g_presenters = instance;
    *out_presenter = instance;
    return PR_OK;
}

int presenter_vk_wrap_init(HWND hwnd)
{
    PresenterVKWrap *instance;

    return pr_ensure_legacy_presenter(&instance, hwnd, 640, 480);
}

void presenter_vk_wrap_shutdown(void)
{
    PresenterVKWrap *node;
    PresenterVKWrap *next;

    node = g_presenters;
    g_presenters = (PresenterVKWrap *)0;
    while (node) {
        next = node->next_legacy;
        presenter_vk_wrap_destroy(node);
        node = next;
    }
}

int presenter_vk_wrap_resize(int cw, int ch)
{
    PresenterVKWrap *node;
    int rc;
    int first_error;

    first_error = PR_OK;
    node = g_presenters;
    while (node) {
        rc = presenter_vk_wrap_resize_instance(node, cw, ch);
        if (rc != PR_OK && first_error == PR_OK) {
            first_error = rc;
        }
        node = node->next_legacy;
    }

    return first_error;
}

int presenter_vk_wrap_present(HWND hwnd,
                              const GFX_Color *fb,
                              int w,
                              int h,
                              int cw,
                              int ch)
{
    PresenterVKWrap *instance;
    int rc;

    if (!hwnd) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_ensure_legacy_presenter(&instance, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    return presenter_vk_wrap_present_frame(instance, fb, w, h, cw, ch);
}
