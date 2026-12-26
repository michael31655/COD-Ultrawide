/* SYNTHETIC test program for the MW2 Campaign Remastered mod DLL. make-standin.py builds it with made-up data. No game
   code or data is included. The test plays the part of the game's own startup by replacing the
   "encrypted" code, and checks what the DLL does before and after. That code is never run.
   The last letter on the command line is the case. See run.ps1. */
#define COBJMACROS
#include <windows.h>
#include <d3d11.h>

static ULONG_PTR BASE; /* Windows picks the address */
/* Same layout as make-standin.py */
#define CODE (BASE + 0x1000)
#define CODE_SIZE 0x200000
#define RDATA (BASE + 0x201000)
#define RDATA_SIZE 0x120000
#define DATA (BASE + 0x321000)
#define DATA_SIZE 0x1000000
#define D(a) (*(volatile DWORD *)(a))
#define F(a) (*(volatile float *)(a))
#define LIMIT 0x4017B426u /* 64:27 */
#define STOCK 0x3FE38E39u /* 16:9 */
#define TARGET (RDATA + 0x51230)
#define OTHER (RDATA + 0x11FFFC) /* the very last value. run.ps1 puts 64:27 here in cases d and w */
#define DECOY1 (RDATA + 0x11994)
#define DECOY2 (RDATA + 0x9FFFC)
typedef void *P;
void WINAPI HidD_GetHidGuid(GUID *);
BOOLEAN WINAPI HidD_GetAttributes(HANDLE, P);
LONG WINAPI HidP_GetCaps(P, P);

int _fltused;
static HANDLE out;
static int failures, checks;
static void print(const char *format, ...)
{
    char b[500]; DWORD n; va_list a;
    va_start(a, format); n = wvsprintfA(b, format, a); va_end(a);
    WriteFile(out, b, n, &n, 0);
}
static void check(int ok, const char *what) { checks++; if (!ok) failures++; print("%s  %s\r\n", ok ? "ok  " : "FAIL", what); }
static DWORD sum(ULONG_PTR from, DWORD bytes) { DWORD h = 2166136261u, i; for (i = 0; i + 4 <= bytes; i += 4) h = (h ^ D(from + i)) * 16777619u; return h; }

/* Redirects one Windows function for the mod DLL alone. Returns how many places were changed. */
static int redirect(const char *name, P mine)
{
    BYTE *b = (BYTE *)GetModuleHandleA("hid.dll"); ULONG_PTR *p = (ULONG_PTR *)b, real = (ULONG_PTR)GetProcAddress(GetModuleHandleA("user32.dll"), name);
    DWORD size = *(DWORD *)(b + *(DWORD *)(b + 60) + 80), i, old; int n = 0; MEMORY_BASIC_INFORMATION m;
    for (i = 0; i < size / 8; i++)
    {
        if (!(i & 511) && (!VirtualQuery(p + i, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))) { i += 511; continue; }
        if (p[i] == real) { VirtualProtect(p + i, 8, PAGE_READWRITE, &old); p[i] = (ULONG_PTR)mine; VirtualProtect(p + i, 8, old, &old); n++; }
    }
    return n;
}
/* Key presses for the mod alone. No key is really pressed. */
static volatile LONG f9, f10; static HWND front; static volatile LONG behind;
static SHORT WINAPI keys(int k) { volatile LONG *p = k == VK_F9 ? &f9 : k == VK_F10 ? &f10 : 0; return p && InterlockedExchange(p, 0) ? 1 : 0; }
static HWND WINAPI in_front(void) { return behind ? GetDesktopWindow() : front; }
static void press(void) { DWORD t = GetTickCount(); f9 = 1; while (f9 && GetTickCount() - t < 9000) Sleep(5); Sleep(100); }

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { return DefWindowProcA(w, m, a, b); }
static void pump(DWORD ms)
{
    DWORD start = GetTickCount(); MSG m;
    while (GetTickCount() - start < ms) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(10); }
}
static void show(int w, int h) /* far outside every screen, so nobody sees it */
{
    WNDCLASSA c; HWND window; char *z = (char *)&c; int i; ULONG_PTR v = DATA + 0x1000, hud = DATA + 0xF00000;
    for (i = 0; i < (int)sizeof c; i++) z[i] = 0;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "mw2cr-standin";
    RegisterClassA(&c);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    D(v) = w; D(v + 4) = h; F(v + 24) = (float)w / h; F(v + 0x100) = 1280; F(v + 0x104) = 720; F(v + 0x200) = 64.0f / 27.0f;
    D(v + 0x300) = h * 64 / 27; D(v + 0x304) = h; F(v + 0x400) = h * 64 / 27; F(v + 0x404) = h; /* a picture with side bars */
    F(hud) = 6; F(hud + 4) = 3; F(hud + 32) = w; F(hud + 36) = h;
    pump(25000); /* the DLL looks a second time after 20 seconds */
    DestroyWindow(window);
}

