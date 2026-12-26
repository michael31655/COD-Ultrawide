// Stands in for the game: hidden window, own drawing, no game code. Draws frames in the order the recordings showed.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <stdio.h>
#include <math.h>
#include "shaders.h"
#include "test_shaders.h"
static int bad; static void check(int ok, const char *s) { printf("%s  %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static int W = 1280, H = 360;
static ID3D11Device *d; static ID3D11DeviceContext *c; static IDXGISwapChain *sc; static ID3D11Texture2D *back, *rd; static ID3D11RenderTargetView *rt, *off; static ID3D11VertexShader *vs; static ID3D11PixelShader *white, *dark; static ID3D11BlendState *blend; static ID3D11RasterizerState *cut;
static UINT px(int x, int y) { D3D11_MAPPED_SUBRESOURCE m; UINT v = 0; if (SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)rd, 0, D3D11_MAP_READ, 0, &m))) { v = ((UINT *)((BYTE *)m.pData + y * m.RowPitch))[x] & 0xffffff; ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)rd, 0); } return v; }
static void span(int y, int x0, int x1, int *a, int *b) { *a = -1; *b = -1; for (int x = x0; x < x1; x++) if (px(x, y) == 0xffffff) { if (*a < 0) *a = x; *b = x + 1; } }
static void step(ID3D11RenderTargetView *to, ID3D11PixelShader *ps, ID3D11BlendState *b, float x, float y, float w, float h, D3D11_RECT *cutout) {
    D3D11_VIEWPORT v = { x, y, w, h, 0, 1 }; D3D11_RECT all = { 0, 0, W, H }; float f[4] = {0};
    ID3D11DeviceContext_OMSetRenderTargets(c, 1, &to, NULL); ID3D11DeviceContext_OMSetBlendState(c, b, f, ~0u); ID3D11DeviceContext_RSSetViewports(c, 1, &v); ID3D11DeviceContext_RSSetScissorRects(c, 1, cutout ? cutout : &all); ID3D11DeviceContext_RSSetState(c, cut);
    ID3D11DeviceContext_IASetPrimitiveTopology(c, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(c, vs, NULL, 0); ID3D11DeviceContext_PSSetShader(c, ps, NULL, 0); ID3D11DeviceContext_DrawInstanced(c, 3, 1, 0, 0); }
static void read_buffer(ID3D11Buffer *b, float *out, UINT n) { D3D11_BUFFER_DESC s = { n, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0 }; ID3D11Buffer *t; ID3D11Device_CreateBuffer(d, &s, NULL, &t); ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)t, (ID3D11Resource *)b); D3D11_MAPPED_SUBRESOURCE m; ID3D11DeviceContext_Map(c, (ID3D11Resource *)t, 0, D3D11_MAP_READ, 0, &m); memcpy(out, m.pData, n); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)t, 0); ID3D11Buffer_Release(t); }
// view x projection for row vectors; the camera is turned and moved
static void camera(float *m, float a, float b) { float ca = cosf(.7f), sa = sinf(.7f), t[16] = { ca * a, .3f * sa * b, sa, sa, 0, .9539392f * b, .3f, .3f, -sa * a, .3f * ca * b, ca, ca, 5 * a, 6 * b, 7, 8 }; memcpy(m, t, 64); }
static void inverse(float *m, float a, float b) { float ca = cosf(.7f), sa = sinf(.7f), t[16] = { ca / a, 0, -sa / a, 0, .2f * sa / b, .9797959f / b, .2f * ca / b, 0, 3, 4, 5, 6, 7, 8, 9, 1 }; memcpy(m, t, 64); }
static int near_(const float *x, const float *y, int n) { for (int i = 0; i < n; i++) if (fabsf(x[i] - y[i]) > 1e-4f * (1 + fabsf(y[i]))) return 0; return 1; }
// ---- the HUD as the game draws it: rectangles in a ring buffer, 32 bytes a corner
static ID3D11Buffer *ring, *idx, *cb; static ID3D11VertexShader *hvs; static ID3D11InputLayout *il; static UINT ring_at; static float scene[756];
#define RING 256
static void setup2d(int pixels) { D3D11_MAPPED_SUBRESOURCE m; float z[756] = {0}; if (pixels) { z[32] = 2.f / W; z[37] = -2.f / H; z[44] = -1; z[45] = 1; z[47] = 1; } else { float k = 1.99723f; z[32] = 2 * k / 1920; z[37] = -2 * k / 1080; z[44] = -k; z[45] = k; z[47] = k; }
    z[33] = z[34] = z[35] = z[36] = z[38] = z[39] = z[46] = 0; ID3D11DeviceContext_Map(c, (ID3D11Resource *)cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m); memcpy(m.pData, z, 3024); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)cb, 0); }
