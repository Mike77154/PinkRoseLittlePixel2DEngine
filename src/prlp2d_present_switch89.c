#include "prlp2d_present_switch89.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>
#include <d3d9.h>
#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT 0x80E1
#endif
#endif

static void prlp2dp89_copy(char *dst, int cap, const char *src)
{
    int i;
    if (!dst || cap <= 0) return;
    i = 0;
    if (src) while (src[i] && i + 1 < cap) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}

static int prlp2dp89_ieq(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;
    if (!a || !b) return 0;
    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a++);
        cb = (unsigned char)tolower((unsigned char)*b++);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static char *prlp2dp89_trim(char *s)
{
    char *e;
    if (!s) return s;
    while (*s && isspace((unsigned char)*s)) ++s;
    e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) --e;
    *e = '\0';
    return s;
}

static unsigned int prlp2dp89_hash(const char *s)
{
    unsigned int h;
    unsigned char c;
    h = 2166136261U;
    if (!s) return h;
    while (*s) {
        c = (unsigned char)*s++;
        h ^= (unsigned int)c;
        h *= 16777619U;
    }
    return h;
}

const char *prlp2dp89_backend_name(int backend)
{
    switch (backend) {
    case PRLP2DP89_BACKEND_GDI: return "gdi";
    case PRLP2DP89_BACKEND_DIRECTX: return "directx";
    case PRLP2DP89_BACKEND_OPENGL: return "opengl";
    default: return "memory";
    }
}

int prlp2dp89_backend_from_name(const char *name)
{
    if (!name) return PRLP2DP89_BACKEND_MEMORY;
    if (prlp2dp89_ieq(name, "gdi") || prlp2dp89_ieq(name, "win32-gdi")) return PRLP2DP89_BACKEND_GDI;
    if (prlp2dp89_ieq(name, "directx") || prlp2dp89_ieq(name, "dx") || prlp2dp89_ieq(name, "dx9") || prlp2dp89_ieq(name, "d3d9")) return PRLP2DP89_BACKEND_DIRECTX;
    if (prlp2dp89_ieq(name, "opengl") || prlp2dp89_ieq(name, "gl") || prlp2dp89_ieq(name, "wgl")) return PRLP2DP89_BACKEND_OPENGL;
    return PRLP2DP89_BACKEND_MEMORY;
}

void prlp2dp89_init(PRLP2DPresent89 *p, const char *config_path)
{
    if (!p) return;
    memset(p, 0, sizeof(*p));
    p->render_w = 640;
    p->render_h = 360;
    p->output_w = 960;
    p->output_h = 540;
#if defined(_WIN32)
    p->desired_backend = PRLP2DP89_BACKEND_GDI;
#else
    p->desired_backend = PRLP2DP89_BACKEND_MEMORY;
#endif
    p->active_backend = PRLP2DP89_BACKEND_MEMORY;
    p->hot_reload = 1;
    prlp2dp89_copy(p->config_path, (int)sizeof(p->config_path), config_path ? config_path : "game/config/GeneralConfig.cfg");
    prlp2dp89_copy(p->desired_name, (int)sizeof(p->desired_name), prlp2dp89_backend_name(p->desired_backend));
    prlp2dp89_copy(p->active_name, (int)sizeof(p->active_name), "memory");
}

unsigned int *prlp2dp89_buffer(PRLP2DPresent89 *p) { return p ? p->pixels : (unsigned int *)0; }

int prlp2dp89_set_render_size(PRLP2DPresent89 *p, int w, int h)
{
    if (!p || w <= 0 || h <= 0 || w > PRLP2DP89_MAX_W || h > PRLP2DP89_MAX_H) return 0;
    p->render_w = w;
    p->render_h = h;
    return 1;
}

void prlp2dp89_set_output_size(PRLP2DPresent89 *p, int w, int h)
{
    if (!p) return;
    if (w > 0) p->output_w = w;
    if (h > 0) p->output_h = h;
}

void prlp2dp89_set_native_window(PRLP2DPresent89 *p, void *native_window)
{
    if (!p) return;
    p->native_window = native_window;
}

