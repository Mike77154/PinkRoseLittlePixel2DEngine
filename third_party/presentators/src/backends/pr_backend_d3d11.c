#include "../pr_internal.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <dxgi1_2.h>

#include <stdlib.h>
#include <string.h>

typedef struct PR_D3D11QuadVertex {
    float x;
    float y;
    float u;
    float v;
} PR_D3D11QuadVertex;

typedef struct PR_D3D11PostFXConstants {
    float tint[4];
    float params0[4];
} PR_D3D11PostFXConstants;

typedef struct PR_D3D11State {
    HWND hwnd;
    IDXGISwapChain *swap_chain;
    IDXGISwapChain1 *swap_chain1;
    ID3D11Device *device;
    ID3D11DeviceContext *context;
    ID3D11RenderTargetView *rtv;
    ID3D11Texture2D *upload_texture;
    ID3D11ShaderResourceView *upload_srv;
    ID3D11VertexShader *vertex_shader;
    ID3D11PixelShader *pixel_shader;
    ID3D11InputLayout *input_layout;
    ID3D11Buffer *vertex_buffer;
    ID3D11Buffer *postfx_buffer;
    ID3D11SamplerState *sampler_point;
    ID3D11SamplerState *sampler_linear;
    D3D_FEATURE_LEVEL feature_level;
    int backbuffer_w;
    int backbuffer_h;
    int upload_w;
    int upload_h;
    int upload_valid;
} PR_D3D11State;

static const char pr_d3d11_vs_source[] =
    "struct VSIn { float2 pos : POSITION; float2 uv : TEXCOORD0; };\n"
    "struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };\n"
    "VSOut main(VSIn input) {\n"
    "    VSOut o;\n"
    "    o.pos = float4(input.pos.xy, 0.0f, 1.0f);\n"
    "    o.uv = input.uv;\n"
    "    return o;\n"
    "}\n";

static const char pr_d3d11_ps_source[] =
    "Texture2D tex0 : register(t0);\n"
    "SamplerState samp0 : register(s0);\n"
    "cbuffer PostFXBuffer : register(b0) { float4 tint; float4 params0; };\n"
    "float3 apply_saturation(float3 c, float s) { float l = dot(c, float3(0.299f, 0.587f, 0.114f)); return lerp(float3(l, l, l), c, s); }\n"
    "float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET {\n"
    "    float4 c = tex0.Sample(samp0, uv);\n"
    "    float line_mul = 1.0f;\n"
    "    c.rgb *= tint.rgb;\n"
    "    c.rgb += params0.xxx;\n"
    "    c.rgb = (c.rgb - 0.5f) * params0.y + 0.5f;\n"
    "    c.rgb = apply_saturation(c.rgb, params0.z);\n"
    "    if (params0.w > 0.0f) { line_mul = (frac(pos.y * 0.5f) >= 0.5f) ? (1.0f - params0.w) : 1.0f; c.rgb *= line_mul; }\n"
    "    c.rgb = saturate(c.rgb);\n"
    "    return c;\n"
    "}\n";

static void pr_d3d11_release_shader_objects(PR_D3D11State *state)
{
    if (!state) {
        return;
    }

    if (state->sampler_linear) {
        ID3D11SamplerState_Release(state->sampler_linear);
        state->sampler_linear = (ID3D11SamplerState *)0;
    }
    if (state->sampler_point) {
        ID3D11SamplerState_Release(state->sampler_point);
        state->sampler_point = (ID3D11SamplerState *)0;
    }
    if (state->vertex_buffer) {
        ID3D11Buffer_Release(state->vertex_buffer);
        state->vertex_buffer = (ID3D11Buffer *)0;
    }
    if (state->postfx_buffer) {
        ID3D11Buffer_Release(state->postfx_buffer);
        state->postfx_buffer = (ID3D11Buffer *)0;
    }
    if (state->input_layout) {
        ID3D11InputLayout_Release(state->input_layout);
        state->input_layout = (ID3D11InputLayout *)0;
    }
    if (state->pixel_shader) {
        ID3D11PixelShader_Release(state->pixel_shader);
        state->pixel_shader = (ID3D11PixelShader *)0;
    }
    if (state->vertex_shader) {
        ID3D11VertexShader_Release(state->vertex_shader);
        state->vertex_shader = (ID3D11VertexShader *)0;
    }
}

static void pr_d3d11_release_rtv(PR_D3D11State *state)
{
    if (!state) {
        return;
    }

    if (state->rtv) {
        ID3D11RenderTargetView_Release(state->rtv);
        state->rtv = (ID3D11RenderTargetView *)0;
    }
}

static void pr_d3d11_release_upload_texture(PR_D3D11State *state)
{
    if (!state) {
        return;
    }

    if (state->upload_srv) {
        ID3D11ShaderResourceView_Release(state->upload_srv);
        state->upload_srv = (ID3D11ShaderResourceView *)0;
    }
    if (state->upload_texture) {
        ID3D11Texture2D_Release(state->upload_texture);
        state->upload_texture = (ID3D11Texture2D *)0;
    }
    state->upload_w = 0;
    state->upload_h = 0;
    state->upload_valid = 0;
}