static void quad(ID3D11PixelShader *ps, float x, float y, float w, float h, D3D11_RECT *cutout) {
    D3D11_MAPPED_SUBRESOURCE m; D3D11_MAP how = D3D11_MAP_WRITE_NO_OVERWRITE; if (ring_at + 4 > RING) { ring_at = 0; how = D3D11_MAP_WRITE_DISCARD; }
    ID3D11DeviceContext_Map(c, (ID3D11Resource *)ring, 0, how, 0, &m); float v[4][8] = { { x, y, 0, 1 }, { x + w, y, 0, 1 }, { x + w, y + h, 0, 1 }, { x, y + h, 0, 1 } }; memcpy((char *)m.pData + ring_at * 32, v, sizeof v); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)ring, 0);
    D3D11_VIEWPORT p = { 0, 0, W, H, 0, 1 }; D3D11_RECT all = { 0, 0, W, H }; float f[4] = {0}; UINT st = 32, of = 0; ID3D11DeviceContext_OMSetRenderTargets(c, 1, &rt, NULL); ID3D11DeviceContext_OMSetBlendState(c, blend, f, ~0u); ID3D11DeviceContext_RSSetState(c, cut);
    ID3D11DeviceContext_RSSetViewports(c, 1, &p); ID3D11DeviceContext_RSSetScissorRects(c, 1, cutout ? cutout : &all); ID3D11DeviceContext_IASetInputLayout(c, il); ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &ring, &st, &of); ID3D11DeviceContext_IASetIndexBuffer(c, idx, DXGI_FORMAT_R16_UINT, 0);
    ID3D11DeviceContext_IASetPrimitiveTopology(c, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(c, hvs, NULL, 0); ID3D11DeviceContext_VSSetConstantBuffers(c, 1, 1, &cb); ID3D11DeviceContext_PSSetShader(c, ps, NULL, 0); ID3D11DeviceContext_DrawIndexedInstanced(c, 6, 1, 0, ring_at, 0); ring_at += 4; }
