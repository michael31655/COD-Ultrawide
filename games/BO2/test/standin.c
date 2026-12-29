/* Test program for the BO2 mod DLL. make-standin.py places this code in a scratch copy of the
   game's memory layout, in place of the icons, with its own entry point and imports. None of
   the game's code runs. The test plays the part of Steam's startup by replacing the stored code
   bytes, and checks what the DLL does before and after. */
#include <windows.h>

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

/* Plays the part of the game's scripts: a movie, a mission movie and a mission title, each next
   to things that look similar and must be left alone. Values follow the scripts' own formulas. */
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
static void play(void)
{
    const float off = (720 - 720 * a * 0.5625f) / 2, off2 = (720 - 720 * a * 0.56f) / 2, side = (720 * a - 1280) / 2, k = 1024 * 1.5f / 720 / a, k0 = 1024 * 1.5f / 1440;
    const int tall = (int)(480 * a * 0.5625f), wide = a > 1.79f, title = a > 2.01f, narrow = (int)(1137.7778f / a + 0.5f);
    static const float line[5][2] = { { 10, 48 }, { 48, 86 }, { 86, 116 }, { 116, 146 }, { 146, 171 } };
    int i, ok; DWORD e, before;
    L(SETTING)[0] = 0x2C93A4C; L(SETTING)[1] = 0xB1AD54; L(SETTING)[2] = 0x752B8F54; L(SETTING)[4] = 1;
    pump(2200);
    /* a loading movie */
    place(E(1), 0, 0, 0, 0); pixels(E(1), 0, 0, W, H);               /* its menu */
    place(E(3), -640, -360, 640, 360); place(E(4), 0, off, 0, 0); place(E(5), 0, off, 0, -off + 1); place(E(6), 1, off, 0, -off);
    place(E(2), 0, off, 0, -off);                                    /* a closed movie: no parent */
    for (i = 3; i < 7; i++) L(E(i))[50] = E(1);
    before = sum(E(0), 7 * 0x148);
    L(E(9))[50] = L(E(443))[50] = E(1);
    place(E(9), 0, off, 0, -off); pixels(E(9), 0, off * u, W, H - off * u);
    place(E(443), 0, off2, 0, -off2);                                  /* not laid out yet */
    L(SETTING)[6] = 1; pump(1500);
    check(is(E(9), 5, wide ? side : 0, wide ? 0 : off, wide ? -side : 0, wide ? 0 : -off), wide ? "movie keeps its full height" : "movie left alone at 16:9");
    check(is(E(9), 68, wide ? side * u : 0, wide ? 0 : off * u, wide ? W - side * u : W, wide ? H : H - off * u), "movie pixels agree");
    check((!wide || close_to(F(E(443))[7], -side)) && F(E(443))[70] == 0, "movie without a layout yet");
    check(before == sum(E(0), 7 * 0x148), "similar elements are left alone");
    place(E(9), 0, off, 0, -off); pump(100);
    check(close_to(F(E(9))[5], wide ? side : 0), "movie is put right again after a reset");
    L(SETTING)[6] = 0; clear(E(1), 443 * 0x148); pump(100);
    /* movies inside a mission, with both ways to store a size */
    hud(HUD + 0x000, 0, 0, 640, 480, 0);                             /* black background */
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
    /* the mission title */
    for (i = 0; i < 5; i++)
    {
        float y0 = line[i][0], y1 = line[i][1], w = a < 2 ? 512 * a : 1024, kx = a < 2 ? k0 : k;
        e = E(20 + i); place(e, 25, y0 - 10, 25 + w, y1 - 10); pixels(e, 25 * u, H - 250 * u + (y0 - 10) * u, (25 + w) * u, H - 250 * u + (y1 - 10) * u);
        F(e)[30] = 10 * kx; F(e)[31] = y0 * kx; F(e)[32] = 90 * kx; F(e)[33] = y1 * kx;
        F(e)[42] = 1.5f; F(e)[43] = y0; F(e)[44] = 1; F(e)[45] = y1;
        if (i == 1) { DWORD n; for (n = 0; n < 48; n++) L(STATE)[n] = L(e)[n]; L(e)[58] = STATE; L(e)[59] = STATE + 0x200; clear(STATE + 0x200, 0x100); L(e)[57] = 7; }
    }
    place(E(30), 25, 40, 25 + 1024, 70);                             /* same width, but not a title */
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
    /* a title and a movie that look different from what is expected: only the log says so */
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
static void show(int w, int h) /* far outside every screen, so nobody sees it */
{
    WNDCLASSA c; HWND window; char *z = (char *)&c; int i;
    for (i = 0; i < (int)sizeof c; i++) z[i] = 0;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "bo2-standin";
    RegisterClassA(&c);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    pump(3500);
    play();
    DestroyWindow(window);
}

void WINAPI Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD before, after, r1, r2, d1, text, wait = 0; char *mode = GetCommandLineA();
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--; /* last character: n 32:9, u 21:9, s 16:9, x nothing may change, t never finishes starting */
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