static void pr_d3d11_release_swap_chain(PR_D3D11State *state)
{
    if (!state) {
        return;
    }

    if (state->swap_chain1) {
        IDXGISwapChain1_Release(state->swap_chain1);
        state->swap_chain1 = (IDXGISwapChain1 *)0;
    }
    if (state->swap_chain) {
        IDXGISwapChain_Release(state->swap_chain);
        state->swap_chain = (IDXGISwapChain *)0;
    }
}

static void pr_d3d11_release_device(PR_D3D11State *state)
{
    if (!state) {
        return;
    }

    if (state->context) {
        ID3D11DeviceContext_ClearState(state->context);
        ID3D11DeviceContext_Flush(state->context);
        ID3D11DeviceContext_Release(state->context);
        state->context = (ID3D11DeviceContext *)0;
    }
    if (state->device) {
        ID3D11Device_Release(state->device);
        state->device = (ID3D11Device *)0;
    }
}

static int pr_d3d11_result_from_hr(HRESULT hr)
{
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
        return PR_ERR_DEVICE_LOST;
    }
    return PR_ERR_PRESENT_FAILED;
}

static int pr_d3d11_create_device_only(PR_D3D11State *state, D3D_DRIVER_TYPE driver_type)
{
    D3D_FEATURE_LEVEL levels[4];
    UINT flags;
    HRESULT hr;

    if (!state) {
        return PR_ERR_INVALID_ARG;
    }

    levels[0] = D3D_FEATURE_LEVEL_11_0;
    levels[1] = D3D_FEATURE_LEVEL_10_1;
    levels[2] = D3D_FEATURE_LEVEL_10_0;
    levels[3] = D3D_FEATURE_LEVEL_9_3;
    flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    hr = D3D11CreateDevice((IDXGIAdapter *)0,
                           driver_type,
                           (HMODULE)0,
                           flags,
                           levels,
                           4u,
                           D3D11_SDK_VERSION,
                           &state->device,
                           &state->feature_level,
                           &state->context);
    if (FAILED(hr) || !state->device || !state->context) {
        return PR_ERR_UNSUPPORTED;
    }

    return PR_OK;
}

static int pr_d3d11_acquire_rtv(PR_D3D11State *state)
{
    ID3D11Texture2D *back_buffer;
    HRESULT hr;

    if (!state || !state->device || !state->swap_chain) {
        return PR_ERR_INVALID_ARG;
    }

    pr_d3d11_release_rtv(state);
    back_buffer = (ID3D11Texture2D *)0;
    hr = IDXGISwapChain_GetBuffer(state->swap_chain,
                                  0u,
                                  &IID_ID3D11Texture2D,
                                  (void **)&back_buffer);
    if (FAILED(hr) || !back_buffer) {
        return pr_d3d11_result_from_hr(hr);
    }

    hr = ID3D11Device_CreateRenderTargetView(state->device,
                                             (ID3D11Resource *)back_buffer,
                                             (const D3D11_RENDER_TARGET_VIEW_DESC *)0,
                                             &state->rtv);
    ID3D11Texture2D_Release(back_buffer);
    if (FAILED(hr) || !state->rtv) {
        return pr_d3d11_result_from_hr(hr);
    }

    return PR_OK;
}

static int pr_d3d11_create_swap_chain_modern(PR_D3D11State *state)
{
    IDXGIDevice *dxgi_device;
    IDXGIAdapter *adapter;
    IDXGIFactory2 *factory2;
    DXGI_SWAP_CHAIN_DESC1 desc1;
    HRESULT hr;

    if (!state || !state->device || !state->hwnd) {
        return PR_ERR_INVALID_ARG;
    }

    dxgi_device = (IDXGIDevice *)0;
    adapter = (IDXGIAdapter *)0;
    factory2 = (IDXGIFactory2 *)0;

    hr = ID3D11Device_QueryInterface(state->device,
                                     &IID_IDXGIDevice,
                                     (void **)&dxgi_device);
    if (FAILED(hr) || !dxgi_device) {
        return PR_ERR_UNSUPPORTED;
    }

    hr = IDXGIDevice_GetAdapter(dxgi_device, &adapter);
    if (FAILED(hr) || !adapter) {
        IDXGIDevice_Release(dxgi_device);
        return PR_ERR_UNSUPPORTED;
    }

    hr = IDXGIAdapter_GetParent(adapter,
                                &IID_IDXGIFactory2,
                                (void **)&factory2);
    IDXGIAdapter_Release(adapter);
    IDXGIDevice_Release(dxgi_device);
    if (FAILED(hr) || !factory2) {
        return PR_ERR_UNSUPPORTED;
    }

    ZeroMemory(&desc1, sizeof(desc1));
    desc1.Width = (UINT)((state->backbuffer_w > 0) ? state->backbuffer_w : 1);
    desc1.Height = (UINT)((state->backbuffer_h > 0) ? state->backbuffer_h : 1);
    desc1.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc1.Stereo = FALSE;
    desc1.SampleDesc.Count = 1u;
    desc1.SampleDesc.Quality = 0u;
    desc1.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc1.BufferCount = 2u;
    desc1.Scaling = DXGI_SCALING_STRETCH;
    desc1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;

    hr = IDXGIFactory2_CreateSwapChainForHwnd(factory2,
                                              (IUnknown *)state->device,
                                              state->hwnd,
                                              &desc1,
                                              (const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *)0,
                                              (IDXGIOutput *)0,
                                              &state->swap_chain1);
    if (SUCCEEDED(hr) && state->swap_chain1) {
        hr = IDXGISwapChain1_QueryInterface(state->swap_chain1,
                                            &IID_IDXGISwapChain,
                                            (void **)&state->swap_chain);
        if (FAILED(hr) || !state->swap_chain) {
            IDXGISwapChain1_Release(state->swap_chain1);
            state->swap_chain1 = (IDXGISwapChain1 *)0;
            IDXGIFactory2_Release(factory2);
            return PR_ERR_UNSUPPORTED;
        }
        IDXGIFactory2_MakeWindowAssociation(factory2, state->hwnd, DXGI_MWA_NO_ALT_ENTER);
        IDXGIFactory2_Release(factory2);
        return PR_OK;
    }

    IDXGIFactory2_Release(factory2);
    return PR_ERR_UNSUPPORTED;
}