int main(int argc, char **argv) {
    const char *o = argc > 1 ? argv[1] : ""; int fix = !!strchr(o, 'f'), chain1 = !!strchr(o, '1'); if (strchr(o, 'n')) W = 640; int video = !!strchr(o, 'v'), plain = !!strchr(o, 'o'); wchar_t p[MAX_PATH]; float k = W == 640 || !fix ? 1 : .5f;
    HMODULE m = LoadLibraryW(L"d3d11.dll"); GetModuleFileNameW(m, p, MAX_PATH); check(!wcsstr(p, L"System32") && !wcsstr(p, L"SYSTEM32"), "our d3d11.dll is the one loaded");
    PFN_D3D11_CREATE_DEVICE make = (PFN_D3D11_CREATE_DEVICE)GetProcAddress(m, "D3D11CreateDevice"); HWND w = CreateWindowW(L"STATIC", L"standin", WS_POPUP, 0, 0, W, H, NULL, NULL, NULL, NULL);
    IDXGIFactory2 *f = NULL; CreateDXGIFactory1(&IID_IDXGIFactory2, (void **)&f);
    HRESULT h = make(NULL, strchr(o, 'w') ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &d, NULL, &c); if (FAILED(h)) { check(0, "device made"); return 1; }
    if (chain1) { DXGI_SWAP_CHAIN_DESC1 s = { W, H, DXGI_FORMAT_R8G8B8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_SEQUENTIAL }; IDXGISwapChain1 *q = NULL; h = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown *)d, w, &s, NULL, NULL, &q); sc = (IDXGISwapChain *)q; }
    else { DXGI_SWAP_CHAIN_DESC s = { { W, H, {60, 1}, DXGI_FORMAT_R8G8B8A8_UNORM }, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1, w, TRUE, DXGI_SWAP_EFFECT_SEQUENTIAL }; h = IDXGIFactory2_CreateSwapChain(f, (IUnknown *)d, &s, &sc); }
    if (FAILED(h)) { check(0, "window picture made"); return 1; }
    IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&back); D3D11_TEXTURE2D_DESC td; ID3D11Texture2D_GetDesc(back, &td); td.MiscFlags = 0; td.BindFlags = D3D11_BIND_RENDER_TARGET; ID3D11Texture2D *tx; ID3D11Device_CreateTexture2D(d, &td, NULL, &tx); ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)tx, NULL, &off);
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; ID3D11Device_CreateTexture2D(d, &td, NULL, &rd); ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)back, NULL, &rt);
    ID3D11Device_CreateVertexShader(d, vs_code, sizeof vs_code, NULL, &vs); ID3D11Device_CreatePixelShader(d, white_code, sizeof white_code, NULL, &white); ID3D11Device_CreatePixelShader(d, black_code, sizeof black_code, NULL, &dark);
    D3D11_BLEND_DESC bl = {0}; bl.RenderTarget[0] = (D3D11_RENDER_TARGET_BLEND_DESC){ TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 15 }; ID3D11Device_CreateBlendState(d, &bl, &blend);
    D3D11_RASTERIZER_DESC rs = { D3D11_FILL_SOLID, D3D11_CULL_NONE }; rs.ScissorEnable = TRUE; rs.DepthClipEnable = TRUE; ID3D11Device_CreateRasterizerState(d, &rs, &cut);
    D3D11_BUFFER_DESC bd = { 3024, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; ID3D11Buffer *big, *small, *other; ID3D11Device_CreateBuffer(d, &bd, NULL, &big); bd.ByteWidth = 512; ID3D11Device_CreateBuffer(d, &bd, NULL, &other); bd.ByteWidth = 240; bd.Usage = D3D11_USAGE_DEFAULT; bd.CPUAccessFlags = 0; ID3D11Device_CreateBuffer(d, &bd, NULL, &small);
    float s16 = 16.f / 9, in[756], want[756], got[756]; for (int i = 0; i < 756; i++) in[i] = want[i] = .01f * (i % 97); 
    camera(in, 1.2282f, 1.2282f * s16); camera(want, 1.2282f * k, 1.2282f * s16); inverse(in + 16, 1.2282f, 1.2282f * s16); inverse(want + 16, 1.2282f * k, 1.2282f * s16); // must change
    camera(in + 32, .6141f, 2.1835f); camera(want + 32, .6141f, 2.1835f); // a mission camera: must stay
    if (k < 1) { // the game at Field of View 120: 16:9, its inverse, a 32:9 mission, a zoom between, and a blur step that must stay
        float y0 = .595f * s16; camera(in + 64, .595f, y0); camera(want + 64, .595f, .595f * 32 / 9); inverse(in + 80, .595f, y0); inverse(want + 80, .595f, .595f * 32 / 9); camera(in + 96, .2975f, y0); camera(want + 96, .595f, .595f * 32 / 9);
        float h = 2.1835f * 9 / 32; camera(in + 112, .9f, .9f * s16); camera(want + 112, h, 2.1835f); camera(in + 128, .0125f, .0125f * 32 / 9); camera(want + 128, .0125f, .0125f * 32 / 9); }
    float I[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 9, 8, 7, 1 }; memcpy(in + 48, I, 64); memcpy(want + 48, I, 64);
    D3D11_MAPPED_SUBRESOURCE mp; D3D11_BUFFER_DESC sb; (void)sb; int soon = !!strchr(o, 's'), frames = soon ? 120 : 40; HRESULT ph = S_OK;
    { bd = (D3D11_BUFFER_DESC){ RING * 32, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; ID3D11Device_CreateBuffer(d, &bd, NULL, &ring); WORD ii[6] = { 3, 0, 2, 2, 0, 1 }; bd = (D3D11_BUFFER_DESC){ 12, D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, 0, 0, 0 }; D3D11_SUBRESOURCE_DATA sd = { ii }; ID3D11Device_CreateBuffer(d, &bd, &sd, &idx);
      D3D11_INPUT_ELEMENT_DESC e = { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 }; ID3D11Device_CreateVertexShader(d, hud_code, sizeof hud_code, NULL, &hvs); ID3D11Device_CreateInputLayout(d, &e, 1, hud_code, sizeof hud_code, &il); cb = big; memcpy(scene, in, sizeof scene);
      if (video) for (int i = 0; i < 3; i++) { D3D11_TEXTURE2D_DESC v = { i ? 640 : 1280, i ? 360 : 720, 1, 1, DXGI_FORMAT_R8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE }; ID3D11Texture2D *x; ID3D11ShaderResourceView *sv; ID3D11Device_CreateTexture2D(d, &v, NULL, &x); ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)x, NULL, &sv); ID3D11DeviceContext_PSSetShaderResources(c, i, 1, &sv); } }
    for (int frame = 0; frame < frames; frame++) {
        if (soon) Sleep(15);
        if (!soon || frame <= 5 || frame > 20) {
        ID3D11DeviceContext_Map(c, (ID3D11Resource *)big, 0, D3D11_MAP_WRITE_DISCARD, 0, &mp); memcpy(mp.pData, in, 3024); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)big, 0);
        ID3D11DeviceContext_Map(c, (ID3D11Resource *)other, 0, D3D11_MAP_WRITE_DISCARD, 0, &mp); memcpy(mp.pData, in, 512); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)other, 0);
        ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)small, 0, NULL, in, 0, 0); }
        step(off, white, NULL, 0, 0, W, H, NULL); step(off, white, blend, 20, 20, 100, 100, NULL); // 3D
        if (frame == frames - 1 || frame == 5) { read_buffer(big, got, 3024); check(near_(got, want, 756), k < 1 ? "cameras: Field of View 80 and 120, inverses, mission, zoom; everything else untouched" : "camera data untouched"); }
        step(rt, plain ? white : dark, NULL, 0, 0, W, H, NULL);                                                  // the opaque full-screen step
        setup2d(0); double u = 1920.0 / W; // the HUD counts 1920 x 1080
        if (video) { if (!plain) quad(white, 0, 0, 1920, 1080, NULL); } else {
        quad(dark, 0, 0, 1920, 1080, NULL); quad(white, -20, 1020, 1960, 30, NULL);            // covers: the whole screen, and a strip that reaches past both sides
        quad(white, (W / 2 - 100) * u, 600, 200 * u, 120, NULL); quad(white, 0, 900, 80 * u, 60, NULL); quad(white, (W - 80) * u, 900, 80 * u, 60, NULL); // middle, left edge, right edge
        D3D11_RECT r = { W / 2, 250, W / 2 + 60, 270 }; quad(white, 10, 700, 1900, 150, &r); // cut out of a wider part
        float jx = .137f + frame % 7 * .01f; quad(white, 1500 + jx - 60, 300.11f - 30, 240, 24, NULL); quad(white, 1500 + jx - 30, 300.11f - 6, 60, 60, NULL); // an icon with a label above it; its middle is at 1500, 324
        setup2d(1); quad(white, W / 2 - 20, 100, 40, 10, NULL); }                             // the crosshair, in screen pixels
        ph = chain1 ? IDXGISwapChain1_Present1((IDXGISwapChain1 *)sc, 0, 0, &(DXGI_PRESENT_PARAMETERS){0}) : IDXGISwapChain_Present(sc, 0, 0);
        if (frame == frames - 1 || frame == 5) {
            D3D11_VIEWPORT v; UINT n = 1; ID3D11DeviceContext_RSGetViewports(c, &n, &v); ID3D11PixelShader *ps; ID3D11DeviceContext_PSGetShader(c, &ps, NULL, NULL); check(v.Width == W && v.TopLeftX == 0 && ps == white, "the game's own drawing state is back");
            ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)rd, (ID3D11Resource *)back); int a, b; float x0 = W * (1 - k) / 2; char t[200];
            if (video) { span(180, 0, W, &a, &b); sprintf(t, "video, %d to %d, sides %06x %06x", a, b, px(3, 180), px(W - 3, 180)); check(a == (int)x0 && b == W - (int)x0 && (k == 1 || (!px(3, 180) && !px(W - 3, 180))), t); } else {
            span(220, 0, W, &a, &b); sprintf(t, "middle HUD part, %d to %d", a, b); check(abs(a - (int)(x0 + (W / 2 - 100) * k)) < 2 && abs(b - a - (int)(200 * k)) < 3, t);
            span(310, 0, W / 2, &a, &b); sprintf(t, "left HUD part, %d to %d", a, b); check(abs(a - (int)x0) < 2 && abs(b - a - (int)(80 * k)) < 3, t);
            span(310, W / 2, W, &a, &b); sprintf(t, "right HUD part, %d to %d", a, b); check(abs(b - (int)(W - x0)) < 2 && abs(b - a - (int)(80 * k)) < 3, t);
            span(260, 0, W, &a, &b); sprintf(t, "cut-out HUD part, %d to %d", a, b); check(abs(a - W / 2) < 2 && abs(b - a - (int)(60 * k)) < 3, t);
            span(345, 0, W, &a, &b); sprintf(t, "strip over the whole width, %d to %d", a, b); check(a == 0 && b == W, t);
            check(px(2, 150) == px(W - 3, 150) && px(2, 150) == px(W / 2, 150), "fade over the whole width");
            span(105, 0, W, &a, &b); sprintf(t, "crosshair, %d to %d", a, b); check(a <= W / 2 - 20 && a >= W / 2 - 21 && px(W / 2 + 19, 105) == 0xffffff && px(W / 2 + 21, 105) != 0xffffff, t);
            // the icon belongs on its target: game place 1500, 324 on its sheet, which this first camera (Field of View 80 at 16:9) moves to half the distance from the middle
            int icons = GetEnvironmentVariableA("COD_UW_TEST_ICONS", NULL, 0) > 0; double cx = k < 1 ? W / 2 + (1500 / 960. - 1) * W / 2 * .5 : 1500 / u, half = 30 / u * k; int row = 324 * H / 1080 + 5; span(row, W / 2 + 30, W, &a, &b);
            sprintf(t, "icon, %d to %d, should be %.0f to %.0f", a, b, cx - half, cx + half); if (icons || k == 1) check(abs(a - (int)(cx - half)) < 3 && abs(b - (int)(cx + half)) < 3, t);
            }
            if (GetEnvironmentVariableA("COD_UW_TEST_POINTER", NULL, 0)) { span(93, W / 2 - 20, W / 2 + 20, &a, &b); sprintf(t, "pointer drawn at %d to %d", a, b); check(k == 1 ? a < 0 : a >= W / 2 && b <= W / 2 + 8 && b > a, t); }
            read_buffer(small, got, 240); check(near_(got, want, 60), "small camera buffer too"); read_buffer(other, got, 512); check(near_(got, in, 128), "other buffers untouched");
        }
    }
    check(SUCCEEDED(ph) && SUCCEEDED(ID3D11Device_GetDeviceRemovedReason(d)), "device still healthy");
    IDXGIDevice *g = NULL; IUnknown *q = NULL; ID3D11Device_QueryInterface(d, &IID_IDXGIDevice, (void **)&g); HRESULT(WINAPI * wrap)(IDXGIDevice *, IUnknown **) = (void *)GetProcAddress(m, "CreateDirect3D11DeviceFromDXGIDevice"); check(wrap && SUCCEEDED(wrap(g, &q)) && q, "pass-through export works");
    printf("%d failed\n", bad); return bad;
}