static void refer(DWORD at, ULONG_PTR target, DWORD after) { D(CODE + at) = (DWORD)(target - (CODE + at + 4 + after)); }

/* Replaces the stored code piece by piece, as an unpacker would. */
static void unpack(int pieces, char mode)
{
    DWORD old, i, k, piece = CODE_SIZE / 12 & ~4095; ULONG_PTR p;
    for (k = 0; k < (DWORD)pieces; k++)
    {
        p = CODE + k * piece;
        VirtualProtect((P)p, piece, PAGE_READWRITE, &old);
        for (i = 0; i < piece; i += 4) D(p + i) = (DWORD)(p + i - BASE) * 2654435761u ^ 0x55;
        /* Code that reads the values: the second one crosses the edge of a 64 KB block and is followed by one more byte. */
        if (k == 6 && mode != 'u' && mode != 'l') { refer(0x100001, TARGET, 0); refer(0x10FFFE, TARGET, 1); }
        if (k == 6) { refer(0x101001, DECOY1, 0); refer(0x102001, DECOY2, 0); refer(0x103001, OTHER, 0); }
        if (k == 11 && mode == 'l') refer(0x1F0001, TARGET, 0);
        VirtualProtect((P)p, piece, old, &old);
        if (k + 1 < (DWORD)pieces)
        {
            Sleep(mode == 'l' && k > 7 ? 700 : 20);
            if (k < 8 || mode == 'l') check(D(TARGET) == (mode == 'z' || mode == 'w' ? 0 : LIMIT), "nothing written while code is still being unpacked");
        }
    }
}