static int pr_d3d11_create_swap_chain_legacy(PR_D3D11State *state)
{
    IDXGIDevice *dxgi_device;
    IDXGIAdapter *adapter;
    IDXGIFactory1 *factory1;
    DXGI_SWAP_CHAIN_DESC desc;
    HRESULT hr;

    if (!state || !state->device || !state->hwnd) {
        return PR_ERR_INVALID_ARG;
    }

    dxgi_device = (IDXGIDevice *)0;
    adapter = (IDXGIAdapter *)0;
    factory1 = (IDXGIFactory1 *)0;

    hr = ID3D11Device_QueryInterface(state->device,
                                     &IID_IDXGIDevice,
                                     (void **)&dxgi_device);
    if (FAILED(hr) || !dxgi_device) {
        return PR_ERR_UNSUPPORTED;
    }

    hr = IDXGIDevice_GetAdapter(dxgi_device, &adapter);
    if (FAILED(hr) || !adapter) {
        IDXGIDevice_Release(dxgi_device);
        return PR_ERR_UNSUPPORTED;
    }

    hr = IDXGIAdapter_GetParent(adapter,
                                &IID_IDXGIFactory1,
                                (void **)&factory1);
    IDXGIAdapter_Release(adapter);
    IDXGIDevice_Release(dxgi_device);
    if (FAILED(hr) || !factory1) {
        return PR_ERR_UNSUPPORTED;
    }

    ZeroMemory(&desc, sizeof(desc));
    desc.BufferDesc.Width = (UINT)((state->backbuffer_w > 0) ? state->backbuffer_w : 1);
    desc.BufferDesc.Height = (UINT)((state->backbuffer_h > 0) ? state->backbuffer_h : 1);
    desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1u;
    desc.SampleDesc.Quality = 0u;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 1u;
    desc.OutputWindow = state->hwnd;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    hr = IDXGIFactory_CreateSwapChain((IDXGIFactory *)factory1,
                                      (IUnknown *)state->device,
                                      &desc,
                                      &state->swap_chain);
    if (FAILED(hr) || !state->swap_chain) {
        IDXGIFactory1_Release(factory1);
        return PR_ERR_UNSUPPORTED;
    }

    IDXGIFactory_MakeWindowAssociation((IDXGIFactory *)factory1,
                                       state->hwnd,
                                       DXGI_MWA_NO_ALT_ENTER);
    IDXGISwapChain_QueryInterface(state->swap_chain,
                                  &IID_IDXGISwapChain1,
                                  (void **)&state->swap_chain1);
    IDXGIFactory1_Release(factory1);
    return PR_OK;
}

static const char *pr_d3d11_vs_target(const PR_D3D11State *state)
{
    if (state && state->feature_level <= D3D_FEATURE_LEVEL_9_3) {
        return "vs_4_0_level_9_3";
    }
    return "vs_4_0";
}

static const char *pr_d3d11_ps_target(const PR_D3D11State *state)
{
    if (state && state->feature_level <= D3D_FEATURE_LEVEL_9_3) {
        return "ps_4_0_level_9_3";
    }
    return "ps_4_0";
}

