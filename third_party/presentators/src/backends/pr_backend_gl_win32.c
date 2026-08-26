#include "../pr_internal.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>

#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT 0x80E1
#endif

typedef struct PR_GLState {
    HWND hwnd;
    HDC hdc;
    HGLRC hglrc;
    GLuint texture;
    int texture_w;
    int texture_h;
} PR_GLState;

static int pr_gl_make_current(PR_GLState *state)
{
    if (!state || !state->hdc || !state->hglrc) {
        return PR_ERR_STATE;
    }

    if (!wglMakeCurrent(state->hdc, state->hglrc)) {
        return PR_ERR_STATE;
    }

    return PR_OK;
}

static int pr_gl_select_or_validate_pixel_format(PR_GLState *state)
{
    PIXELFORMATDESCRIPTOR requested;
    PIXELFORMATDESCRIPTOR actual;
    int pf;

    if (!state || !state->hdc) {
        return PR_ERR_INVALID_ARG;
    }

    ZeroMemory(&requested, sizeof(requested));
    requested.nSize = sizeof(requested);
    requested.nVersion = 1;
    requested.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    requested.iPixelType = PFD_TYPE_RGBA;
    requested.cColorBits = 32;
    requested.iLayerType = PFD_MAIN_PLANE;

    pf = GetPixelFormat(state->hdc);
    if (pf != 0) {
        ZeroMemory(&actual, sizeof(actual));
        if (!DescribePixelFormat(state->hdc, pf, sizeof(actual), &actual)) {
            return PR_ERR_STATE;
        }
        if (!(actual.dwFlags & PFD_DRAW_TO_WINDOW) ||
            !(actual.dwFlags & PFD_SUPPORT_OPENGL)) {
            return PR_ERR_UNSUPPORTED;
        }
        return PR_OK;
    }

    pf = ChoosePixelFormat(state->hdc, &requested);
    if (pf == 0) {
        return PR_ERR_UNSUPPORTED;
    }

    if (!SetPixelFormat(state->hdc, pf, &requested)) {
        return PR_ERR_STATE;
    }

    return PR_OK;
}

static int pr_gl_setup_context(PR_GLState *state)
{
    int rc;

    rc = pr_gl_select_or_validate_pixel_format(state);
    if (rc != PR_OK) {
        return rc;
    }

    state->hglrc = wglCreateContext(state->hdc);
    if (!state->hglrc) {
        return PR_ERR_STATE;
    }

    rc = pr_gl_make_current(state);
    if (rc != PR_OK) {
        wglDeleteContext(state->hglrc);
        state->hglrc = (HGLRC)0;
        return rc;
    }

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glGenTextures(1, &state->texture);
    if (state->texture == 0u) {
        wglMakeCurrent((HDC)0, (HGLRC)0);
        wglDeleteContext(state->hglrc);
        state->hglrc = (HGLRC)0;
        return PR_ERR_STATE;
    }

    glBindTexture(GL_TEXTURE_2D, state->texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    return PR_OK;
}

static int pr_gl_create(PR_Presenter *presenter)
{
    PR_GLState *state;
    int rc;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }
    if (presenter->surface.platform != PR_PLATFORM_WIN32 ||
        !presenter->surface.handle.win32.hwnd) {
        return PR_ERR_PLATFORM;
    }

    state = (PR_GLState *)calloc(1u, sizeof(PR_GLState));
    if (!state) {
        return PR_ERR_OOM;
    }

    state->hwnd = (HWND)presenter->surface.handle.win32.hwnd;
    state->hdc = GetDC(state->hwnd);
    if (!state->hdc) {
        free(state);
        return PR_ERR_STATE;
    }

    rc = pr_gl_setup_context(state);
    if (rc != PR_OK) {
        ReleaseDC(state->hwnd, state->hdc);
        free(state);
        return rc;
    }

    presenter->backend_state = state;
    presenter->caps.cpu_present = 0;
    presenter->caps.native_window = 1;
    presenter->caps.gpu_texture_upload = 1;
    presenter->caps.vsync_control = 0;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 1;
    presenter->caps.shader_postfx_ready = 0;
    return PR_OK;
}

static void pr_gl_destroy(PR_Presenter *presenter)
{
    PR_GLState *state;

    state = (PR_GLState *)presenter->backend_state;
    if (!state) {
        return;
    }

    if (state->hglrc && state->hdc) {
        wglMakeCurrent(state->hdc, state->hglrc);
    }

    if (state->texture) {
        GLuint t;

        t = state->texture;
        state->texture = 0;
        glDeleteTextures(1, &t);
    }

    if (state->hglrc) {
        wglMakeCurrent((HDC)0, (HGLRC)0);
        wglDeleteContext(state->hglrc);
    }
    if (state->hdc && state->hwnd) {
        ReleaseDC(state->hwnd, state->hdc);
    }

    free(state);
    presenter->backend_state = 0;
}

static int pr_gl_resize(PR_Presenter *presenter, int width, int height)
{
    PR_GLState *state;
    int rc;

    state = (PR_GLState *)presenter->backend_state;
    if (!state || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_gl_make_current(state);
    if (rc != PR_OK) {
        return rc;
    }

    glViewport(0, 0, width, height);
    return PR_OK;
}

static int pr_gl_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    PR_GLState *state;
    int rc;

    state = (PR_GLState *)presenter->backend_state;
    if (!state || !stage) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_gl_make_current(state);
    if (rc != PR_OK) {
        return rc;
    }

    glViewport(0, 0, stage->width, stage->height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)stage->width, (double)stage->height, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glBindTexture(GL_TEXTURE_2D, state->texture);
    if (state->texture_w != stage->width || state->texture_h != stage->height) {
        state->texture_w = stage->width;
        state->texture_h = stage->height;
        glTexImage2D(GL_TEXTURE_2D,
                     0,
                     GL_RGBA,
                     stage->width,
                     stage->height,
                     0,
                     GL_BGRA_EXT,
                     GL_UNSIGNED_BYTE,
                     stage->pixels);
    } else {
        glTexSubImage2D(GL_TEXTURE_2D,
                        0,
                        0,
                        0,
                        stage->width,
                        stage->height,
                        GL_BGRA_EXT,
                        GL_UNSIGNED_BYTE,
                        stage->pixels);
    }

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2i(0, 0);
        glTexCoord2f(1.0f, 0.0f); glVertex2i(stage->width, 0);
        glTexCoord2f(1.0f, 1.0f); glVertex2i(stage->width, stage->height);
        glTexCoord2f(0.0f, 1.0f); glVertex2i(0, stage->height);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    if (!SwapBuffers(state->hdc)) {
        return PR_ERR_PRESENT_FAILED;
    }

    return PR_OK;
}

#else

static int pr_gl_create(PR_Presenter *presenter)
{
    (void)presenter;
    return PR_ERR_UNSUPPORTED;
}

static void pr_gl_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_gl_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_ERR_UNSUPPORTED;
}

static int pr_gl_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_ERR_UNSUPPORTED;
}

#endif

const PR_BackendOps *pr_backend_ops_win32_gl(void)
{
    static const PR_BackendOps ops = {
        "win32-opengl-legacy",
        pr_gl_create,
        pr_gl_destroy,
        pr_gl_resize,
        pr_gl_present,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *))0,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *, int))0
    };

    return &ops;
}