int prlp2dp89_load_config_text(PRLP2DPresent89 *p, const char *text)
{
    char buf[8192];
    char *line;
    char *eq;
    char section[32];
    int found;
    int b;
    if (!p || !text) return 0;
    prlp2dp89_copy(buf, (int)sizeof(buf), text);
    section[0] = '\0';
    found = 0;
    line = strtok(buf, "\r\n");
    while (line) {
        char *s;
        s = prlp2dp89_trim(line);
        if (*s == ';' || *s == '#' || *s == '\0') { line = strtok(NULL, "\r\n"); continue; }
        if (*s == '[') {
            char *r;
            r = strchr(s, ']');
            if (r) { *r = '\0'; prlp2dp89_copy(section, (int)sizeof(section), s + 1); }
            line = strtok(NULL, "\r\n");
            continue;
        }
        if (!prlp2dp89_ieq(section, "Presentation") && !prlp2dp89_ieq(section, "Video")) { line = strtok(NULL, "\r\n"); continue; }
        eq = strchr(s, '=');
        if (!eq) { line = strtok(NULL, "\r\n"); continue; }
        *eq = '\0';
        {
            char *key;
            char *value;
            key = prlp2dp89_trim(s);
            value = prlp2dp89_trim(eq + 1);
            if ((prlp2dp89_ieq(section, "Presentation") && (prlp2dp89_ieq(key, "Provider") || prlp2dp89_ieq(key, "Backend") || prlp2dp89_ieq(key, "Presenter"))) ||
                (prlp2dp89_ieq(section, "Video") && (prlp2dp89_ieq(key, "PresentationProvider") || prlp2dp89_ieq(key, "PresentProvider")))) {
                b = prlp2dp89_backend_from_name(value);
                p->desired_backend = b;
                prlp2dp89_copy(p->desired_name, (int)sizeof(p->desired_name), prlp2dp89_backend_name(b));
                found = 1;
            } else if ((prlp2dp89_ieq(section, "Presentation") && prlp2dp89_ieq(key, "HotReload")) ||
                       (prlp2dp89_ieq(section, "Video") && prlp2dp89_ieq(key, "PresentationHotReload"))) {
                p->hot_reload = atoi(value) != 0;
                found = 1;
            }
        }
        line = strtok(NULL, "\r\n");
    }
    return found;
}

static int prlp2dp89_read_config(PRLP2DPresent89 *p, char *out, int cap)
{
    FILE *f;
    int n;
    int c;
    if (!p || !out || cap < 2) return 0;
    f = fopen(p->config_path, "rb");
    if (!f) return 0;
    n = 0;
    while (n + 1 < cap && (c = fgetc(f)) != EOF) out[n++] = (char)c;
    out[n] = '\0';
    fclose(f);
    return 1;
}

int prlp2dp89_reload_config(PRLP2DPresent89 *p)
{
    char text[8192];
    unsigned int h;
    if (!p || !prlp2dp89_read_config(p, text, (int)sizeof(text))) return 0;
    h = prlp2dp89_hash(text);
    if (h == p->config_hash) return 1;
    p->config_hash = h;
    (void)prlp2dp89_load_config_text(p, text);
    if (p->desired_backend != p->active_backend) return prlp2dp89_switch_backend(p, p->desired_backend);
    return 1;
}

int prlp2dp89_poll_hot_reload(PRLP2DPresent89 *p, unsigned int frame)
{
    if (!p || !p->hot_reload) return 1;
    if ((frame % 30U) != 0U) return 1;
    p->reload_checks++;
    return prlp2dp89_reload_config(p);
}

#if defined(_WIN32)
static void prlp2dp89_gl_destroy(PRLP2DPresent89 *p)
{
    HDC hdc;
    HGLRC ctx;
    GLuint t;
    if (!p) return;
    hdc = (HDC)p->gl_hdc;
    ctx = (HGLRC)p->gl_ctx;
    if (ctx && hdc) wglMakeCurrent(hdc, ctx);
    if (p->gl_texture) { t = (GLuint)p->gl_texture; glDeleteTextures(1, &t); }
    if (ctx) { wglMakeCurrent((HDC)0, (HGLRC)0); wglDeleteContext(ctx); }
    if (hdc && p->native_window) ReleaseDC((HWND)p->native_window, hdc);
    p->gl_hdc = 0; p->gl_ctx = 0; p->gl_texture = 0U; p->gl_texture_w = 0; p->gl_texture_h = 0;
}

