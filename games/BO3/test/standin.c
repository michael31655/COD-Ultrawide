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
static UINT RING = 60000; // about 2 MB, so that it has places far from each other
static int load;
static int far_writes; static UINT tint;
static void setup2d(int pixels) { D3D11_MAPPED_SUBRESOURCE m; float z[756] = {0}; if (pixels) { z[32] = 2.f / W; z[37] = -2.f / H; z[44] = -1; z[45] = 1; z[47] = 1; } else { float k = 1.99723f; z[32] = 2 * k / 1920; z[37] = -2 * k / 1080; z[44] = -k; z[45] = k; z[47] = k; }
    z[33] = z[34] = z[35] = z[36] = z[38] = z[39] = z[46] = 0; ID3D11DeviceContext_Map(c, (ID3D11Resource *)cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m); memcpy(m.pData, z, 3024); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)cb, 0); }
static void quad(ID3D11PixelShader *ps, float x, float y, float w, float h, D3D11_RECT *cutout) {
    D3D11_MAPPED_SUBRESOURCE m; D3D11_MAP how = D3D11_MAP_WRITE_NO_OVERWRITE; static int calls; if (++calls % 5 == 0) ring_at += 20011; if (ring_at + 4 > RING) { ring_at = 0; how = D3D11_MAP_WRITE_DISCARD; }
    ID3D11DeviceContext_Map(c, (ID3D11Resource *)ring, 0, how, 0, &m); float v[4][8] = { { x, y, 0, 1 }, { x + w, y, 0, 1 }, { x + w, y + h, 0, 1 }, { x, y + h, 0, 1 } }; for (int i = 0; i < 4; i++) memcpy(&v[i][4], &tint, 4); if (far_writes && ring_at > 24000) *((char *)m.pData + 40) = (char)calls; memcpy((char *)m.pData + ring_at * 32, v, sizeof v); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)ring, 0);
    D3D11_VIEWPORT p = { 0, 0, W, H, 0, 1 }; D3D11_RECT all = { 0, 0, W, H }; float f[4] = {0}; UINT st = 32, of = 0; ID3D11DeviceContext_OMSetRenderTargets(c, 1, &rt, NULL); ID3D11DeviceContext_OMSetBlendState(c, blend, f, ~0u); ID3D11DeviceContext_RSSetState(c, cut);
    ID3D11DeviceContext_RSSetViewports(c, 1, &p); ID3D11DeviceContext_RSSetScissorRects(c, 1, cutout ? cutout : &all); ID3D11DeviceContext_IASetInputLayout(c, il); ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &ring, &st, &of); ID3D11DeviceContext_IASetIndexBuffer(c, idx, DXGI_FORMAT_R16_UINT, 0);
    ID3D11DeviceContext_IASetPrimitiveTopology(c, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(c, hvs, NULL, 0); ID3D11DeviceContext_VSSetConstantBuffers(c, 1, 1, &cb); ID3D11DeviceContext_PSSetShader(c, ps, NULL, 0); ID3D11DeviceContext_DrawIndexedInstanced(c, 6, 1, 0, ring_at, 0); ring_at += 4; }
// The name of an ally, as the game draws it: every letter twice, first a shadow, in one step. The very first corner arrives as 0, 0.
static void name_at(ID3D11PixelShader *ps, float x, float y, UINT color) {
    float v[16][8] = {{0}}; for (int i = 0; i < 4; i++) { float a = x + i / 2 * 12 + !(i & 1), b = y + !(i & 1); float k[4][2] = { { a, b }, { a + 10, b }, { a + 10, b + 14 }, { a, b + 14 } }; UINT col = i & 1 ? color : 0xff000000; for (int j = 0; j < 4; j++) { v[i * 4 + j][0] = k[j][0]; v[i * 4 + j][1] = k[j][1]; v[i * 4 + j][3] = 1; memcpy(&v[i * 4 + j][4], &col, 4); } }
    if (W > 640) v[0][0] = v[0][1] = 0; quad(ps, -50, -50, 1, 1, NULL); D3D11_MAPPED_SUBRESOURCE m; ring_at = ring_at + 16 > RING ? 0 : ring_at; ID3D11DeviceContext_Map(c, (ID3D11Resource *)ring, 0, ring_at ? D3D11_MAP_WRITE_NO_OVERWRITE : D3D11_MAP_WRITE_DISCARD, 0, &m); memcpy((char *)m.pData + ring_at * 32, v, sizeof v); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)ring, 0);
    ID3D11DeviceContext_DrawIndexedInstanced(c, 24, 1, 0, ring_at, 0); ring_at += 16; }