static int pr_d3d11_compile_shader(const char *source,
                                   const char *entry,
                                   const char *target,
                                   ID3DBlob **out_blob)
{
    ID3DBlob *blob;
    ID3DBlob *errors;
    HRESULT hr;

    if (!source || !entry || !target || !out_blob) {
        return PR_ERR_INVALID_ARG;
    }

    *out_blob = (ID3DBlob *)0;
    blob = (ID3DBlob *)0;
    errors = (ID3DBlob *)0;
    hr = D3DCompile(source,
                    strlen(source),
                    (const char *)0,
                    (const D3D_SHADER_MACRO *)0,
                    (ID3DInclude *)0,
                    entry,
                    target,
                    0u,
                    0u,
                    &blob,
                    &errors);
    if (errors) {
        ID3DBlob_Release(errors);
    }
    if (FAILED(hr) || !blob) {
        if (blob) {
            ID3DBlob_Release(blob);
        }
        return PR_ERR_UNSUPPORTED;
    }

    *out_blob = blob;
    return PR_OK;
}

static int pr_d3d11_create_shader_pipeline(PR_D3D11State *state)
{
    static const D3D11_INPUT_ELEMENT_DESC elements[2] = {
        { "POSITION", 0u, DXGI_FORMAT_R32G32_FLOAT, 0u, 0u, D3D11_INPUT_PER_VERTEX_DATA, 0u },
        { "TEXCOORD", 0u, DXGI_FORMAT_R32G32_FLOAT, 0u, 8u, D3D11_INPUT_PER_VERTEX_DATA, 0u }
    };
    static const PR_D3D11QuadVertex vertices[6] = {
        { -1.0f,  1.0f, 0.0f, 0.0f },
        {  1.0f,  1.0f, 1.0f, 0.0f },
        {  1.0f, -1.0f, 1.0f, 1.0f },
        { -1.0f,  1.0f, 0.0f, 0.0f },
        {  1.0f, -1.0f, 1.0f, 1.0f },
        { -1.0f, -1.0f, 0.0f, 1.0f }
    };
    D3D11_BUFFER_DESC vb_desc;
    D3D11_BUFFER_DESC cb_desc;
    D3D11_SUBRESOURCE_DATA vb_data;
    D3D11_SAMPLER_DESC sampler_desc;
    ID3DBlob *vs_blob;
    ID3DBlob *ps_blob;
    HRESULT hr;
    int rc;

    if (!state || !state->device) {
        return PR_ERR_INVALID_ARG;
    }

    vs_blob = (ID3DBlob *)0;
    ps_blob = (ID3DBlob *)0;

    rc = pr_d3d11_compile_shader(pr_d3d11_vs_source,
                                 "main",
                                 pr_d3d11_vs_target(state),
                                 &vs_blob);
    if (rc != PR_OK) {
        return rc;
    }

    rc = pr_d3d11_compile_shader(pr_d3d11_ps_source,
                                 "main",
                                 pr_d3d11_ps_target(state),
                                 &ps_blob);
    if (rc != PR_OK) {
        ID3DBlob_Release(vs_blob);
        return rc;
    }

    hr = ID3D11Device_CreateVertexShader(state->device,
                                         ID3DBlob_GetBufferPointer(vs_blob),
                                         ID3DBlob_GetBufferSize(vs_blob),
                                         (ID3D11ClassLinkage *)0,
                                         &state->vertex_shader);
    if (FAILED(hr) || !state->vertex_shader) {
        ID3DBlob_Release(ps_blob);
        ID3DBlob_Release(vs_blob);
        return pr_d3d11_result_from_hr(hr);
    }

    hr = ID3D11Device_CreatePixelShader(state->device,
                                        ID3DBlob_GetBufferPointer(ps_blob),
                                        ID3DBlob_GetBufferSize(ps_blob),
                                        (ID3D11ClassLinkage *)0,
                                        &state->pixel_shader);
    if (FAILED(hr) || !state->pixel_shader) {
        ID3DBlob_Release(ps_blob);
        ID3DBlob_Release(vs_blob);
        return pr_d3d11_result_from_hr(hr);
    }

    hr = ID3D11Device_CreateInputLayout(state->device,
                                        elements,
                                        2u,
                                        ID3DBlob_GetBufferPointer(vs_blob),
                                        ID3DBlob_GetBufferSize(vs_blob),
                                        &state->input_layout);
    ID3DBlob_Release(ps_blob);
    ID3DBlob_Release(vs_blob);
    if (FAILED(hr) || !state->input_layout) {
        return pr_d3d11_result_from_hr(hr);
    }

    ZeroMemory(&vb_desc, sizeof(vb_desc));
    vb_desc.Usage = D3D11_USAGE_IMMUTABLE;
    vb_desc.ByteWidth = (UINT)sizeof(vertices);
    vb_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vb_desc.CPUAccessFlags = 0u;
    vb_desc.MiscFlags = 0u;
    vb_desc.StructureByteStride = 0u;

    ZeroMemory(&vb_data, sizeof(vb_data));
    vb_data.pSysMem = vertices;

    hr = ID3D11Device_CreateBuffer(state->device,
                                   &vb_desc,
                                   &vb_data,
                                   &state->vertex_buffer);
    if (FAILED(hr) || !state->vertex_buffer) {
        return pr_d3d11_result_from_hr(hr);
    }

    ZeroMemory(&sampler_desc, sizeof(sampler_desc));
    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.MipLODBias = 0.0f;
    sampler_desc.MaxAnisotropy = 1u;
    sampler_desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler_desc.MinLOD = 0.0f;
    sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = ID3D11Device_CreateSamplerState(state->device,
                                         &sampler_desc,
                                         &state->sampler_point);
    if (FAILED(hr) || !state->sampler_point) {
        return pr_d3d11_result_from_hr(hr);
    }

    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    hr = ID3D11Device_CreateSamplerState(state->device,
                                         &sampler_desc,
                                         &state->sampler_linear);
    if (FAILED(hr) || !state->sampler_linear) {
        return pr_d3d11_result_from_hr(hr);
    }

    ZeroMemory(&cb_desc, sizeof(cb_desc));
    cb_desc.Usage = D3D11_USAGE_DEFAULT;
    cb_desc.ByteWidth = (UINT)sizeof(PR_D3D11PostFXConstants);
    cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb_desc.CPUAccessFlags = 0u;
    cb_desc.MiscFlags = 0u;
    cb_desc.StructureByteStride = 0u;
    hr = ID3D11Device_CreateBuffer(state->device,
                                   &cb_desc,
                                   (const D3D11_SUBRESOURCE_DATA *)0,
                                   &state->postfx_buffer);
    if (FAILED(hr) || !state->postfx_buffer) {
        return pr_d3d11_result_from_hr(hr);
    }

    return PR_OK;
}