static int prlp2dp89_gl_create(PRLP2DPresent89 *p)
{
    PIXELFORMATDESCRIPTOR pfd;
    HDC hdc;
    HGLRC ctx;
    int pf;
    GLuint tex;
    if (!p || !p->native_window) return 0;
    hdc = GetDC((HWND)p->native_window);
    if (!hdc) return 0;
    memset(&pfd, 0, sizeof(pfd));
    pfd.nSize = sizeof(pfd); pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA; pfd.cColorBits = 32; pfd.iLayerType = PFD_MAIN_PLANE;
    pf = GetPixelFormat(hdc);
    if (pf == 0) {
        pf = ChoosePixelFormat(hdc, &pfd);
        if (pf == 0 || !SetPixelFormat(hdc, pf, &pfd)) { ReleaseDC((HWND)p->native_window, hdc); return 0; }
    }
    ctx = wglCreateContext(hdc);
    if (!ctx || !wglMakeCurrent(hdc, ctx)) { if (ctx) wglDeleteContext(ctx); ReleaseDC((HWND)p->native_window, hdc); return 0; }
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    tex = 0U; glGenTextures(1, &tex);
    if (!tex) { wglMakeCurrent((HDC)0, (HGLRC)0); wglDeleteContext(ctx); ReleaseDC((HWND)p->native_window, hdc); return 0; }
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    p->gl_hdc = hdc; p->gl_ctx = ctx; p->gl_texture = (unsigned int)tex;
    return 1;
}

static void prlp2dp89_dx9_destroy(PRLP2DPresent89 *p)
{
    if (!p) return;
    if (p->dx9_gpu) IDirect3DSurface9_Release((IDirect3DSurface9 *)p->dx9_gpu);
    if (p->dx9_sysmem) IDirect3DSurface9_Release((IDirect3DSurface9 *)p->dx9_sysmem);
    if (p->dx9_device) IDirect3DDevice9_Release((IDirect3DDevice9 *)p->dx9_device);
    if (p->dx9) IDirect3D9_Release((IDirect3D9 *)p->dx9);
    p->dx9 = 0; p->dx9_device = 0; p->dx9_sysmem = 0; p->dx9_gpu = 0; p->dx9_w = 0; p->dx9_h = 0; p->dx9_out_w = 0; p->dx9_out_h = 0;
}

static int prlp2dp89_dx9_create_surfaces(PRLP2DPresent89 *p)
{
    IDirect3DDevice9 *dev;
    IDirect3DSurface9 *sysmem;
    IDirect3DSurface9 *gpu;
    HRESULT hr;
    if (!p || !p->dx9_device) return 0;
    dev = (IDirect3DDevice9 *)p->dx9_device;
    sysmem = 0; gpu = 0;
    hr = IDirect3DDevice9_CreateOffscreenPlainSurface(dev, (UINT)p->render_w, (UINT)p->render_h,
                                                      D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &sysmem, 0);
    if (FAILED(hr) || !sysmem) return 0;
    hr = IDirect3DDevice9_CreateOffscreenPlainSurface(dev, (UINT)p->render_w, (UINT)p->render_h,
                                                      D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &gpu, 0);
    if (FAILED(hr) || !gpu) { IDirect3DSurface9_Release(sysmem); return 0; }
    p->dx9_sysmem = sysmem; p->dx9_gpu = gpu; p->dx9_w = p->render_w; p->dx9_h = p->render_h;
    return 1;
}

static int prlp2dp89_dx9_create(PRLP2DPresent89 *p)
{
    IDirect3D9 *d3d;
    IDirect3DDevice9 *dev;
    D3DPRESENT_PARAMETERS pp;
    HRESULT hr;
    if (!p || !p->native_window) return 0;
    d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) return 0;
    memset(&pp, 0, sizeof(pp));
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow = (HWND)p->native_window;
    pp.BackBufferWidth = (UINT)(p->output_w > 0 ? p->output_w : 1);
    pp.BackBufferHeight = (UINT)(p->output_h > 0 ? p->output_h : 1);
    pp.BackBufferFormat = D3DFMT_UNKNOWN; pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    dev = 0;
    hr = IDirect3D9_CreateDevice(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, (HWND)p->native_window,
                                 D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
    if (FAILED(hr) || !dev) { IDirect3D9_Release(d3d); return 0; }
    p->dx9 = d3d; p->dx9_device = dev;
    p->dx9_out_w = p->output_w; p->dx9_out_h = p->output_h;
    if (!prlp2dp89_dx9_create_surfaces(p)) { prlp2dp89_dx9_destroy(p); return 0; }
    return 1;
}
#endif

