#include <windows.h>
#define COBJMACROS
#include <initguid.h>
#include <d3d11.h>

#define L(a) ((volatile LONG *)(a))
#define F(a) ((volatile float *)(a))
#define RATIO ((volatile DWORD *)0xB26A60)
int WINAPI ReportFault(void *, DWORD);

static HANDLE out;
static int failures, checks;
static void print(const char *format, ...)
{
    char b[500]; DWORD n; va_list a;
    va_start(a, format); n = wvsprintfA(b, format, a); va_end(a);
    WriteFile(out, b, n, &n, 0);
}
static void check(int ok, const char *what) { checks++; if (!ok) failures++; print("%s  %s\r\n", ok ? "ok  " : "FAIL", what); }
static DWORD sum(DWORD from, DWORD bytes) { DWORD h = 2166136261u, i; for (i = 0; i + 4 <= bytes; i += 4) h = (h ^ *(volatile DWORD *)(from + i)) * 16777619u; return h; }
static void replace(DWORD at) { int i; for (i = 0; i < 4; i++) L(at)[i] ^= 0x5A5A5A5A; }

static int close_to(float a, float b) { float d = a - b; return d < 0.06f && d > -0.06f; }
static void pump(DWORD ms);

#define ROOT 0x03077B18
#define E(n) (ROOT + (n) * 0x148)
#define SETTING 0x02990000
#define HUD 0x01A00000
#define STATE 0x030F6000
static float a, W, H, u;
static void place(DWORD e, float l, float t, float r, float b) { F(e)[5] = l; F(e)[6] = t; F(e)[7] = r; F(e)[8] = b; L(e)[4] = -1; }
static void pixels(DWORD e, float l, float t, float r, float b) { F(e)[68] = l; F(e)[69] = t; F(e)[70] = r; F(e)[71] = b; }
static int is(DWORD e, int at, float l, float t, float r, float b) { return close_to(F(e)[at], l) && close_to(F(e)[at + 1], t) && close_to(F(e)[at + 2], r) && close_to(F(e)[at + 3], b); }
static void hud(DWORD at, float x, float y, int w, int h, int split)
{
    F(at)[0] = x; F(at)[1] = y; F(at)[3] = 1.5f;
    if (split) { L(at)[22] = w; L(at)[23] = h; } else L(at)[22] = w | h << 16;
}
static void clear(DWORD at, DWORD bytes) { DWORD i; for (i = 0; i < bytes; i += 4) L(at + i)[0] = 0; }
#define SCREEN 0x02A00000
static IDXGISwapChain *chain; static ID3D11Device *device; static ID3D11DeviceContext *context;
static HWND shown;
static int make_screen(void)
{
    typedef HRESULT (WINAPI *Create)(void *, int, HMODULE, UINT, const void *, UINT, UINT, const DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **, ID3D11Device **, void *, ID3D11DeviceContext **);
    DXGI_SWAP_CHAIN_DESC d; char *z = (char *)&d; int i;
    HMODULE first = LoadLibraryA("dxgi.dll");
    Create create = (Create)GetProcAddress(LoadLibraryA("d3d11.dll"), "D3D11CreateDeviceAndSwapChain");
    for (i = 0; i < (int)sizeof d; i++) ((volatile char *)z)[i] = 0;
    d.BufferDesc.Width = (UINT)W; d.BufferDesc.Height = (UINT)H; d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 1; d.OutputWindow = shown; d.Windowed = TRUE;
    d.SwapEffect = DXGI_SWAP_EFFECT_SEQUENTIAL;
    return first && create && SUCCEEDED(create(0, GetProcAddress(first, "ReShadeVersion") ? D3D_DRIVER_TYPE_HARDWARE : D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &chain, &device, 0, &context));
}
static void drop_screen(void) { ID3D11DeviceContext_Release(context); ID3D11Device_Release(device); IDXGISwapChain_Release(chain); chain = 0; }
static int frame(void)
{
    static const FLOAT white[4] = { 1, 1, 1, 1 };
    ID3D11Texture2D *back, *copy; ID3D11RenderTargetView *v; D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE m;
    int w = (int)W, h = (int)H, side = (w - h * 16 / 9) / 2, x, y, black = 0, wrong = 0, last_y = 0;
    IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&back);
    ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)back, 0, &v);
    ID3D11DeviceContext_ClearRenderTargetView(context, v, white);
    if (FAILED(IDXGISwapChain_Present(chain, 0, 0))) return -2;
    ID3D11Texture2D_GetDesc(back, &d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Device_CreateTexture2D(device, &d, 0, &copy);
    ID3D11DeviceContext_CopyResource(context, (ID3D11Resource *)copy, (ID3D11Resource *)back);
    ID3D11DeviceContext_Map(context, (ID3D11Resource *)copy, 0, D3D11_MAP_READ, 0, &m);
    for (y = GetProcAddress(GetModuleHandleA("dxgi.dll"), "ReShadeVersion") ? 222 : 0; y < h; y += 37) for (x = 0; x < w; x++)
    {
        DWORD c = *(DWORD *)((BYTE *)m.pData + y * m.RowPitch + x * 4) & 0xFFFFFF; int out_there = x < side || x >= w - side;
        if (c == 0 && out_there) black++; else if (c != 0xFFFFFF || (black && out_there)) { if (!wrong++) print("      first wrong pixel %d, %d: %06lX\r\n", x, y, c); last_y = y; }
    }
    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)copy, 0);
    ID3D11Texture2D_Release(copy); ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(back);
    if (wrong) print("      %d wrong, last row %d, %d black\r\n", wrong, last_y, black);
    return wrong ? -1 : black ? 1 : 0;
}
static int references(void) { ID3D11Device_AddRef(device); return (int)ID3D11Device_Release(device); }