static int pr_d3d11_ensure_upload_texture(PR_D3D11State *state, const PR_TargetDesc *stage)
{
    D3D11_TEXTURE2D_DESC desc;
    HRESULT hr;

    if (!state || !state->device || !stage) {
        return PR_ERR_INVALID_ARG;
    }

    if (state->upload_texture &&
        state->upload_srv &&
        state->upload_w == stage->width &&
        state->upload_h == stage->height) {
        return PR_OK;
    }

    pr_d3d11_release_upload_texture(state);

    ZeroMemory(&desc, sizeof(desc));
    desc.Width = (UINT)stage->width;
    desc.Height = (UINT)stage->height;
    desc.MipLevels = 1u;
    desc.ArraySize = 1u;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1u;
    desc.SampleDesc.Quality = 0u;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    desc.CPUAccessFlags = 0u;
    desc.MiscFlags = 0u;

    hr = ID3D11Device_CreateTexture2D(state->device,
                                      &desc,
                                      (const D3D11_SUBRESOURCE_DATA *)0,
                                      &state->upload_texture);
    if (FAILED(hr) || !state->upload_texture) {
        return pr_d3d11_result_from_hr(hr);
    }

    hr = ID3D11Device_CreateShaderResourceView(state->device,
                                               (ID3D11Resource *)state->upload_texture,
                                               (const D3D11_SHADER_RESOURCE_VIEW_DESC *)0,
                                               &state->upload_srv);
    if (FAILED(hr) || !state->upload_srv) {
        pr_d3d11_release_upload_texture(state);
        return pr_d3d11_result_from_hr(hr);
    }

    state->upload_w = stage->width;
    state->upload_h = stage->height;
    state->upload_valid = 0;
    return PR_OK;
}

static int pr_d3d11_upload_stage_full(PR_D3D11State *state, const PR_TargetDesc *stage)
{
    if (!state || !stage || !state->context || !state->upload_texture) {
        return PR_ERR_INVALID_ARG;
    }

    ID3D11DeviceContext_UpdateSubresource(state->context,
                                          (ID3D11Resource *)state->upload_texture,
                                          0u,
                                          (const D3D11_BOX *)0,
                                          stage->pixels,
                                          (UINT)stage->stride_bytes,
                                          0u);
    state->upload_valid = 1;
    return PR_OK;
}

static int pr_d3d11_upload_stage_region(PR_D3D11State *state,
                                        const PR_TargetDesc *stage,
                                        const PR_RectI *region)
{
    D3D11_BOX box;
    const pr_u8 *src_ptr;

    if (!state || !stage || !state->context || !state->upload_texture || !region) {
        return PR_ERR_INVALID_ARG;
    }
    if (region->w <= 0 || region->h <= 0) {
        return PR_OK;
    }

    box.left = (UINT)region->x;
    box.top = (UINT)region->y;
    box.front = 0u;
    box.right = (UINT)(region->x + region->w);
    box.bottom = (UINT)(region->y + region->h);
    box.back = 1u;

    src_ptr = ((const pr_u8 *)stage->pixels) +
              (size_t)region->y * (size_t)stage->stride_bytes +
              (size_t)region->x * 4u;

    ID3D11DeviceContext_UpdateSubresource(state->context,
                                          (ID3D11Resource *)state->upload_texture,
                                          0u,
                                          &box,
                                          src_ptr,
                                          (UINT)stage->stride_bytes,
                                          0u);
    return PR_OK;
}

static float pr_d3d11_fixed_to_float(pr_fixed value)
{
    return ((float)value) / 65536.0f;
}