static void prlp2dp89_backend_destroy(PRLP2DPresent89 *p)
{
#if defined(_WIN32)
    if (!p) return;
    if (p->active_backend == PRLP2DP89_BACKEND_OPENGL) prlp2dp89_gl_destroy(p);
    else if (p->active_backend == PRLP2DP89_BACKEND_DIRECTX) prlp2dp89_dx9_destroy(p);
#else
    (void)p;
#endif
}

int prlp2dp89_switch_backend(PRLP2DPresent89 *p, int backend)
{
    int ok;
    int old;
    if (!p) return 0;
#if !defined(_WIN32)
    backend = PRLP2DP89_BACKEND_MEMORY;
#endif
    if (backend == p->active_backend) return 1;
    old = p->active_backend;
    (void)old;
    prlp2dp89_backend_destroy(p);
    p->active_backend = PRLP2DP89_BACKEND_MEMORY;
    ok = 1;
#if defined(_WIN32)
    if (backend == PRLP2DP89_BACKEND_GDI) ok = p->native_window != 0;
    else if (backend == PRLP2DP89_BACKEND_OPENGL) ok = prlp2dp89_gl_create(p);
    else if (backend == PRLP2DP89_BACKEND_DIRECTX) ok = prlp2dp89_dx9_create(p);
#endif
    if (!ok) {
#if defined(_WIN32)
        int recovered;
        recovered = 0;
        if (old == PRLP2DP89_BACKEND_GDI) recovered = p->native_window != 0;
        else if (old == PRLP2DP89_BACKEND_OPENGL) recovered = prlp2dp89_gl_create(p);
        else if (old == PRLP2DP89_BACKEND_DIRECTX) recovered = prlp2dp89_dx9_create(p);
        if (recovered) {
            p->active_backend = old;
            prlp2dp89_copy(p->active_name, (int)sizeof(p->active_name), prlp2dp89_backend_name(old));
            return 0;
        }
#endif
        p->active_backend = PRLP2DP89_BACKEND_MEMORY;
        prlp2dp89_copy(p->active_name, (int)sizeof(p->active_name), "memory");
        return 0;
    }
    p->active_backend = backend;
    prlp2dp89_copy(p->active_name, (int)sizeof(p->active_name), prlp2dp89_backend_name(backend));
    p->switches++;
    return 1;
}