/* Cases g and k: what the game does with DXGI, on Windows' software renderer. The window is far outside every screen. */
static const GUID factory_id = {0x7b7166ec, 0x21c7, 0x44ae, {0xb2, 0x1a, 0xc9, 0xae, 0x32, 0x1a, 0xe3, 0x69}};
static const GUID texture_id = {0x6f15aaf2, 0xd208, 0x4e89, {0x9a, 0xb4, 0x48, 0x95, 0x35, 0xd3, 0x4f, 0x9c}};
static DXGI_MODE_DESC modes[4096], windows[4096];
static DWORD *paint;
static void frames(IDXGISwapChain *s, ID3D11DeviceContext *c, int w, int h, int left, int right, int seconds)
{
    int x, y, i; ID3D11Texture2D *b; DWORD *p = paint;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) *p++ = x < left || x >= w - right ? 0xFF000000u : 0xFF2040C0u; /* red C0, green 40, blue 20 */
    for (i = 0; i < seconds * 10; i++)
    {
        IDXGISwapChain_GetBuffer(s, 0, &texture_id, (P *)&b);
        ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)b, 0, 0, paint, w * 4, 0);
        ID3D11Texture2D_Release(b);
        if (IDXGISwapChain_Present(s, 0, 0) < 0) { check(0, "present"); return; }
        pump(100);
    }
}
/* Stands in for a desktop size that Windows leaves out of its list, here 7680 x 2160. Only the mod's own call is redirected. */
static BOOL WINAPI other_desktop(const WCHAR *n, DWORD m, DWORD *d) { d[43] = 7680; d[44] = 2160; d[46] = 120; return 1; }
static void graphics(int changing)
{
    IDXGIFactory *f; IDXGIAdapter *a; IDXGIOutput *o; ID3D11Device *d; ID3D11DeviceContext *c; IDXGISwapChain *s; DXGI_SWAP_CHAIN_DESC q; DXGI_OUTPUT_DESC od;
    DEVMODEA now; UINT n = 0, m, i, k, found = 0, sizes = 0, twins = 0, order = 0, w = 5120, h = 1440, lw = 0, lh = 0; HRESULT r; char *z; WNDCLASSA wc; HWND window; ULONG refs;
    int left = (w - h * 64 / 27) / 2, right = w - h * 64 / 27 - left;
    for (z = (char *)&now, i = 0; i < sizeof now; i++) z[i] = 0;
    now.dmSize = sizeof now; EnumDisplaySettingsA(0, ENUM_CURRENT_SETTINGS, &now);
    if (changing) check(GetSystemMetrics(0) == (int)now.dmPelsWidth, "the program sees the real screen width");
    check(CreateDXGIFactory(&factory_id, (P *)&f) >= 0, "factory");
    check(IDXGIFactory_EnumAdapters(f, 0, &a) >= 0 && IDXGIAdapter_EnumOutputs(a, 0, &o) >= 0, "output");
    check(IDXGIOutput_GetDesc(o, &od) >= 0, "output description");
    r = IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &n, 0);
    check(r >= 0 && n > 0 && n < 4096, "length of the resolution list");
    m = n; r = IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &m, modes);
    check(r >= 0 && m == n, "the list has the length that was announced");
    for (i = 0; i < n; i++)
    {
        if (modes[i].Width == now.dmPelsWidth && modes[i].Height == now.dmPelsHeight) found = i + 1;
        if (modes[i].Width != lw || modes[i].Height != lh) { sizes++; if (modes[i].Width < lw || (modes[i].Width == lw && modes[i].Height < lh)) order++; lw = modes[i].Width; lh = modes[i].Height; }
        for (k = 0; k < i; k++) if (modes[k].Width == modes[i].Width && modes[k].Height == modes[i].Height && modes[k].RefreshRate.Numerator * modes[i].RefreshRate.Denominator == modes[i].RefreshRate.Numerator * modes[k].RefreshRate.Denominator) twins++;
    }
    print("      %lu modes in %lu sizes, desktop size at %lu\r\n", n, sizes, found);
    if (changing)
    {
        check(found && sizes <= 16 && n <= 128 && !twins && !order, "short list, in order, with the desktop size");
        m = 1; r = IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &m, modes);
        check(n == 1 || r == (HRESULT)0x887A0003, "too little room gives Windows' own error");
        r = IDXGIOutput_FindClosestMatchingMode(o, &modes[0], &windows[0], 0); check(r >= 0, "Windows accepts a mode from the list");
    }
    if (changing)
    {
        check(redirect("EnumDisplaySettingsW", other_desktop) == 1, "another desktop size is put in place");
        n = 0; IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R10G10B10A2_UNORM, 0, &n, 0);
        m = n; r = IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R10G10B10A2_UNORM, 0, &m, modes);
        check(r >= 0 && n > 1 && m == n && modes[n - 1].Width == 7680 && modes[n - 1].Height == 2160 && modes[n - 1].RefreshRate.Numerator == 120 && modes[n - 1].RefreshRate.Denominator == 1
            && modes[n - 1].Format == DXGI_FORMAT_R10G10B10A2_UNORM && modes[n - 2].Width < 7680, "a desktop size that Windows leaves out is added at its place");
    }
    else check(sizes > 16 || twins || n < 17, "Windows' own list is passed on");
    check(IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 0, 0) < 0, "a missing count is refused");
    IDXGIOutput_Release(o); IDXGIAdapter_Release(a);

    for (z = (char *)&wc, i = 0; i < sizeof wc; i++) z[i] = 0;
    wc.lpfnWndProc = proc; wc.hInstance = GetModuleHandleA(0); wc.lpszClassName = "mw2cr-graphics"; RegisterClassA(&wc);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, wc.hInstance, 0);
    paint = VirtualAlloc(0, w * h * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    check(D3D11CreateDevice(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, 0, &c) >= 0, "device");
    for (z = (char *)&q, i = 0; i < sizeof q; i++) z[i] = 0;
    q.BufferDesc.Width = w; q.BufferDesc.Height = h; q.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; q.SampleDesc.Count = 1; q.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    q.BufferCount = 1; q.OutputWindow = window; q.Windowed = TRUE;
    r = IDXGIFactory_CreateSwapChain(f, (IUnknown *)d, &q, &s); check(r >= 0, "picture buffer");
    if (r < 0) return;
    frames(s, c, w, h, 0, 0, 1); frames(s, c, w, h, left, right, 34); frames(s, c, w, h, 0, 0, 30);
    check(IDXGISwapChain_ResizeBuffers(s, 1, 2560, 1440, DXGI_FORMAT_R8G8B8A8_UNORM, 0) >= 0, "nothing of ours holds on to the picture buffer");
    f10 = 1; frames(s, c, 2560, 1440, 0, 0, 18);
    refs = IDXGISwapChain_Release(s); check(refs == 0, "the picture buffer is let go"); IDXGIFactory_Release(f);
    DestroyWindow(window);
}

void Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD r, text, data, wait, before, i; char *mode = GetCommandLineA(); int change;
    BASE = (ULONG_PTR)GetModuleHandleA(0);
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    if (*mode == 's') { Sleep(15000); ExitProcess(0); } /* only has to be running, for installer.ps1 */
    change = *mode == 'n' || *mode == 'l' || *mode == 'h' || *mode == 'a' || *mode == 'b' || *mode == 'g';
    print("      SYNTHETIC stand-in, loaded at 0x%08lX%08lX\r\n", (DWORD)(BASE >> 32), (DWORD)BASE);
    r = sum(RDATA, RDATA_SIZE); data = sum(DATA, DATA_SIZE); before = D(TARGET);
    { /* a hidden window of this program that counts as the one in front */
        int a, b; front = CreateWindowExA(WS_EX_NOACTIVATE, "Static", "", WS_POPUP, 0, 0, 1, 1, 0, 0, GetModuleHandleA(0), 0);
        a = redirect("GetForegroundWindow", in_front); b = redirect("GetAsyncKeyState", keys);
        if (change) check(a == 1 && b == 1, "key presses can be simulated for the mod alone");
    }
    Sleep(200);
    unpack(*mode == 'h' ? 10 : *mode == 't' ? 8 : 12, *mode);
    text = sum(CODE, CODE_SIZE);
    if (!change)
    {
        f9 = 1;
        Sleep(*mode == 't' || *mode == 'u' ? 123000 : 5000);
        check(D(TARGET) == before, "the value is left alone, also with F9");
    }
    else
    {
        for (wait = GetTickCount(); D(TARGET) == LIMIT && GetTickCount() - wait < 3000; ) Sleep(1);
        check(D(TARGET) == LIMIT && r == sum(RDATA, RDATA_SIZE), "nothing is changed without F9");
        behind = 1; press(); check(D(TARGET) == LIMIT, "F9 in another program does nothing"); behind = 0;
        press(); check(F(TARGET) == 5120.0f / 1440.0f, "F9 sets 32:9");
        press(); check(D(TARGET) == LIMIT && r == sum(RDATA, RDATA_SIZE), "F9 again puts everything back");
        press(); check(F(TARGET) == 5120.0f / 1440.0f, "ratio is 32:9");
        Sleep(50);
        VirtualProtect((P)TARGET, 4, PAGE_READWRITE, &i); D(TARGET) = before; VirtualProtect((P)TARGET, 4, i, &i);
        check(r == sum(RDATA, RDATA_SIZE), "read-only data differed only in the ratio");
        VirtualProtect((P)TARGET, 4, PAGE_READWRITE, &i); F(TARGET) = 5120.0f / 1440.0f; VirtualProtect((P)TARGET, 4, i, &i);
        r = sum(RDATA, RDATA_SIZE);
    }
    VirtualQuery((P)TARGET, &m, sizeof m);
    check(m.Protect == PAGE_READONLY, "read-only data is still read-only");
    check(data == sum(DATA, DATA_SIZE), "working data is unchanged");
    if (*mode == 'n' || *mode == 'c') show(5120, 1440);
    if (*mode == 'a') show(3840, 1080);
    if (*mode == 'g' || *mode == 'k') graphics(*mode == 'g');
    if (*mode == 'b') show(7680, 2160);
    {
        char path[MAX_PATH + 16]; UINT n = GetSystemDirectoryA(path, MAX_PATH);
        GUID g = {0}; DWORD blank[64] = {0}, missing; HMODULE ours = GetModuleHandleA("hid.dll"), real;
        static const char names[] = NAMES; const char *name; /* every name Windows exports, from run.ps1 */
        lstrcpyA(path + n, "\\hid.dll");
        check(!GetModuleHandleA(path), "the Windows copy is not loaded before it is needed");
        HidD_GetHidGuid(&g);
        real = GetModuleHandleA(path);
        check(real != 0 && real != ours, "the call reaches the Windows copy");
        check(g.Data1 == 0x4D1E55B2 && g.Data2 == 0xF16F && g.Data3 == 0x11CF && g.Data4[7] == 0x30, "and returns the right device class");
        check(!HidD_GetAttributes(INVALID_HANDLE_VALUE, blank), "an invalid device is refused by Windows itself");
        check(HidP_GetCaps(blank, blank + 32) == (LONG)0xC0110001, "invalid device data too");
        for (i = 0, missing = 0, name = names; *name; i++) { if (!GetProcAddress(ours, name) || !GetProcAddress(real, name)) missing++; while (*name++) ; }
        print("      %lu Windows functions, %lu missing\r\n", i, missing);
        check(i > 40 && !missing, "every Windows function is passed on");
    }
    check(D(DECOY1) == STOCK && D(DECOY2) == STOCK, "both 16:9 values are unchanged");
    check(r == sum(RDATA, RDATA_SIZE), "read-only data stayed the same to the end");
    check(text == sum(CODE, CODE_SIZE), "code bytes in memory are unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