static int pr_d3d11_resolve_linear_sampling(const PR_Presenter *presenter,
                                            const PR_TargetDesc *stage,
                                            const PR_D3D11State *state)
{
    PR_SamplerMode sampler_mode;
    PR_FilterMode filter_mode;

    sampler_mode = PR_SAMPLER_FROM_FILTER;
    filter_mode = PR_FILTER_NEAREST;
    if (presenter) {
        sampler_mode = presenter->policy.present_sampler;
        filter_mode = presenter->policy.filter_mode;
    }

    if (sampler_mode == PR_SAMPLER_NEAREST) {
        return 0;
    }
    if (sampler_mode == PR_SAMPLER_LINEAR) {
        return 1;
    }
    if (filter_mode == PR_FILTER_BILINEAR) {
        return 1;
    }
    if (stage && state && (stage->width != state->backbuffer_w || stage->height != state->backbuffer_h)) {
        return 0;
    }

    return 0;
}

static void pr_d3d11_update_postfx_constants(PR_Presenter *presenter, PR_D3D11State *state)
{
    PR_D3D11PostFXConstants constants;
    PR_PostFXDesc postfx;

    if (!state || !state->context || !state->postfx_buffer) {
        return;
    }

    pr_postfx_desc_default(&postfx);
    if (presenter) {
        postfx = presenter->postfx;
    }
    if (!postfx.enabled) {
        pr_postfx_desc_default(&postfx);
    }

    constants.tint[0] = (float)pr_color_r(postfx.tint_color) / 255.0f;
    constants.tint[1] = (float)pr_color_g(postfx.tint_color) / 255.0f;
    constants.tint[2] = (float)pr_color_b(postfx.tint_color) / 255.0f;
    constants.tint[3] = (float)pr_color_a(postfx.tint_color) / 255.0f;
    constants.params0[0] = pr_d3d11_fixed_to_float(postfx.brightness);
    constants.params0[1] = pr_d3d11_fixed_to_float(postfx.contrast);
    constants.params0[2] = pr_d3d11_fixed_to_float(postfx.saturation);
    constants.params0[3] = pr_d3d11_fixed_to_float(postfx.scanline_strength);

    ID3D11DeviceContext_UpdateSubresource(state->context,
                                          (ID3D11Resource *)state->postfx_buffer,
                                          0u,
                                          (const D3D11_BOX *)0,
                                          &constants,
                                          0u,
                                          0u);
    ID3D11DeviceContext_PSSetConstantBuffers(state->context,
                                             0u,
                                             1u,
                                             &state->postfx_buffer);
}

static void pr_d3d11_set_viewport(PR_D3D11State *state)
{
    D3D11_VIEWPORT vp;

    if (!state || !state->context) {
        return;
    }

    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = (FLOAT)((state->backbuffer_w > 0) ? state->backbuffer_w : 1);
    vp.Height = (FLOAT)((state->backbuffer_h > 0) ? state->backbuffer_h : 1);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    ID3D11DeviceContext_RSSetViewports(state->context, 1u, &vp);
}

