#include "../pr_internal.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

typedef struct PR_DX9State {
    HWND hwnd;
    LPDIRECT3D9 d3d;
    LPDIRECT3DDEVICE9 device;
    LPDIRECT3DTEXTURE9 texture;
    D3DPRESENT_PARAMETERS pp;
    int texture_w;
    int texture_h;
    int backbuffer_w;
    int backbuffer_h;
    int device_lost;
} PR_DX9State;

static void pr_dx9_release_default_pool(PR_DX9State *state)
{
    if (!state) {
        return;
    }

    if (state->texture) {
        IDirect3DTexture9_Release(state->texture);
        state->texture = (LPDIRECT3DTEXTURE9)0;
    }
    state->texture_w = 0;
    state->texture_h = 0;
}

static int pr_dx9_configure_state(PR_DX9State *state)
{
    D3DVIEWPORT9 vp;

    if (!state || !state->device) {
        return PR_ERR_STATE;
    }

    IDirect3DDevice9_SetRenderState(state->device, D3DRS_LIGHTING, FALSE);
    IDirect3DDevice9_SetRenderState(state->device, D3DRS_CULLMODE, D3DCULL_NONE);
    IDirect3DDevice9_SetRenderState(state->device, D3DRS_ZENABLE, D3DZB_FALSE);
    IDirect3DDevice9_SetRenderState(state->device, D3DRS_ALPHABLENDENABLE, FALSE);
    IDirect3DDevice9_SetSamplerState(state->device, 0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    IDirect3DDevice9_SetSamplerState(state->device, 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    IDirect3DDevice9_SetSamplerState(state->device, 0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    IDirect3DDevice9_SetSamplerState(state->device, 0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    IDirect3DDevice9_SetTextureStageState(state->device, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    IDirect3DDevice9_SetTextureStageState(state->device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    IDirect3DDevice9_SetTextureStageState(state->device, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    IDirect3DDevice9_SetTextureStageState(state->device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

    ZeroMemory(&vp, sizeof(vp));
    vp.X = 0u;
    vp.Y = 0u;
    vp.Width = (DWORD)((state->backbuffer_w > 0) ? state->backbuffer_w : 1);
    vp.Height = (DWORD)((state->backbuffer_h > 0) ? state->backbuffer_h : 1);
    vp.MinZ = 0.0f;
    vp.MaxZ = 1.0f;
    if (FAILED(IDirect3DDevice9_SetViewport(state->device, &vp))) {
        return PR_ERR_PRESENT_FAILED;
    }

    return PR_OK;
}

static int pr_dx9_reset_device(PR_DX9State *state, int width, int height)
{
    HRESULT hr;

    if (!state || !state->device) {
        return PR_ERR_STATE;
    }

    if (width <= 0) {
        width = 1;
    }
    if (height <= 0) {
        height = 1;
    }

    pr_dx9_release_default_pool(state);

    state->pp.BackBufferWidth = (UINT)width;
    state->pp.BackBufferHeight = (UINT)height;

    hr = IDirect3DDevice9_Reset(state->device, &state->pp);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    state->backbuffer_w = width;
    state->backbuffer_h = height;
    state->device_lost = 0;
    return pr_dx9_configure_state(state);
}

static int pr_dx9_ensure_device_ready(PR_DX9State *state)
{
    HRESULT hr;

    if (!state || !state->device) {
        return PR_ERR_STATE;
    }

    hr = IDirect3DDevice9_TestCooperativeLevel(state->device);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (hr == D3DERR_DEVICENOTRESET) {
        return pr_dx9_reset_device(state, state->backbuffer_w, state->backbuffer_h);
    }
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    state->device_lost = 0;
    return PR_OK;
}

static int pr_dx9_ensure_texture(PR_DX9State *state, const PR_TargetDesc *stage)
{
    HRESULT hr;

    if (!state || !stage) {
        return PR_ERR_INVALID_ARG;
    }

    if (state->texture && state->texture_w == stage->width && state->texture_h == stage->height) {
        return PR_OK;
    }

    pr_dx9_release_default_pool(state);

    state->texture_w = stage->width;
    state->texture_h = stage->height;

    hr = IDirect3DDevice9_CreateTexture(state->device,
                                        stage->width,
                                        stage->height,
                                        1,
                                        D3DUSAGE_DYNAMIC,
                                        D3DFMT_A8R8G8B8,
                                        D3DPOOL_DEFAULT,
                                        &state->texture,
                                        0);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (FAILED(hr) || !state->texture) {
        state->texture_w = 0;
        state->texture_h = 0;
        return PR_ERR_PRESENT_FAILED;
    }

    return PR_OK;
}

static int pr_dx9_upload_texture(PR_DX9State *state, const PR_TargetDesc *stage)
{
    D3DLOCKED_RECT rect;
    HRESULT hr;
    int y;
    const pr_u8 *src_row;

    if (!state || !stage || !state->texture) {
        return PR_ERR_INVALID_ARG;
    }

    hr = IDirect3DTexture9_LockRect(state->texture, 0, &rect, 0, D3DLOCK_DISCARD);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    src_row = (const pr_u8 *)stage->pixels;
    for (y = 0; y < stage->height; ++y) {
        memcpy(((pr_u8 *)rect.pBits) + ((size_t)y * (size_t)rect.Pitch),
               src_row + ((size_t)y * (size_t)stage->stride_bytes),
               (size_t)stage->width * 4u);
    }

    IDirect3DTexture9_UnlockRect(state->texture, 0);
    return PR_OK;
}

static int pr_dx9_create(PR_Presenter *presenter)
{
    HRESULT hr;
    PR_DX9State *state;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }
    if (presenter->surface.platform != PR_PLATFORM_WIN32 ||
        !presenter->surface.handle.win32.hwnd) {
        return PR_ERR_PLATFORM;
    }

    state = (PR_DX9State *)calloc(1u, sizeof(PR_DX9State));
    if (!state) {
        return PR_ERR_OOM;
    }

    state->hwnd = (HWND)presenter->surface.handle.win32.hwnd;
    state->backbuffer_w = presenter->stage.width;
    state->backbuffer_h = presenter->stage.height;

    state->d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!state->d3d) {
        free(state);
        return PR_ERR_UNSUPPORTED;
    }

    ZeroMemory(&state->pp, sizeof(state->pp));
    state->pp.Windowed = TRUE;
    state->pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    state->pp.BackBufferFormat = D3DFMT_UNKNOWN;
    state->pp.BackBufferCount = 1;
    state->pp.BackBufferWidth = (UINT)((state->backbuffer_w > 0) ? state->backbuffer_w : 1);
    state->pp.BackBufferHeight = (UINT)((state->backbuffer_h > 0) ? state->backbuffer_h : 1);
    state->pp.hDeviceWindow = state->hwnd;
    state->pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    hr = IDirect3D9_CreateDevice(state->d3d,
                                 D3DADAPTER_DEFAULT,
                                 D3DDEVTYPE_HAL,
                                 state->hwnd,
                                 D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE,
                                 &state->pp,
                                 &state->device);
    if (FAILED(hr) || !state->device) {
        IDirect3D9_Release(state->d3d);
        free(state);
        return PR_ERR_UNSUPPORTED;
    }

    presenter->backend_state = state;
    presenter->caps.cpu_present = 0;
    presenter->caps.native_window = 1;
    presenter->caps.gpu_texture_upload = 1;
    presenter->caps.vsync_control = 0;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 1;
    presenter->caps.shader_postfx_ready = 0;
    return pr_dx9_configure_state(state);
}

static void pr_dx9_destroy(PR_Presenter *presenter)
{
    PR_DX9State *state;

    state = (PR_DX9State *)presenter->backend_state;
    if (!state) {
        return;
    }

    pr_dx9_release_default_pool(state);

    if (state->device) {
        IDirect3DDevice9_Release(state->device);
    }
    if (state->d3d) {
        IDirect3D9_Release(state->d3d);
    }

    free(state);
    presenter->backend_state = 0;
}

static int pr_dx9_resize(PR_Presenter *presenter, int width, int height)
{
    PR_DX9State *state;

    state = (PR_DX9State *)presenter->backend_state;
    if (!state || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    state->backbuffer_w = width;
    state->backbuffer_h = height;
    return pr_dx9_reset_device(state, width, height);
}

static int pr_dx9_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    PR_DX9State *state;
    HRESULT hr;
    int rc;

    state = (PR_DX9State *)presenter->backend_state;
    if (!state || !stage) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_dx9_ensure_device_ready(state);
    if (rc != PR_OK) {
        return rc;
    }

    rc = pr_dx9_ensure_texture(state, stage);
    if (rc != PR_OK) {
        return rc;
    }

    rc = pr_dx9_upload_texture(state, stage);
    if (rc != PR_OK) {
        return rc;
    }

    hr = IDirect3DDevice9_Clear(state->device, 0, 0, D3DCLEAR_TARGET, 0xFF000000u, 1.0f, 0);
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    hr = IDirect3DDevice9_BeginScene(state->device);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    {
        struct PR_Vtx {
            float x;
            float y;
            float z;
            float rhw;
            float u;
            float v;
        } quad[4];
        D3DVIEWPORT9 vp;

        ZeroMemory(&vp, sizeof(vp));
        vp.X = 0u;
        vp.Y = 0u;
        vp.Width = (DWORD)((state->backbuffer_w > 0) ? state->backbuffer_w : stage->width);
        vp.Height = (DWORD)((state->backbuffer_h > 0) ? state->backbuffer_h : stage->height);
        vp.MinZ = 0.0f;
        vp.MaxZ = 1.0f;
        IDirect3DDevice9_SetViewport(state->device, &vp);

        quad[0].x = -0.5f;                                quad[0].y = -0.5f;
        quad[1].x = (float)vp.Width - 0.5f;               quad[1].y = -0.5f;
        quad[2].x = (float)vp.Width - 0.5f;               quad[2].y = (float)vp.Height - 0.5f;
        quad[3].x = -0.5f;                                quad[3].y = (float)vp.Height - 0.5f;

        quad[0].z = quad[1].z = quad[2].z = quad[3].z = 0.0f;
        quad[0].rhw = quad[1].rhw = quad[2].rhw = quad[3].rhw = 1.0f;
        quad[0].u = 0.0f; quad[0].v = 0.0f;
        quad[1].u = 1.0f; quad[1].v = 0.0f;
        quad[2].u = 1.0f; quad[2].v = 1.0f;
        quad[3].u = 0.0f; quad[3].v = 1.0f;

        IDirect3DDevice9_SetTexture(state->device, 0, (IDirect3DBaseTexture9 *)state->texture);
        hr = IDirect3DDevice9_SetFVF(state->device, D3DFVF_XYZRHW | D3DFVF_TEX1);
        if (FAILED(hr)) {
            IDirect3DDevice9_EndScene(state->device);
            return PR_ERR_PRESENT_FAILED;
        }

        hr = IDirect3DDevice9_DrawPrimitiveUP(state->device,
                                              D3DPT_TRIANGLEFAN,
                                              2,
                                              quad,
                                              sizeof(quad[0]));
        if (FAILED(hr)) {
            IDirect3DDevice9_EndScene(state->device);
            return PR_ERR_PRESENT_FAILED;
        }
    }

    hr = IDirect3DDevice9_EndScene(state->device);
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    hr = IDirect3DDevice9_Present(state->device, 0, 0, 0, 0);
    if (hr == D3DERR_DEVICELOST) {
        state->device_lost = 1;
        return PR_ERR_DEVICE_LOST;
    }
    if (FAILED(hr)) {
        return PR_ERR_PRESENT_FAILED;
    }

    return PR_OK;
}

#else

static int pr_dx9_create(PR_Presenter *presenter)
{
    (void)presenter;
    return PR_ERR_UNSUPPORTED;
}

static void pr_dx9_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_dx9_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_ERR_UNSUPPORTED;
}

static int pr_dx9_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_ERR_UNSUPPORTED;
}

#endif

const PR_BackendOps *pr_backend_ops_win32_dx9(void)
{
    static const PR_BackendOps ops = {
        "win32-dx9",
        pr_dx9_create,
        pr_dx9_destroy,
        pr_dx9_resize,
        pr_dx9_present,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *))0,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *, int))0
    };

    return &ops;
}
