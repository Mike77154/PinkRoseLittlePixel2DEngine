/* gfx_cocoa_opengl.m - macOS NSOpenGLContext backend (Objective-C)
 *
 * NOTE: OpenGL is deprecated on macOS, but still available on many versions.
 * To disable: define HOSTAILE_DISABLE_COCOA_OPENGL.
 */

#if defined(__APPLE__) && !defined(HOSTAILE_DISABLE_COCOA) && !defined(HOSTAILE_DISABLE_COCOA_OPENGL)

#import <Cocoa/Cocoa.h>
#import <OpenGL/gl3.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct Cocoa_GLState {
    NSWindow* window;
    NSView* view;
    NSOpenGLContext* ctx;
    NSOpenGLPixelFormat* pf;

    int vsync;
} Cocoa_GLState;

static Host_Result cocoa_gl_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    Cocoa_GLState* st;
    Host_NativeHandle h;
    Host_Result r;
    NSWindow* win;
    NSView* view;
    NSOpenGLPixelFormatAttribute attrs[32];
    int ai;
    GLint swap;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_NATIVE_WINDOW, &h);
    if (r != HOSTA_OK || !h.ptr) return HOSTA_ERROR_BACKEND;

    win = (NSWindow*)h.ptr;
    view = [win contentView];

    st = (Cocoa_GLState*)malloc(sizeof(Cocoa_GLState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(Cocoa_GLState));

    st->window = win;
    st->view = view;
    st->vsync = desc ? desc->vsync : 0;

    /* Pixel format attributes (best-effort) */
    ai = 0;
    attrs[ai++] = NSOpenGLPFAOpenGLProfile;
    attrs[ai++] = NSOpenGLProfileVersion3_2Core;
    attrs[ai++] = NSOpenGLPFADoubleBuffer;
    attrs[ai++] = NSOpenGLPFAAccelerated;
    attrs[ai++] = NSOpenGLPFAColorSize; attrs[ai++] = 24;
    attrs[ai++] = NSOpenGLPFADepthSize; attrs[ai++] = 24;
    attrs[ai++] = 0;

    st->pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
    if (!st->pf) {
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    st->ctx = [[NSOpenGLContext alloc] initWithFormat:st->pf shareContext:nil];
    if (!st->ctx) {
        [st->pf release];
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    [st->ctx setView:view];
    [st->ctx makeCurrentContext];

    swap = st->vsync ? 1 : 0;
    [st->ctx setValues:&swap forParameter:NSOpenGLCPSwapInterval];

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void cocoa_gl_destroy(void* gfx_state)
{
    Cocoa_GLState* st = (Cocoa_GLState*)gfx_state;
    if (!st) return;

    [NSOpenGLContext clearCurrentContext];

    if (st->ctx) {
        [st->ctx release];
        st->ctx = nil;
    }
    if (st->pf) {
        [st->pf release];
        st->pf = nil;
    }

    free(st);
}

static Host_Result cocoa_gl_resize(void* gfx_state, int w, int h)
{
    Cocoa_GLState* st = (Cocoa_GLState*)gfx_state;
    (void)w;
    (void)h;
    if (!st || !st->ctx) return HOSTA_ERROR_ARGUMENT;
    [st->ctx update];
    return HOSTA_OK;
}

static Host_Result cocoa_gl_make_current(void* gfx_state)
{
    Cocoa_GLState* st = (Cocoa_GLState*)gfx_state;
    if (!st || !st->ctx) return HOSTA_ERROR_ARGUMENT;
    [st->ctx makeCurrentContext];
    return HOSTA_OK;
}

static Host_Result cocoa_gl_present(void* gfx_state)
{
    Cocoa_GLState* st = (Cocoa_GLState*)gfx_state;
    if (!st || !st->ctx) return HOSTA_ERROR_ARGUMENT;
    [st->ctx flushBuffer];
    return HOSTA_OK;
}

static Host_Result cocoa_gl_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    (void)gfx_state;
    (void)out;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void cocoa_gl_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result cocoa_gl_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Cocoa_GLState* st = (Cocoa_GLState*)gfx_state;
    if (!st || !out) return HOSTA_ERROR_ARGUMENT;

    out->ptr = 0;
    out->uptr = 0;

    /* No specific iids defined for NSOpenGLContext in the core header yet. */
    if (iid == HOSTA_IID_NATIVE_WINDOW) {
        out->ptr = (void*)st->window;
        out->uptr = (HostA_UPTR)st->window;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_cocoa_opengl_vt = {
    "cocoa_opengl",
    cocoa_gl_create,
    cocoa_gl_destroy,
    cocoa_gl_resize,
    cocoa_gl_make_current,
    cocoa_gl_present,
    cocoa_gl_lock_pixels,
    cocoa_gl_unlock_pixels,
    cocoa_gl_query
};

void hostaile_register_gfx_cocoa_opengl(void)
{
    host_register_gfx_backend(&g_cocoa_opengl_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_cocoa_opengl(void) { }
#endif