static int pr_d3d11_draw_stage(PR_Presenter *presenter, PR_D3D11State *state, int linear_sampling)
{
    UINT stride;
    UINT offset;
    ID3D11SamplerState *sampler;
    ID3D11ShaderResourceView *srv;
    ID3D11ShaderResourceView *null_srv[1];

    if (!state || !state->context || !state->rtv || !state->upload_srv ||
        !state->vertex_shader || !state->pixel_shader || !state->input_layout ||
        !state->vertex_buffer) {
        return PR_ERR_STATE;
    }

    sampler = linear_sampling ? state->sampler_linear : state->sampler_point;
    if (!sampler) {
        return PR_ERR_STATE;
    }

    stride = (UINT)sizeof(PR_D3D11QuadVertex);
    offset = 0u;
    srv = state->upload_srv;
    null_srv[0] = (ID3D11ShaderResourceView *)0;

    pr_d3d11_set_viewport(state);
    ID3D11DeviceContext_OMSetRenderTargets(state->context, 1u, &state->rtv, (ID3D11DepthStencilView *)0);
    ID3D11DeviceContext_IASetInputLayout(state->context, state->input_layout);
    ID3D11DeviceContext_IASetPrimitiveTopology(state->context, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetVertexBuffers(state->context, 0u, 1u, &state->vertex_buffer, &stride, &offset);
    ID3D11DeviceContext_VSSetShader(state->context, state->vertex_shader, (ID3D11ClassInstance *const *)0, 0u);
    ID3D11DeviceContext_PSSetShader(state->context, state->pixel_shader, (ID3D11ClassInstance *const *)0, 0u);
    pr_d3d11_update_postfx_constants(presenter, state);
    ID3D11DeviceContext_PSSetShaderResources(state->context, 0u, 1u, &srv);
    ID3D11DeviceContext_PSSetSamplers(state->context, 0u, 1u, &sampler);
    ID3D11DeviceContext_Draw(state->context, 6u, 0u);
    ID3D11DeviceContext_PSSetShaderResources(state->context, 0u, 1u, null_srv);
    return PR_OK;
}

static int pr_d3d11_present_regions_internal(PR_Presenter *presenter,
                                             PR_D3D11State *state,
                                             const PR_TargetDesc *stage,
                                             const PR_RectI *regions,
                                             int region_count)
{
    RECT stack_rects[16];
    RECT *rects;
    int linear_sampling;
    int i;
    size_t dirty_area;
    size_t full_area;
    int need_full_upload;
    HRESULT hr;

    if (!state || !stage) {
        return PR_ERR_INVALID_ARG;
    }
    if (stage->format != PR_PIXEL_ARGB8888) {
        return PR_ERR_UNSUPPORTED;
    }

    rects = stack_rects;
    dirty_area = 0u;
    full_area = (size_t)stage->width * (size_t)stage->height;
    need_full_upload = 0;

    if (!regions || region_count <= 0) {
        need_full_upload = 1;
        region_count = 0;
    }

    if (pr_d3d11_ensure_upload_texture(state, stage) != PR_OK) {
        return PR_ERR_PRESENT_FAILED;
    }

    if (!state->upload_valid) {
        need_full_upload = 1;
    }

    if (!need_full_upload && region_count > 0) {
        for (i = 0; i < region_count; ++i) {
            dirty_area += (size_t)regions[i].w * (size_t)regions[i].h;
        }
        if (region_count > 8 || dirty_area >= (full_area / 2u)) {
            need_full_upload = 1;
        }
    }

    if (need_full_upload) {
        if (pr_d3d11_upload_stage_full(state, stage) != PR_OK) {
            return PR_ERR_PRESENT_FAILED;
        }
        region_count = 0;
    } else {
        for (i = 0; i < region_count; ++i) {
            if (pr_d3d11_upload_stage_region(state, stage, &regions[i]) != PR_OK) {
                return PR_ERR_PRESENT_FAILED;
            }
        }
        state->upload_valid = 1;
    }

    linear_sampling = pr_d3d11_resolve_linear_sampling(presenter, stage, state);
    if (pr_d3d11_draw_stage(presenter, state, linear_sampling) != PR_OK) {
        return PR_ERR_PRESENT_FAILED;
    }

    if (state->swap_chain1 && region_count > 0) {
        DXGI_PRESENT_PARAMETERS params;

        if (region_count > 16) {
            rects = (RECT *)malloc((size_t)region_count * sizeof(RECT));
            if (!rects) {
                region_count = 0;
                rects = stack_rects;
            }
        }

        if (region_count > 0) {
            for (i = 0; i < region_count; ++i) {
                rects[i].left = regions[i].x;
                rects[i].top = regions[i].y;
                rects[i].right = regions[i].x + regions[i].w;
                rects[i].bottom = regions[i].y + regions[i].h;
            }
        }

        ZeroMemory(&params, sizeof(params));
        params.DirtyRectsCount = (UINT)region_count;
        params.pDirtyRects = (region_count > 0) ? rects : (RECT *)0;
        params.pScrollRect = (const RECT *)0;
        params.pScrollOffset = (const POINT *)0;

        hr = IDXGISwapChain1_Present1(state->swap_chain1, 0u, 0u, &params);
        if (rects != stack_rects) {
            free(rects);
        }
        if (FAILED(hr)) {
            return pr_d3d11_result_from_hr(hr);
        }
        return PR_OK;
    }

    hr = IDXGISwapChain_Present(state->swap_chain, 0u, 0u);
    if (FAILED(hr)) {
        return pr_d3d11_result_from_hr(hr);
    }
    return PR_OK;
}

static int pr_d3d11_create_runtime(PR_D3D11State *state)
{
    int rc;

    rc = pr_d3d11_create_device_only(state, D3D_DRIVER_TYPE_HARDWARE);
    if (rc != PR_OK) {
        rc = pr_d3d11_create_device_only(state, D3D_DRIVER_TYPE_WARP);
        if (rc != PR_OK) {
            return rc;
        }
    }

    rc = pr_d3d11_create_swap_chain_modern(state);
    if (rc != PR_OK) {
        rc = pr_d3d11_create_swap_chain_legacy(state);
        if (rc != PR_OK) {
            return rc;
        }
    }

    rc = pr_d3d11_acquire_rtv(state);
    if (rc != PR_OK) {
        return rc;
    }

    rc = pr_d3d11_create_shader_pipeline(state);
    if (rc != PR_OK) {
        return rc;
    }

    return PR_OK;
}

static int pr_d3d11_create(PR_Presenter *presenter)
{
    PR_D3D11State *state;
    int rc;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }
    if (presenter->surface.platform != PR_PLATFORM_WIN32 ||
        !presenter->surface.handle.win32.hwnd) {
        return PR_ERR_PLATFORM;
    }

    state = (PR_D3D11State *)calloc(1u, sizeof(PR_D3D11State));
    if (!state) {
        return PR_ERR_OOM;
    }

    state->hwnd = (HWND)presenter->surface.handle.win32.hwnd;
    state->backbuffer_w = presenter->stage.width;
    state->backbuffer_h = presenter->stage.height;

    rc = pr_d3d11_create_runtime(state);
    if (rc != PR_OK) {
        pr_d3d11_release_upload_texture(state);
        pr_d3d11_release_rtv(state);
        pr_d3d11_release_shader_objects(state);
        pr_d3d11_release_swap_chain(state);
        pr_d3d11_release_device(state);
        free(state);
        return rc;
    }

    presenter->backend_state = state;
    presenter->caps.cpu_present = 0;
    presenter->caps.native_window = 1;
    presenter->caps.gpu_texture_upload = 1;
    presenter->caps.vsync_control = 1;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 0;
    presenter->caps.shader_postfx_ready = 1;
    presenter->caps.dirty_rect_present = state->swap_chain1 ? 1 : 0;
    return PR_OK;
}

