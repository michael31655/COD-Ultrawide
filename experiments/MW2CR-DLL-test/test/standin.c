/* SYNTHETIC test program for the MW2 Campaign Remastered mod DLL. make-standin.py builds it with made-up data. No game
   code or data is included. The test plays the part of the game's own startup by replacing the
   "encrypted" code, and checks what the DLL does before and after. That code is never run.
   The last letter on the command line is the case. See run.ps1. */
#include <windows.h>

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

void Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD r, text, data, wait, before, i; char *mode = GetCommandLineA(); int change;
    BASE = (ULONG_PTR)GetModuleHandleA(0);
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    if (*mode == 's') { Sleep(15000); ExitProcess(0); } /* only has to be running, for installer.ps1 */
    change = *mode == 'n' || *mode == 'l' || *mode == 'h' || *mode == 'a' || *mode == 'b';
    print("      SYNTHETIC stand-in, loaded at 0x%08lX%08lX\r\n", (DWORD)(BASE >> 32), (DWORD)BASE);
    r = sum(RDATA, RDATA_SIZE); data = sum(DATA, DATA_SIZE); before = D(TARGET);
    Sleep(200);
    unpack(*mode == 'h' ? 10 : *mode == 't' ? 8 : 12, *mode);
    text = sum(CODE, CODE_SIZE);
    if (!change)
    {
        Sleep(*mode == 't' || *mode == 'u' ? 123000 : 4000);
        check(D(TARGET) == before, "the value is left alone");
    }
    else
    {
        for (wait = GetTickCount(); D(TARGET) == LIMIT && GetTickCount() - wait < 8000; ) Sleep(1);
        print("      set %lu ms after unpacking\r\n", GetTickCount() - wait);
        check(F(TARGET) == 5120.0f / 1440.0f, "ratio is 32:9");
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
