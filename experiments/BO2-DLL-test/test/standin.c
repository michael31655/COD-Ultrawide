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
    L(0x1000000)[0] = w; L(0x1000000)[1] = h; F(0x1000000)[2] = (float)w / h;
    F(0x40DDC5C)[0] = w; F(0x40DDC5C)[1] = h; /* the very end of the game's data */
    L(0x1200000)[0] = 0xA1E0A4; F(0x1200000)[6] = 0.85f; /* a made-up setting */
    pump(3500);
    for (i = 0; i < 12; i++) { F(0x1100000 + i * 120)[0] = w; F(0x1100000 + i * 120)[1] = h; F(0x1100000 + i * 120)[4] = w; F(0x1100000 + i * 120)[5] = h; }
    pump(46000); /* a mission has loaded: twelve HUD records that were not there before */
    for (i = 0; i < 12; i++) L(0x1100000 + i * 120)[0] = L(0x1100000 + i * 120)[1] = L(0x1100000 + i * 120)[4] = L(0x1100000 + i * 120)[5] = 0;
    L(0x1200000)[0] = L(0x1200000)[6] = 0;
    DestroyWindow(window);
}

void WINAPI Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD before, after, r1, r2, d1, text, wait; char *mode = GetCommandLineA();
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--; /* last character: n normal, x nothing may change, t never finishes starting */
    before = *RATIO;
    if (*mode != 'n')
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
    L(0x4F0001)[0] = 0xB26A60; /* one made-up reference, not aligned */
    replace(0x9E7530); text = sum(0x401000, 0x5E6544);
    for (wait = GetTickCount(); *RATIO == 0x3FE38E39 && GetTickCount() - wait < 5000; ) Sleep(0);
    print("      set %lu ms after the last code bytes\r\n", GetTickCount() - wait);
    check(*F(RATIO) == 5120.0f / 1440.0f, "ratio is 32:9");
    Sleep(50);
    VirtualQuery((void *)RATIO, &m, sizeof m);
    check(m.Protect == PAGE_READONLY, "read-only protection is back");
    show(5120, 1440);
    L(0x1000000)[0] = L(0x1000000)[1] = L(0x1000000)[2] = L(0x40DDC5C)[0] = L(0x40DDC5C)[1] = 0;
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