static void pr_d3d11_destroy(PR_Presenter *presenter)
{
    PR_D3D11State *state;

    if (!presenter) {
        return;
    }

    state = (PR_D3D11State *)presenter->backend_state;
    if (!state) {
        return;
    }

    pr_d3d11_release_upload_texture(state);
    pr_d3d11_release_rtv(state);
    pr_d3d11_release_shader_objects(state);
    pr_d3d11_release_swap_chain(state);
    pr_d3d11_release_device(state);
    free(state);
    presenter->backend_state = 0;
}

static int pr_d3d11_resize(PR_Presenter *presenter, int width, int height)
{
    PR_D3D11State *state;
    HRESULT hr;
    int rc;

    if (!presenter || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    state = (PR_D3D11State *)presenter->backend_state;
    if (!state || !state->swap_chain || !state->context) {
        return PR_ERR_INVALID_ARG;
    }

    state->backbuffer_w = width;
    state->backbuffer_h = height;
    pr_d3d11_release_upload_texture(state);
    pr_d3d11_release_rtv(state);
    ID3D11DeviceContext_OMSetRenderTargets(state->context,
                                           0u,
                                           (ID3D11RenderTargetView *const *)0,
                                           (ID3D11DepthStencilView *)0);
    ID3D11DeviceContext_ClearState(state->context);
    ID3D11DeviceContext_Flush(state->context);

    hr = IDXGISwapChain_ResizeBuffers(state->swap_chain,
                                      0u,
                                      (UINT)width,
                                      (UINT)height,
                                      DXGI_FORMAT_UNKNOWN,
                                      0u);
    if (FAILED(hr)) {
        return pr_d3d11_result_from_hr(hr);
    }

    rc = pr_d3d11_acquire_rtv(state);
    if (rc != PR_OK) {
        return rc;
    }

    return PR_OK;
}

static int pr_d3d11_present_regions(PR_Presenter *presenter,
                                    const PR_TargetDesc *stage,
                                    const PR_RectI *regions,
                                    int region_count)
{
    PR_D3D11State *state;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }

    state = (PR_D3D11State *)presenter->backend_state;
    if (!state) {
        return PR_ERR_STATE;
    }

    return pr_d3d11_present_regions_internal(presenter, state, stage, regions, region_count);
}

static int pr_d3d11_present_region(PR_Presenter *presenter,
                                   const PR_TargetDesc *stage,
                                   const PR_RectI *region)
{
    return pr_d3d11_present_regions(presenter, stage, region, region ? 1 : 0);
}

static int pr_d3d11_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    return pr_d3d11_present_regions(presenter,
                                    stage,
                                    (const PR_RectI *)0,
                                    0);
}

#else

static int pr_d3d11_create(PR_Presenter *presenter)
{
    (void)presenter;
    return PR_ERR_UNSUPPORTED;
}

static void pr_d3d11_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_d3d11_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_ERR_UNSUPPORTED;
}

static int pr_d3d11_present_regions(PR_Presenter *presenter,
                                    const PR_TargetDesc *stage,
                                    const PR_RectI *regions,
                                    int region_count)
{
    (void)presenter;
    (void)stage;
    (void)regions;
    (void)region_count;
    return PR_ERR_UNSUPPORTED;
}

static int pr_d3d11_present_region(PR_Presenter *presenter,
                                   const PR_TargetDesc *stage,
                                   const PR_RectI *region)
{
    (void)presenter;
    (void)stage;
    (void)region;
    return PR_ERR_UNSUPPORTED;
}

static int pr_d3d11_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_ERR_UNSUPPORTED;
}

#endif

const PR_BackendOps *pr_backend_ops_win32_d3d11(void)
{
    static const PR_BackendOps ops = {
        "win32-d3d11",
        pr_d3d11_create,
        pr_d3d11_destroy,
        pr_d3d11_resize,
        pr_d3d11_present,
        pr_d3d11_present_region,
        pr_d3d11_present_regions
    };

    return &ops;
}