#define IMAGE_CODE 0x00847AC0
#define MATERIAL 0x02B00000
static void picture(DWORD e, DWORD parent) { L(e)[50] = parent; L(e)[56] = IMAGE_CODE; F(e)[18] = F(e)[19] = F(e)[20] = F(e)[21] = 1; }
static void play_more(void)
{
    const float half = 360 * a, side = half - 640; const int wide = a > 1.79f; DWORD before; int n;
    static const char hexagon[32] = "visor_hexagon", other[32] = "menu_mp_background";
    check(make_screen(), "a Direct3D 11 screen was made");
    L(SCREEN)[0] = (LONG)chain; pump(3500);
    check(frame() == 0, "nothing is painted without a movie");
    n = references();
    place(E(1), 0, 0, 0, 0); place(E(2), -640, -360, 640, 360); L(E(2))[50] = E(1); L(E(1))[50] = E(0);
    place(E(3), -1440, -360, 1440, 360); picture(E(3), E(2)); place(E(4), -640, -360, 640, 360); picture(E(4), E(2));
    before = sum(E(1), 4 * 0x148); pump(100);
    check(frame() == wide, wide ? "start screen: only the sides are black" : "start screen: nothing is painted at 16:9");
    check(before == sum(E(1), 4 * 0x148), "start screen: its elements are left alone");
    check(references() == n, "nothing of Direct3D is kept after painting");
    L(E(2))[50] = 0; pump(100);
    check(frame() == 0, "start screen closed: nothing is painted");
    clear(E(1), 4 * 0x148);
    place(E(1), 0, 0, 0, 0); L(E(1))[50] = E(0);
    place(E(2), -660, -20, 660, 159); picture(E(2), E(1)); pixels(E(2), W / 2 - 660 * u, -20 * u, W / 2 + 660 * u, 159 * u);
    place(E(3), -660, -159, 660, 20); picture(E(3), E(1));
    place(E(4), -20, -201, 107, 201); picture(E(4), E(1)); place(E(5), -660, -20, 660, 100); picture(E(5), E(1));
    place(E(6), -640, 0, 640, 0); picture(E(6), E(1)); L(E(6))[0] = MATERIAL; L(MATERIAL)[0] = (LONG)hexagon;
    place(E(7), -640, 0, 640, 0); picture(E(7), E(1)); L(E(7))[0] = MATERIAL + 64; L(MATERIAL + 64)[0] = (LONG)other;
    place(E(8), -640, 0, 640, 0); picture(E(8), E(1)); L(E(8))[0] = MATERIAL + 128; L(MATERIAL + 128)[0] = 0x10;
    before = sum(E(4), 2 * 0x148) ^ sum(E(7), 2 * 0x148); pump(100);
    check(is(E(2), 5, wide ? -half - 20 : -660, -20, wide ? half + 20 : 660, 159) && is(E(3), 5, wide ? -half - 20 : -660, -159, wide ? half + 20 : 660, 20), "visor top and bottom reach the edges");
    check(is(E(2), 68, wide ? -20 * u : W / 2 - 660 * u, -20 * u, wide ? W + 20 * u : W / 2 + 660 * u, 159 * u) && F(E(3))[70] == 0, "visor pixels agree");
    check(close_to(F(E(6))[7], wide ? half : 640), "honeycomb covers the whole screen");
    check(before == (sum(E(4), 2 * 0x148) ^ sum(E(7), 2 * 0x148)), "similar pictures are left alone");
    clear(E(1), 8 * 0x148); clear(MATERIAL, 256);
    place(E(1), 0, 0, 0, 0); L(E(1))[50] = E(0);
    place(E(2), 0, 360 - 202.5f * a, 0, 202.5f * a - 360); picture(E(2), E(1));
    place(E(3), -2 * half, 300, half - 15, 330); L(E(3))[50] = E(1); pixels(E(3), W / 2 - 2 * half * u, 660 * u, W - 15 * u, 690 * u);
    L(SETTING)[0] = 0x2C93A4C; L(SETTING)[1] = 0xB1AD54; L(SETTING)[2] = 0x752B8F54; L(SETTING)[4] = 1; L(SETTING)[6] = 1; pump(1300);
    check(frame() == wide, "movie: only the sides are black");
    check(is(E(3), 5, wide ? -1280 : -2 * half, 300, wide ? 625 : half - 15, 330) && close_to(F(E(3))[70], wide ? W / 2 + 625 * u : W - 15 * u), "skip line sits inside the movie");
    F(E(2))[21] = 0; pump(100);
    check(frame() == 0, "hidden movie: nothing is painted");
    F(E(2))[21] = 1; pump(100);
    drop_screen(); L(SCREEN)[0] = 0; pump(1100); check(make_screen(), "a new screen was made"); L(SCREEN)[0] = (LONG)chain; pump(3500);
    check(frame() == wide, "movie on the new screen: only the sides are black");
    L(SETTING)[6] = 0; pump(100);
    check(frame() == 0, "movie over: nothing is painted");
    clear(E(1), 4 * 0x148);
    place(E(1), 0, 0, 0, 0); L(E(1))[50] = E(0); L(E(1))[53] = E(2);
    place(E(2), 0, 0, 0, 0); L(E(2))[50] = E(1); L(E(2))[56] = IMAGE_CODE; L(E(2))[52] = E(3);
    place(E(3), 0, 0, 0, 0); L(E(3))[50] = E(1); L(E(3))[51] = E(2); L(E(3))[52] = E(4); L(E(3))[56] = 0x00800000;
    place(E(4), 0, 0, 0, 0); L(E(4))[50] = E(1); L(E(4))[51] = E(3); L(E(4))[56] = 0x00810000; pixels(E(4), 0, 0, W, H);
    pump(100); check(is(E(4), 5, 0, 0, 0, 0), "outside the ending nothing like the credits changes");
    before = sum(E(1), 3 * 0x148); L(SETTING)[6] = 1; pump(100);
    check(is(E(4), 5, wide ? side : 0, 0, wide ? -side : 0, 0) && is(E(4), 68, wide ? side * u : 0, 0, wide ? W - side * u : W, H), "credits are 16:9");
    check(before == sum(E(1), 3 * 0x148) && frame() == 0, "the rest of the HUD is left alone");
    pump(4000);
    hud(HUD + 0x100, 0, (480 - (int)(480 * a * 0.5625f)) / 2.0f, 640, (int)(480 * a * 0.5625f), 0); pump(600);
    check(!wide || (L(HUD + 0x100)[22] == ((int)(1137.7778f / a + 0.5f) | 480 << 16) && frame() == 1), "a later movie of the ending is found, sides black");
    clear(HUD, 0x500); pump(100); check(frame() == 0, "credit cards between the movies: nothing is painted");
    L(SETTING)[6] = 0; pump(100); clear(E(1), 4 * 0x148); clear(SETTING, 32);
    L(SCREEN)[0] = 0; pump(100); drop_screen();
}
static void play(void)
{
    const float off = (720 - 720 * a * 0.5625f) / 2, off2 = (720 - 720 * a * 0.56f) / 2, side = (720 * a - 1280) / 2, k = 1024 * 1.5f / 720 / a, k0 = 1024 * 1.5f / 1440;
    const int tall = (int)(480 * a * 0.5625f), wide = a > 1.79f, title = a > 2.01f, narrow = (int)(1137.7778f / a + 0.5f);
    static const float line[5][2] = { { 10, 48 }, { 48, 86 }, { 86, 116 }, { 116, 146 }, { 146, 171 } };
    int i, ok; DWORD e, before;
    L(SETTING)[0] = 0x2C93A4C; L(SETTING)[1] = 0xB1AD54; L(SETTING)[2] = 0x752B8F54; L(SETTING)[4] = 1;
    pump(2200);
    place(E(1), 0, 0, 0, 0); pixels(E(1), 0, 0, W, H);
    place(E(3), -640, -360, 640, 360); place(E(4), 0, off, 0, 0); place(E(5), 0, off, 0, -off + 1); place(E(6), 1, off, 0, -off);
    place(E(2), 0, off, 0, -off);
    for (i = 3; i < 7; i++) L(E(i))[50] = E(1);
    before = sum(E(0), 7 * 0x148);
    L(E(9))[50] = L(E(443))[50] = E(1);
    place(E(9), 0, off, 0, -off); pixels(E(9), 0, off * u, W, H - off * u);
    place(E(443), 0, off2, 0, -off2);
    L(SETTING)[6] = 1; pump(1500);
    check(is(E(9), 5, wide ? side : 0, wide ? 0 : off, wide ? -side : 0, wide ? 0 : -off), wide ? "movie keeps its full height" : "movie left alone at 16:9");
    check(is(E(9), 68, wide ? side * u : 0, wide ? 0 : off * u, wide ? W - side * u : W, wide ? H : H - off * u), "movie pixels agree");
    check((!wide || close_to(F(E(443))[7], -side)) && F(E(443))[70] == 0, "movie without a layout yet");
    check(before == sum(E(0), 7 * 0x148), "similar elements are left alone");
    place(E(9), 0, off, 0, -off); pump(100);
    check(close_to(F(E(9))[5], wide ? side : 0), "movie is put right again after a reset");
    L(SETTING)[6] = 0; clear(E(1), 443 * 0x148); pump(100);
    hud(HUD + 0x000, 0, 0, 640, 480, 0);
    hud(HUD + 0x100, 0, (480 - tall) / 2.0f, 640, tall, 0);
    hud(HUD + 0x200, 0, (480 - tall) / 2.0f, 640, tall, 1);
    hud(HUD + 0x300, 5, (480 - tall) / 2.0f, 640, tall, 0);
    hud(HUD + 0x400, 0, (480 - tall) / 2.0f, 320, tall, 0);
    before = sum(HUD, 0x100) ^ sum(HUD + 0x300, 0x200);
    L(SETTING)[6] = 1; pump(600);
    if (wide)
    {
        check(F(HUD + 0x100)[0] == (640 - narrow) / 2.0f && F(HUD + 0x100)[1] == 0 && L(HUD + 0x100)[22] == (narrow | 480 << 16), "mission movie, size in one number");
        check(F(HUD + 0x200)[0] == (640 - narrow) / 2.0f && F(HUD + 0x200)[1] == 0 && L(HUD + 0x200)[22] == narrow && L(HUD + 0x200)[23] == 480, "mission movie, size in two numbers");
        L(HUD + 0x100)[22] = 640 | tall << 16; pump(100);
        check(L(HUD + 0x100)[22] == (narrow | 480 << 16), "mission movie after the scripts set the size again");
    }
    else check(F(HUD + 0x100)[0] == 0 && L(HUD + 0x100)[22] == (640 | tall << 16), "mission movie left alone at 16:9");
    check(before == (sum(HUD, 0x100) ^ sum(HUD + 0x300, 0x200)), "similar HUD parts are left alone");
    L(SETTING)[6] = 0; clear(HUD, 0x500); pump(100);
    for (i = 0; i < 5; i++)
    {
        float y0 = line[i][0], y1 = line[i][1], w = a < 2 ? 512 * a : 1024, kx = a < 2 ? k0 : k;
        e = E(20 + i); place(e, 25, y0 - 10, 25 + w, y1 - 10); pixels(e, 25 * u, H - 250 * u + (y0 - 10) * u, (25 + w) * u, H - 250 * u + (y1 - 10) * u);
        F(e)[30] = 10 * kx; F(e)[31] = y0 * kx; F(e)[32] = 90 * kx; F(e)[33] = y1 * kx;
        F(e)[42] = 1.5f; F(e)[43] = y0; F(e)[44] = 1; F(e)[45] = y1;
        if (i == 1) { DWORD n; for (n = 0; n < 48; n++) L(STATE)[n] = L(e)[n]; L(e)[58] = STATE; L(e)[59] = STATE + 0x200; clear(STATE + 0x200, 0x100); L(e)[57] = 7; }
    }
    place(E(30), 25, 40, 25 + 1024, 70);
    before = sum(E(30), 0x148); pump(600);
    for (i = 0, ok = 1; i < 5; i++)
    {
        float y0 = line[i][0], y1 = line[i][1], right = title ? 25 + 480 * a : 25 + 512 * a;
        e = E(20 + i);
        if (!close_to(F(e)[7], right) || !close_to(F(e)[70], right * u) || !close_to(F(e)[31], y0 * k0) || !close_to(F(e)[33], y1 * k0)) ok = 0;
        if (!close_to(F(e)[30], 10 * (title ? k : k0)) || F(e)[42] != 1.5f || F(e)[43] != y0 || F(e)[45] != y1 || !close_to(F(e)[6], y0 - 10)) ok = 0;
    }
    check(ok, title ? "all five title lines are corrected" : "title left alone at 16:9");
    check(before == sum(E(30), 0x148), "an element of the same width is left alone");
    check(close_to(F(STATE)[31], 48 * k0) && close_to(F(STATE)[33], 86 * k0) && close_to(F(STATE)[7], title ? 25 + 480 * a : 25 + 512 * a), "the saved state of a moving title line agrees");
    check(sum(STATE + 0x200, 0x100) == sum(0x1900000, 0x100), "an empty saved state is left alone");
    clear(STATE, 0x100);
    clear(E(20), 11 * 0x148);
    L(E(40))[4] = 4; L(E(40))[52] = E(41); F(E(41))[6] = -250; L(E(41))[53] = E(42); F(E(42))[5] = 33; pump(2200);
    clear(E(40), 3 * 0x148);
    L(E(50))[50] = E(0); F(E(50))[6] = -99; L(SETTING)[6] = 1; pump(4500); L(SETTING)[6] = 0; pump(100);
    clear(E(50), 0x148); clear(SETTING, 32); clear(E(0), 0x148);
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { return DefWindowProcA(w, m, a, b); }
static void pump(DWORD ms)
{
    DWORD start = GetTickCount(); MSG m;
    while (GetTickCount() - start < ms) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(10); }
}
static void show(int w, int h)
{
    WNDCLASSA c; HWND window; char *z = (char *)&c; int i;
    for (i = 0; i < (int)sizeof c; i++) z[i] = 0;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "bo2-standin";
    RegisterClassA(&c);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    shown = window;
    pump(3500);
    play();
    play_more();
    DestroyWindow(window);
}

