/* Test program for the BO3 mod DLL. make-standin.py places it in a program with the game's memory
   layout. None of the game's code is included or run. The test plays the part of the game's own
   startup by replacing the stored read-only data, and checks what the DLL does before and after. */
#include <windows.h>

static unsigned long long BASE; /* Windows picks the address, as it does for the game */
#define CODE (BASE + 0x1000)
#define CODE_SIZE 0x2EFC600
#define RDATA (BASE + 0x2F08000)
#define RDATA_SIZE 0x349E00
#define DATA (BASE + 0x3252000)
#define DATA_SIZE 0x175D6360
#define D(a) (*(volatile DWORD *)(a))
#define F(a) (*(volatile float *)(a))
#define STOCK 0x3FE38E39u
#define A (RDATA + 0x51230)
#define B (RDATA + 0x1A0104)
#define C (RDATA + 0x349DFC) /* the very last value */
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
    WNDCLASSA c; HWND window; char *z = (char *)&c; int i; ULONG_PTR v = DATA + 0x1000, hud = DATA + 0x17000000;
    for (i = 0; i < (int)sizeof c; i++) z[i] = 0;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "bo3-standin";
    RegisterClassA(&c);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    D(v) = w; D(v + 4) = h; F(v + 24) = (float)w / h; F(v + 0x100) = 1280; F(v + 0x104) = 720;
    F(hud) = 6; F(hud + 4) = 3; F(hud + 32) = w; F(hud + 36) = h;
    pump(5000);
    DestroyWindow(window);
}

/* Replaces the stored data piece by piece, as an unpacker would. */
static void unpack(int pieces, char mode)
{
    DWORD old, i, k, piece = RDATA_SIZE / 12; ULONG_PTR p;
    for (k = 0; k < (DWORD)pieces; k++)
    {
        p = RDATA + k * piece;
        VirtualProtect((P)p, piece, PAGE_READWRITE, &old);
        for (i = 0; i < piece; i += 4) D(p + i) = (p + i) * 2654435761u ^ 0x55;
        if (mode != 'z' && A >= p && A < p + piece) D(A) = STOCK;
        if ((mode == 'm' || mode == 'k') && B >= p && B < p + piece) D(B) = STOCK;
        if ((mode == 'm' || mode == 'k') && C >= p && C < p + piece) D(C) = STOCK;
        VirtualProtect((P)p, piece, old, &old);
        if (k + 1 < (DWORD)pieces) { Sleep(20); check(D(A) == STOCK || A >= p + piece || mode == 'z', "nothing written while data is still being unpacked"); }
    }
}
static void refer(DWORD at, ULONG_PTR target) { D(CODE + at) = (DWORD)(target - (CODE + at + 4)); }

void Start(void)
{
    MEMORY_BASIC_INFORMATION m; DWORD r, text, wait, i; char *mode = GetCommandLineA(); ULONG_PTR target;
    BASE = (ULONG_PTR)GetModuleHandleA(0); target = A;
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    print("      loaded at 0x%08lX%08lX\r\n", (DWORD)(BASE >> 32), (DWORD)BASE);
    Sleep(200);
    refer(0x4F0001, A); refer(0x1000003, A);
    if (*mode == 'm') { D(CODE + 0x4F0001) = D(CODE + 0x1000003) = 0; refer(0x2EFB001, B); target = B; }
    if (*mode == 'k') refer(0x2EFB001, B);
    text = sum(CODE, CODE_SIZE);
    unpack(*mode == 'h' ? 10 : *mode == 't' ? 8 : 12, *mode);
    r = sum(RDATA, RDATA_SIZE);
    if (*mode == 'k' || *mode == 'z' || *mode == 'x' || *mode == 't' || *mode == 'c')
    {
        Sleep(*mode == 't' ? 123000 : 3000);
        check(r == sum(RDATA, RDATA_SIZE), "read-only data left alone");
    }
    else
    {
        for (wait = GetTickCount(); D(target) == STOCK && GetTickCount() - wait < 5000; ) Sleep(0);
        print("      set %lu ms after unpacking\r\n", GetTickCount() - wait);
        check(F(target) == 5120.0f / 1440.0f, "ratio is 32:9");
        if (*mode == 'm') check(D(A) == STOCK && D(C) == STOCK, "copies the code does not read are left alone");
        Sleep(50);
        VirtualQuery((P)target, &m, sizeof m);
        check(m.Protect == PAGE_READONLY, "read-only protection is back");
        VirtualProtect((P)target, 4, PAGE_READWRITE, &i); D(target) = STOCK; VirtualProtect((P)target, 4, i, &i);
        check(r == sum(RDATA, RDATA_SIZE), "read-only data differed only in the ratio");
        VirtualProtect((P)target, 4, PAGE_READWRITE, &i); F(target) = 5120.0f / 1440.0f; VirtualProtect((P)target, 4, i, &i);
    }
    if (*mode == 'n') show(5120, 1440);
    {
        char path[MAX_PATH + 16]; UINT n = GetSystemDirectoryA(path, MAX_PATH);
        GUID g = {0}; DWORD blank[64] = {0}; HMODULE ours = GetModuleHandleA("hid.dll"), real;
        static const char names[] = NAMES; const char *name; /* every name Windows exports, from run.ps1 */
        lstrcpyA(path + n, "\\hid.dll");
        check(!GetModuleHandleA(path), "the Windows copy is not loaded before it is needed");
        HidD_GetHidGuid(&g);
        real = GetModuleHandleA(path);
        check(real != 0 && real != ours, "the call reaches the Windows copy");
        check(g.Data1 == 0x4D1E55B2 && g.Data2 == 0xF16F && g.Data3 == 0x11CF && g.Data4[7] == 0x30, "and returns the right device class");
        check(!HidD_GetAttributes(INVALID_HANDLE_VALUE, blank), "an invalid device is refused by Windows itself");
        check(HidP_GetCaps(blank, blank + 32) == (LONG)0xC0110001, "invalid device data too");
        for (i = 0, r = 0, name = names; *name; i++) { if (!GetProcAddress(ours, name) || !GetProcAddress(real, name)) r++; while (*name++) ; }
        print("      %lu Windows functions, %lu missing\r\n", i, r);
        check(i > 40 && !r, "every Windows function is passed on");
    }
    check(text == sum(CODE, CODE_SIZE), "code bytes in memory are unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
