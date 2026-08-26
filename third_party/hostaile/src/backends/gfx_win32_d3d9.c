/* gfx_win32_d3d9.c - Win32 Direct3D9 backend */

#if defined(_WIN32)

#include <windows.h>
#include <d3d9.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct Win32_D3D9State {
    HWND hwnd;
    IDirect3D9* d3d;
    IDirect3DDevice9* dev;
    D3DPRESENT_PARAMETERS pp;
} Win32_D3D9State;

static void d3d9_release(Win32_D3D9State* st)
{
    if (!st) return;

    if (st->dev) {
        st->dev->lpVtbl->Release(st->dev);
        st->dev = NULL;
    }
    if (st->d3d) {
        st->d3d->lpVtbl->Release(st->d3d);
        st->d3d = NULL;
    }
}

static Host_Result d3d9_create_device(Win32_D3D9State* st, int w, int h, int vsync)
{
    HRESULT hr;

    if (!st) return HOSTA_ERROR_ARGUMENT;

    st->d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!st->d3d) return HOSTA_ERROR_BACKEND;

    memset(&st->pp, 0, sizeof(st->pp));
    st->pp.Windowed = TRUE;
    st->pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    st->pp.BackBufferFormat = D3DFMT_UNKNOWN;
    st->pp.BackBufferWidth  = (UINT)(w > 0 ? w : 0);
    st->pp.BackBufferHeight = (UINT)(h > 0 ? h : 0);
    st->pp.BackBufferCount = 1;
    st->pp.hDeviceWindow = st->hwnd;
    st->pp.PresentationInterval = vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;

    hr = st->d3d->lpVtbl->CreateDevice(
        st->d3d,
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        st->hwnd,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING,
        &st->pp,
        &st->dev
    );

    if (FAILED(hr) || !st->dev) {
        d3d9_release(st);
        return HOSTA_ERROR_BACKEND;
    }

    return HOSTA_OK;
}

static Host_Result win32_d3d9_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    Win32_D3D9State* st;
    Host_NativeHandle h;
    Host_Result r;
    int cw, ch;
    int vsync;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_WIN32_HWND, &h);
    if (r != HOSTA_OK || !h.ptr) return HOSTA_ERROR_BACKEND;

    host_window_get_client_size(owner_window, &cw, &ch);
    vsync = desc ? desc->vsync : 0;

    st = (Win32_D3D9State*)malloc(sizeof(Win32_D3D9State));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(Win32_D3D9State));

    st->hwnd = (HWND)h.ptr;

    r = d3d9_create_device(st, cw, ch, vsync);
    if (r != HOSTA_OK) {
        free(st);
        return r;
    }

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void win32_d3d9_destroy(void* gfx_state)
{
    Win32_D3D9State* st = (Win32_D3D9State*)gfx_state;
    if (!st) return;
    d3d9_release(st);
    free(st);
}

static Host_Result win32_d3d9_resize(void* gfx_state, int w, int h)
{
    Win32_D3D9State* st = (Win32_D3D9State*)gfx_state;
    HRESULT hr;

    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->dev) return HOSTA_ERROR_NOT_READY;

    st->pp.BackBufferWidth = (UINT)(w > 0 ? w : 0);
    st->pp.BackBufferHeight = (UINT)(h > 0 ? h : 0);

    hr = st->dev->lpVtbl->Reset(st->dev, &st->pp);
    if (FAILED(hr)) {
        return HOSTA_ERROR_BACKEND;
    }
    return HOSTA_OK;
}

static Host_Result win32_d3d9_make_current(void* gfx_state)
{
    (void)gfx_state;
    return HOSTA_OK; /* no-op */
}

static Host_Result win32_d3d9_present(void* gfx_state)
{
    Win32_D3D9State* st = (Win32_D3D9State*)gfx_state;
    HRESULT hr;

    if (!st || !st->dev) return HOSTA_ERROR_NOT_READY;

    hr = st->dev->lpVtbl->Present(st->dev, NULL, NULL, NULL, NULL);
    if (FAILED(hr)) {
        return HOSTA_ERROR_BACKEND;
    }
    return HOSTA_OK;
}

static Host_Result win32_d3d9_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    (void)gfx_state;
    (void)out;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void win32_d3d9_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result win32_d3d9_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Win32_D3D9State* st = (Win32_D3D9State*)gfx_state;

    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_WIN32_HWND) {
        out->ptr = (void*)st->hwnd;
        out->uptr = (HostA_UPTR)st->hwnd;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_D3D9_DEVICE) {
        out->ptr = (void*)st->dev;
        out->uptr = (HostA_UPTR)st->dev;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_D3D9_OBJECT) {
        out->ptr = (void*)st->d3d;
        out->uptr = (HostA_UPTR)st->d3d;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_win32_d3d9_vt = {
    "win32_d3d9",
    win32_d3d9_create,
    win32_d3d9_destroy,
    win32_d3d9_resize,
    win32_d3d9_make_current,
    win32_d3d9_present,
    win32_d3d9_lock_pixels,
    win32_d3d9_unlock_pixels,
    win32_d3d9_query
};

void hostaile_register_gfx_win32_d3d9(void)
{
    host_register_gfx_backend(&g_win32_d3d9_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_win32_d3d9(void) { }
#endif