void WINAPI Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD before, after, r1, r2, d1, text, wait = 0; char *mode = GetCommandLineA();
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    before = *RATIO;
    if (*mode == 'x' || *mode == 't')
    {
        Sleep(100);
        if (*mode == 'x') { replace(0x401000); replace(0x6F4000); replace(0x9E7530); Sleep(1500); }
        else Sleep(122000);
        check(*RATIO == before, "ratio left alone");
        if (*mode == 't') { replace(0x401000); replace(0x6F4000); replace(0x9E7530); Sleep(500); check(*RATIO == before, "still left alone after the two minutes"); }
        print("%d checks, %d failed\r\n", checks, failures);
        ExitProcess(failures);
    }
    r1 = sum(0x9EF000, 0xB26A60 - 0x9EF000); r2 = sum(0xB26A64, 0xB31F8C - 0xB26A64); d1 = sum(0xB32000, 0x35ABC64);
    Sleep(300);
    check(*RATIO == 0x3FE38E39, "nothing written while the code is still packed");
    replace(0x401000); Sleep(200);
    check(*RATIO == 0x3FE38E39, "nothing written after the first code bytes only");
    replace(0x6F4000); Sleep(200);
    check(*RATIO == 0x3FE38E39, "nothing written until the last code bytes are in place");
    a = *mode == 'n' ? 5120.0f / 1440 : *mode == 'u' ? 3440.0f / 1440 : 16.0f / 9; H = *mode == 'n' ? 1440 : *mode == 'u' ? 1440 : 1080; W = H * a; u = H / 720;
    W = (float)(int)(W + 0.5f);
    replace(0x9E7530); text = sum(0x401000, 0x5E6544);
    if (*mode == 's') Sleep(300);
    else for (wait = GetTickCount(); *RATIO == 0x3FE38E39 && GetTickCount() - wait < 5000; ) Sleep(0);
    if (*mode != 's') print("      set %lu ms after the last code bytes\r\n", GetTickCount() - wait);
    check(*F(RATIO) == a, "ratio is the selected one");
    Sleep(50);
    VirtualQuery((void *)RATIO, &m, sizeof m);
    check(m.Protect == PAGE_READONLY, "read-only protection is back");
    show((int)W, (int)H);
    {
        char path[MAX_PATH + 16]; UINT n = GetSystemDirectoryA(path, MAX_PATH);
        lstrcpyA(path + n, "\\faultrep.dll");
        check(!GetModuleHandleA(path), "the Windows copy is not loaded before it is needed");
        ReportFault(0, 99);
        check(GetModuleHandleA(path) != 0 && GetModuleHandleA(path) != GetModuleHandleA("faultrep.dll"), "ReportFault reaches the Windows copy and returns");
        check(GetProcAddress(GetModuleHandleA("faultrep.dll"), "ReportCoreHang") != 0, "ReportCoreHang is available");
    }
    __asm__ volatile ("movl %%esp,%0" : "=r"(before));
    ReportFault(0, 99);
    __asm__ volatile ("movl %%esp,%0" : "=r"(after));
    check(before == after, "stack is balanced after the call");
    check(text == sum(0x401000, 0x5E6544), "code bytes in memory are unchanged");
    check(r1 == sum(0x9EF000, 0xB26A60 - 0x9EF000) && r2 == sum(0xB26A64, 0xB31F8C - 0xB26A64), "read-only data differs only in the ratio");
    check(d1 == sum(0xB32000, 0x35ABC64), "the game's writable data is unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