// The symbols of two rooms in one step, as the safehouse draws them. Their middles are at xa and xb.
static void two_symbols(ID3D11PixelShader *ps, float xa, float xb, float y) {
    float v[8][8] = {{0}}; for (int i = 0; i < 8; i++) { v[i][0] = (i < 4 ? xa : xb) - 30 + (i % 4 == 1 || i % 4 == 2) * 60; v[i][1] = y - 30 + (i % 4 > 1) * 60; v[i][3] = 1; }
    quad(ps, -50, -50, 1, 1, NULL); D3D11_MAPPED_SUBRESOURCE m; ring_at = ring_at + 8 > RING ? 0 : ring_at; ID3D11DeviceContext_Map(c, (ID3D11Resource *)ring, 0, ring_at ? D3D11_MAP_WRITE_NO_OVERWRITE : D3D11_MAP_WRITE_DISCARD, 0, &m); memcpy((char *)m.pData + ring_at * 32, v, sizeof v); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)ring, 0);
    ID3D11DeviceContext_DrawIndexedInstanced(c, 12, 1, 0, ring_at, 0); ring_at += 8; }
int main(int argc, char **argv) {
    const char *o = argc > 1 ? argv[1] : ""; int fix = !!strchr(o, 'f'), chain1 = !!strchr(o, '1'); if (strchr(o, 'n')) W = 640; int video = !!strchr(o, 'v'), plain = !!strchr(o, 'o'); far_writes = !!strchr(o, 'x'); load = !!strchr(o, 'b'); int cut_to = !!strchr(o, 'c'), zoom = !!strchr(o, 'z'), single = !!strchr(o, 'r'), on_black = !!strchr(o, 'k'), picture = on_black || strchr(o, 'j'), names = !!strchr(o, 'm'), mission = !!strchr(o, 'h'); if (load) RING = 573440; wchar_t p[MAX_PATH]; float k = W == 640 || !fix ? 1 : .5f;
    HMODULE m = LoadLibraryW(L"d3d11.dll"); GetModuleFileNameW(m, p, MAX_PATH); check(!wcsstr(p, L"System32") && !wcsstr(p, L"SYSTEM32"), "our d3d11.dll is the one loaded");
    PFN_D3D11_CREATE_DEVICE make = (PFN_D3D11_CREATE_DEVICE)GetProcAddress(m, "D3D11CreateDevice"); HWND w = CreateWindowW(L"STATIC", L"standin", WS_POPUP, 0, 0, W, H, NULL, NULL, NULL, NULL);
    IDXGIFactory2 *f = NULL; CreateDXGIFactory1(&IID_IDXGIFactory2, (void **)&f);
    HRESULT h = make(NULL, strchr(o, 'w') ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &d, NULL, &c); if (FAILED(h)) { check(0, "device made"); return 1; }
    if (chain1) { DXGI_SWAP_CHAIN_DESC1 s = { W, H, DXGI_FORMAT_R8G8B8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_SEQUENTIAL }; IDXGISwapChain1 *q = NULL; h = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown *)d, w, &s, NULL, NULL, &q); sc = (IDXGISwapChain *)q; }
    else { DXGI_SWAP_CHAIN_DESC s = { { W, H, {60, 1}, DXGI_FORMAT_R8G8B8A8_UNORM }, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1, w, TRUE, DXGI_SWAP_EFFECT_SEQUENTIAL }; h = IDXGIFactory2_CreateSwapChain(f, (IUnknown *)d, &s, &sc); }
    if (FAILED(h)) { check(0, "window picture made"); return 1; }
    IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&back); D3D11_TEXTURE2D_DESC td; ID3D11Texture2D_GetDesc(back, &td); td.MiscFlags = 0; td.BindFlags = D3D11_BIND_RENDER_TARGET; ID3D11Texture2D *tx; ID3D11Device_CreateTexture2D(d, &td, NULL, &tx); ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)tx, NULL, &off);
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; ID3D11Device_CreateTexture2D(d, &td, NULL, &rd); ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)back, NULL, &rt);
    ID3D11Device_CreateVertexShader(d, vs_code, sizeof vs_code, NULL, &vs); ID3D11Device_CreatePixelShader(d, white_code, sizeof white_code, NULL, &white); ID3D11Device_CreatePixelShader(d, black_code, sizeof black_code, NULL, &dark); ID3D11PixelShader *left; ID3D11Device_CreatePixelShader(d, half_code, sizeof half_code, NULL, &left);
    D3D11_BLEND_DESC bl = {0}; bl.RenderTarget[0] = (D3D11_RENDER_TARGET_BLEND_DESC){ TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 15 }; ID3D11Device_CreateBlendState(d, &bl, &blend);
    D3D11_RASTERIZER_DESC rs = { D3D11_FILL_SOLID, D3D11_CULL_NONE }; rs.ScissorEnable = TRUE; rs.DepthClipEnable = TRUE; ID3D11Device_CreateRasterizerState(d, &rs, &cut);
    D3D11_BUFFER_DESC bd = { 3024, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; ID3D11Buffer *big, *small, *other; ID3D11Device_CreateBuffer(d, &bd, NULL, &big); bd.ByteWidth = 512; ID3D11Device_CreateBuffer(d, &bd, NULL, &other); bd.ByteWidth = 240; bd.Usage = D3D11_USAGE_DEFAULT; bd.CPUAccessFlags = 0; ID3D11Device_CreateBuffer(d, &bd, NULL, &small);
    float s16 = 16.f / 9, in[756], want[756], got[756]; for (int i = 0; i < 756; i++) in[i] = want[i] = .01f * (i % 97); 
    camera(in, 1.2282f, 1.2282f * s16); float held = k < 1 ? .6596f : 1.2282f; camera(want, held, k < 1 ? held * 32 / 9 : 1.2282f * s16); inverse(in + 16, 1.2282f, 1.2282f * s16); inverse(want + 16, held, k < 1 ? held * 32 / 9 : 1.2282f * s16); // must change
    camera(in + 32, .6141f, 2.1835f); camera(want + 32, k < 1 ? held : .6141f, k < 1 ? held * 32 / 9 : 2.1835f); // a mission camera
    if (mission) { memcpy(in, in + 32, 64); memcpy(want, want + 32, 64); }
    if (k < 1 && !mission) { // the game at Field of View 120: 16:9, its inverse, a 32:9 mission, a zoom between, and a blur step that must stay
        float y0 = .595f * s16; camera(in + 64, .595f, y0); float in1 = .595f * 1.01f; camera(want + 64, in1, in1 * 32 / 9); inverse(in + 80, .595f, y0); inverse(want + 80, in1, in1 * 32 / 9); camera(in + 96, .2975f, y0); camera(want + 96, in1, in1 * 32 / 9);
        camera(in + 112, .9f, .9f * s16); camera(want + 112, held, held * 32 / 9); camera(in + 128, .0125f, .0125f * 32 / 9); camera(want + 128, .0125f, .0125f * 32 / 9); }
    float I[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 9, 8, 7, 1 }; memcpy(in + 48, I, 64); memcpy(want + 48, I, 64);
    // The view's scale as plain numbers beside the matrices: x0, y0 of the first camera, and what they must become. numbers: a block of 2016 bytes, in its three layouts
    float x0c = mission ? .6141f : 1.2282f, y0c = mission ? 2.1835f : 1.2282f * s16, x1c = k < 1 ? held : x0c, y1c = k < 1 ? held * 32 / 9 : y0c, A = k < 1 ? 32.f / 9 : s16, sA = y0c / x0c; ID3D11Buffer *numbers[3]; float nin[3][504], nwant[3][504], nmore[4] = { .5625f, 1, .3f, .3f * 16 / 9 };
    in[292] = 2 * A / y0c; in[293] = -2 / y0c; in[294] = A / y0c; in[295] = -1 / y0c; want[292] = 2 * A / y1c; want[293] = -2 / y1c; want[294] = A / y1c; want[295] = -1 / y1c;
    for (int i = 0; i < 3; i++) { bd = (D3D11_BUFFER_DESC){ 2016, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; ID3D11Device_CreateBuffer(d, &bd, NULL, &numbers[i]); for (int j = 0; j < 504; j++) nin[i][j] = .013f * (j % 89); memcpy(nin[i] + 300, nmore, 16); memcpy(nwant[i], nin[i], 2016); }
    nin[0][16] = 1 / x0c; nin[0][17] = 1 / y0c; nwant[0][16] = 1 / x1c; nwant[0][17] = 1 / y1c; nin[1][0] = x0c; nin[1][1] = y0c; nin[1][2] = nin[1][3] = nwant[1][2] = nwant[1][3] = 0; nwant[1][0] = x1c; nwant[1][1] = y1c; nin[2][62] = 2 / x0c; nin[2][63] = 2 / y0c; nwant[2][62] = 2 / x1c; nwant[2][63] = 2 / y1c;
    nin[2][16] = nwant[2][16] = .5625f; nin[2][17] = nwant[2][17] = 1; (void)sA; // the right shape, but not this view's scale: must stay
    D3D11_MAPPED_SUBRESOURCE mp; D3D11_BUFFER_DESC sb; (void)sb; int soon = !!strchr(o, 's'), frames = load ? 900 : (soon ? 120 : 40); HRESULT ph = S_OK;
    { bd = (D3D11_BUFFER_DESC){ RING * 32, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; ID3D11Device_CreateBuffer(d, &bd, NULL, &ring); WORD ii[24]; for (int i = 0; i < 24; i++) ii[i] = (WORD)(i / 6 * 4 + (int[]){ 3, 0, 2, 2, 0, 1 }[i % 6]); bd = (D3D11_BUFFER_DESC){ 48, D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, 0, 0, 0 }; D3D11_SUBRESOURCE_DATA sd = { ii }; ID3D11Device_CreateBuffer(d, &bd, &sd, &idx);
      D3D11_INPUT_ELEMENT_DESC e = { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 }; ID3D11Device_CreateVertexShader(d, hud_code, sizeof hud_code, NULL, &hvs); ID3D11Device_CreateInputLayout(d, &e, 1, hud_code, sizeof hud_code, &il); cb = big; memcpy(scene, in, sizeof scene);
      if (video) for (int i = 0; i < (single ? 1 : 3); i++) { D3D11_TEXTURE2D_DESC v = { i ? 640 : 1280, i ? 360 : 720, 1, 1, single ? DXGI_FORMAT_B8G8R8A8_UNORM : DXGI_FORMAT_R8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE }; ID3D11Texture2D *x; ID3D11ShaderResourceView *sv; ID3D11Device_CreateTexture2D(d, &v, NULL, &x); ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)x, NULL, &sv); ID3D11DeviceContext_PSSetShaderResources(c, i, 1, &sv); } }
    for (int frame = 0; frame < frames; frame++) {
        if (soon) Sleep(15);
        if (cut_to || zoom) { double g = cut_to ? 2 : min(2, .65 * pow(1.05, frame)); camera(in, g, g * s16); memcpy(want, in, sizeof want); } // a scene with a view of its own, or a gun that zooms in
        if (!soon || frame <= 5 || frame > 20) {
        ID3D11DeviceContext_Map(c, (ID3D11Resource *)big, 0, D3D11_MAP_WRITE_DISCARD, 0, &mp); memcpy(mp.pData, in, 3024); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)big, 0);
        ID3D11DeviceContext_Map(c, (ID3D11Resource *)other, 0, D3D11_MAP_WRITE_DISCARD, 0, &mp); memcpy(mp.pData, in, 512); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)other, 0);
        ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)small, 0, NULL, in, 0, 0);
        for (int i = 0; i < 3; i++) { ID3D11DeviceContext_Map(c, (ID3D11Resource *)numbers[i], 0, D3D11_MAP_WRITE_DISCARD, 0, &mp); memcpy(mp.pData, nin[i], 2016); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)numbers[i], 0); } }
        step(off, white, NULL, 0, 0, W, H, NULL); step(off, white, blend, 20, 20, 100, 100, NULL); // 3D
        if (!zoom && (frame == frames - 1 || frame == 5)) { read_buffer(big, got, 3024); check(near_(got, want, 756), k < 1 ? "cameras: Field of View 80 and 120, inverses, mission, zoom; everything else untouched" : "camera data untouched");
            if (!cut_to) for (int i = 0; i < 3; i++) { float g3[504]; char t[80]; read_buffer(numbers[i], g3, 2016); sprintf(t, "view numbers, layout %d%s", i + 1, k < 1 ? "" : " untouched"); check(near_(g3, nwant[i], 504), t); } }
        step(rt, cut_to || zoom ? left : plain ? white : dark, NULL, 0, 0, W, H, NULL);                                                  // the opaque full-screen step
        setup2d(0); double u = 1920.0 / W; // the HUD counts 1920 x 1080
        if (picture) { ID3D11ShaderResourceView *none = NULL; static ID3D11ShaderResourceView *art; if (!art) { D3D11_TEXTURE2D_DESC v = { 1280, 720, 1, 1, DXGI_FORMAT_BC7_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE }; ID3D11Texture2D *x; ID3D11Device_CreateTexture2D(d, &v, NULL, &x); ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)x, NULL, &art); }
            static ID3D11ShaderResourceView *art2; if (!art2) { D3D11_TEXTURE2D_DESC v = { 640, 360, 1, 1, DXGI_FORMAT_BC7_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE }; ID3D11Texture2D *x; ID3D11Device_CreateTexture2D(d, &v, NULL, &x); ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)x, NULL, &art2); }
            tint = on_black ? (frame > 20 ? 0x80000000 : 0xff000000) : 0x40000000; ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &none); quad(dark, 0, 0, 1920, 1080, NULL); tint = ~0u; ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &art); quad(white, 0, 300, 1920, 780, NULL); ID3D11DeviceContext_PSSetShaderResources(c, 0, 1, &art2); quad(white, 0, 150, 1920, 60, NULL); tint = 0; }
        else if (cut_to || zoom) quad(white, 900, 1000, 120, 30, NULL); else if (video) { if (!plain) quad(white, 0, 0, 1920, 1080, NULL); } else {
        quad(dark, frame % 3 * 12.f, 0, 1920 - frame % 5 * 11.f - frame % 3 * 12.f, 1080, NULL); quad(white, -20, 1020, 1960, 30, NULL);            // covers: the whole screen, and a strip that reaches past both sides
        quad(white, (W / 2 - 100) * u, 600, 200 * u, 120, NULL); quad(white, 0, 900, 80 * u, 60, NULL); quad(white, (W - 80) * u, 900, 80 * u, 60, NULL); // middle, left edge, right edge
        D3D11_RECT r = { W / 2, 250, W / 2 + 60, 270 }; quad(white, 10, 700, 1900, 150, &r); // cut out of a wider part
        float jx = .137f + frame % 7 * .01f; quad(white, 1500 + jx - 60, 300.11f - 30, 240, 24, NULL); quad(white, 1500 + jx - 30, 300.11f - 6, 60, 60, NULL); // an icon with a label above it; its middle is at 1500, 324
        quad(white, 1890 + jx - 60, 500.11f - 30, 240, 24, NULL); quad(white, 1890 + jx - 30, 500.11f - 6, 60, 60, NULL); // the same at the edge of the game's sheet, with a label that runs past it
        if (GetEnvironmentVariableA("COD_UW_TEST_ICONS", NULL, 0)) two_symbols(white, 1300 + jx, 1700 + jx, 420.11f);
        setup2d(1); if (names) name_at(white, W / 2 + 150 - 11, H / 2 - 40 - 7, 0xffded694); quad(white, W / 2 - 20, 100, 40, 10, NULL); }                             // the crosshair, in screen pixels
        if (load) { setup2d(1); for (int i = 0; i < 300 + frame / 150 % 2 * 100; i++) quad(white, 3, 3, 2, 2, NULL); }
        ph = chain1 ? IDXGISwapChain1_Present1((IDXGISwapChain1 *)sc, 0, 0, &(DXGI_PRESENT_PARAMETERS){0}) : IDXGISwapChain_Present(sc, 0, 0);
        if (frame == frames - 1 || frame == 5 || (picture && frame == 2)) {
            D3D11_VIEWPORT v; UINT n = 1; ID3D11DeviceContext_RSGetViewports(c, &n, &v); ID3D11PixelShader *ps; ID3D11DeviceContext_PSGetShader(c, &ps, NULL, NULL); check(v.Width == W && v.TopLeftX == 0 && ps == white, "the game's own drawing state is back");
            ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)rd, (ID3D11Resource *)back); int a, b; float x0 = W * (1 - k) / 2; char t[200];
            if (picture) { span(60, 0, W, &a, &b); int w2 = on_black && mission ? (int)x0 : 0; sprintf(t, "second picture in frame %d, %d to %d", frame, a, b); check(a == w2 && b == W - w2, t); span(180, 0, W, &a, &b); int want_a = on_black && mission ? (int)x0 : 0; sprintf(t, "picture %s black in a %s, %d to %d", on_black ? "on" : "without", mission ? "mission" : "menu", a, b); check(a == want_a && b == W - want_a && px(W / 2, 20) != 0xffffff && (!want_a || k == 1 || (px(3, 180) == px(W / 2, 20) && px(W - 3, 180) == px(W / 2, 20))), t); }
            else if (cut_to || zoom) { span(180, 0, W, &a, &b); int in_box = cut_to && k < 1; sprintf(t, "%s, picture %d to %d, sides %06x %06x", in_box ? "16:9 scene in the middle" : "gradual zoom or 16:9 screen stays full", a, b, px(1, 180), px(W - 2, 180));
                check(in_box ? abs(a - (int)x0) < 2 && abs(b - (int)(x0 + 320 * k)) < 2 && !px(1, 180) && !px(W - 2, 180) && px(W / 2, 180) != 0 : a == 0 && b == 320 && px(W - 2, 180) != 0, t); read_buffer(big, got, 3024); (void)got; } else if (video) { span(180, 0, W, &a, &b); sprintf(t, "video, %d to %d, sides %06x %06x", a, b, px(3, 180), px(W - 3, 180)); check(a == (int)x0 && b == W - (int)x0 && (k == 1 || (!px(3, 180) && !px(W - 3, 180))), t); } else {
            span(220, 0, W, &a, &b); sprintf(t, "middle HUD part, %d to %d", a, b); check(abs(a - (int)(x0 + (W / 2 - 100) * k)) < 2 && abs(b - a - (int)(200 * k)) < 3, t);
            span(310, 0, W / 2, &a, &b); sprintf(t, "left HUD part, %d to %d", a, b); check(abs(a - (int)x0) < 2 && abs(b - a - (int)(80 * k)) < 3, t);
            span(310, W / 2, W, &a, &b); sprintf(t, "right HUD part, %d to %d", a, b); check(abs(b - (int)(W - x0)) < 2 && abs(b - a - (int)(80 * k)) < 3, t);
            span(260, 0, W, &a, &b); sprintf(t, "cut-out HUD part, %d to %d", a, b); check(abs(a - W / 2) < 2 && abs(b - a - (int)(60 * k)) < 3, t);
            span(345, 0, W, &a, &b); sprintf(t, "strip over the whole width, %d to %d", a, b); check(a == 0 && b == W, t);
            check(px(2, 150) == px(W - 3, 150) && px(2, 150) == px(W / 2, 150), "fade over the whole width");
            span(105, 0, W, &a, &b); sprintf(t, "crosshair, %d to %d", a, b); check(a <= W / 2 - 20 && a >= W / 2 - 21 && px(W / 2 + 19, 105) == 0xffffff && px(W / 2 + 21, 105) != 0xffffff, t);
            // the icon belongs on its target: game place 1500, 324 on its sheet, which this first camera (Field of View 80 at 16:9) moves towards the middle
            double turn = .6596 / 1.2282; int icons = GetEnvironmentVariableA("COD_UW_TEST_ICONS", NULL, 0) > 0; double cx = k < 1 ? W / 2 + (1500 / 960. - 1) * W / 2 * turn : 1500 / u, half = 30 / u * k; int row = (int)(H / 2 * (1 + (324 / 540. - 1) * (k < 1 ? 2 * turn : 1))) + 5; // up and down the picture grows by twice as much, as it was twice as flat
            span(row, W / 2 + 30, W, &a, &b);
            sprintf(t, "icon, %d to %d, should be %.0f to %.0f", a, b, cx - half, cx + half); if (icons || k == 1) check(abs(a - (int)(cx - half)) < 3 && abs(b - (int)(cx + half)) < 3, t);
            if (icons && k < 1) for (int i = 0; i < 2; i++) { // the two symbols that share a step, each on its own target
                cx = W / 2 + ((i ? 1700 : 1300) / 960. - 1) * W / 2 * turn; int r2 = (int)(H / 2 * (1 + (420 / 540. - 1) * 2 * turn)); span(r2, (int)cx - 40, (int)cx + 40, &a, &b); sprintf(t, "symbol %d of a shared step, %d to %d, should be %.0f to %.0f", i + 1, a, b, cx - half, cx + half); check(abs(a - (int)(cx - half)) < 3 && abs(b - (int)(cx + half)) < 3, t); }
            if (icons && k < 1) { cx = W / 2 + (1890 / 960. - 1) * W / 2 * turn; span(160, W / 2 + 30, W, &a, &b); sprintf(t, "label past the sheet's edge, %d to %d, should be %.0f to %.0f", a, b, cx - 2 * half, cx + 6 * half); check(abs(a - (int)(cx - 2 * half)) < 3 && abs(b - (int)(cx + 6 * half)) < 3, t); }
            }
            if (names) { double f = k < 1 ? .6596 / 1.2282 : 1; int row = (int)(H / 2 - 40 * (k < 1 ? 2 * f : 1)); span(row, W / 2 + 30, W, &a, &b); sprintf(t, "name of an ally, %d to %d, should be %.0f to %.0f", a, b, W / 2 + 150 * f - 11, W / 2 + 150 * f + 12); check(abs(a - (int)(W / 2 + 150 * f - 11)) < 3 && abs(b - (int)(W / 2 + 150 * f + 12)) < 3, t); }
            if (GetEnvironmentVariableA("COD_UW_TEST_POINTER", NULL, 0)) { span(93, W / 2 - 20, W / 2 + 20, &a, &b); sprintf(t, "pointer drawn at %d to %d", a, b); check(k == 1 ? a < 0 : a >= W / 2 && b <= W / 2 + 8 && b > a, t); }
            read_buffer(small, got, 240); if (!zoom) check(near_(got, want, 60), "small camera buffer too"); read_buffer(other, got, 512); check(near_(got, in, 128), "other buffers untouched");
        }
    }
    check(SUCCEEDED(ph) && SUCCEEDED(ID3D11Device_GetDeviceRemovedReason(d)), "device still healthy");
    IDXGIDevice *g = NULL; IUnknown *q = NULL; ID3D11Device_QueryInterface(d, &IID_IDXGIDevice, (void **)&g); HRESULT(WINAPI * wrap)(IDXGIDevice *, IUnknown **) = (void *)GetProcAddress(m, "CreateDirect3D11DeviceFromDXGIDevice"); check(wrap && SUCCEEDED(wrap(g, &q)) && q, "pass-through export works");
    printf("%d failed\n", bad); return bad;
}