int prlp2dp89_present(PRLP2DPresent89 *p, const PRLP2DPresentRect89 *rect, int filter_mode)
{
    PRLP2DPresentRect89 r;
    if (!p) return 0;
    if (rect) r = *rect;
    else { r.x = 0; r.y = 0; r.w = p->output_w; r.h = p->output_h; }
#if !defined(_WIN32)
    (void)r;
    (void)filter_mode;
#endif
#if defined(_WIN32)
    if (p->active_backend == PRLP2DP89_BACKEND_GDI) {
        HWND hwnd;
        HDC hdc;
        RECT cr;
        BITMAPINFO bmi;
        int copied;
        hwnd = (HWND)p->native_window;
        if (!hwnd) return 0;
        hdc = GetDC(hwnd); if (!hdc) return 0;
        if (GetClientRect(hwnd, &cr)) FillRect(hdc, &cr, (HBRUSH)GetStockObject(BLACK_BRUSH));
        memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bmi.bmiHeader.biWidth = p->render_w; bmi.bmiHeader.biHeight = -p->render_h;
        bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32; bmi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(hdc, filter_mode == PRLP2DP89_FILTER_LINEAR ? HALFTONE : COLORONCOLOR);
        copied = StretchDIBits(hdc, r.x, r.y, r.w, r.h, 0, 0, p->render_w, p->render_h,
                               p->pixels, &bmi, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(hwnd, hdc);
        return copied != GDI_ERROR;
    }
    if (p->active_backend == PRLP2DP89_BACKEND_OPENGL) {
        HDC hdc;
        HGLRC ctx;
        GLuint tex;
        hdc = (HDC)p->gl_hdc; ctx = (HGLRC)p->gl_ctx; tex = (GLuint)p->gl_texture;
        if (!hdc || !ctx || !wglMakeCurrent(hdc, ctx)) return 0;
        glViewport(0, 0, p->output_w, p->output_h); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
        glViewport(r.x, p->output_h - (r.y + r.h), r.w, r.h);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_mode == PRLP2DP89_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter_mode == PRLP2DP89_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST);
        if (p->gl_texture_w != p->render_w || p->gl_texture_h != p->render_h) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, p->render_w, p->render_h, 0, GL_BGRA_EXT, GL_UNSIGNED_BYTE, p->pixels);
            p->gl_texture_w = p->render_w; p->gl_texture_h = p->render_h;
        } else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, p->render_w, p->render_h, GL_BGRA_EXT, GL_UNSIGNED_BYTE, p->pixels);
        glEnable(GL_TEXTURE_2D); glBegin(GL_QUADS);
        glTexCoord2i(0,0); glVertex2i(-1, 1); glTexCoord2i(1,0); glVertex2i(1,1);
        glTexCoord2i(1,1); glVertex2i(1,-1); glTexCoord2i(0,1); glVertex2i(-1,-1);
        glEnd(); glDisable(GL_TEXTURE_2D);
        return SwapBuffers(hdc) != 0;
    }
    if (p->active_backend == PRLP2DP89_BACKEND_DIRECTX) {
        IDirect3DDevice9 *dev;
        IDirect3DSurface9 *sysmem;
        IDirect3DSurface9 *gpu;
        IDirect3DSurface9 *back;
        D3DLOCKED_RECT lr;
        RECT sr;
        RECT dr;
        int y;
        HRESULT hr;
        if (!p->dx9_device || !p->dx9_sysmem || !p->dx9_gpu) return 0;
        if (p->dx9_w != p->render_w || p->dx9_h != p->render_h ||
            p->dx9_out_w != p->output_w || p->dx9_out_h != p->output_h) {
            prlp2dp89_dx9_destroy(p);
            if (!prlp2dp89_dx9_create(p)) return 0;
        }
        dev = (IDirect3DDevice9 *)p->dx9_device; sysmem = (IDirect3DSurface9 *)p->dx9_sysmem; gpu = (IDirect3DSurface9 *)p->dx9_gpu;
        hr = IDirect3DSurface9_LockRect(sysmem, &lr, 0, 0); if (FAILED(hr)) return 0;
        for (y = 0; y < p->render_h; ++y) memcpy((unsigned char *)lr.pBits + y * lr.Pitch, p->pixels + y * PRLP2DP89_MAX_W, (size_t)p->render_w * 4U);
        IDirect3DSurface9_UnlockRect(sysmem);
        if (FAILED(IDirect3DDevice9_UpdateSurface(dev, sysmem, 0, gpu, 0))) return 0;
        back = 0; if (FAILED(IDirect3DDevice9_GetBackBuffer(dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back) return 0;
        IDirect3DDevice9_ColorFill(dev, back, 0, D3DCOLOR_XRGB(0,0,0));
        sr.left = 0; sr.top = 0; sr.right = p->render_w; sr.bottom = p->render_h;
        dr.left = r.x; dr.top = r.y; dr.right = r.x + r.w; dr.bottom = r.y + r.h;
        hr = IDirect3DDevice9_StretchRect(dev, gpu, &sr, back, &dr, filter_mode == PRLP2DP89_FILTER_LINEAR ? D3DTEXF_LINEAR : D3DTEXF_POINT);
        IDirect3DSurface9_Release(back); if (FAILED(hr)) return 0;
        return SUCCEEDED(IDirect3DDevice9_Present(dev, 0, 0, 0, 0));
    }
#endif
    return 1;
}

void prlp2dp89_shutdown(PRLP2DPresent89 *p)
{
    if (!p) return;
    prlp2dp89_backend_destroy(p);
    p->active_backend = PRLP2DP89_BACKEND_MEMORY;
}
