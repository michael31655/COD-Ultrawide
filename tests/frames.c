#include <windows.h>
void *memset(void *t, int v, size_t c) { volatile BYTE *b = t; while (c--) *b++ = (BYTE)v; return t; }
void *memcpy(void *t, const void *f, size_t c) { volatile BYTE *b = t; const BYTE *s = f; while (c--) *b++ = *s++; return t; }
static void say(const char *f, ...) { char l[400]; DWORD d; int n; va_list a; va_start(a, f); n = wvsprintfA(l, f, a); va_end(a); l[n++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), l, n, &d, 0); }
#ifdef DLL
volatile BYTE room[ROOM];
static HWND window;
static DWORD WINAPI show(void *unused)
{
    MSG m;
    int wide = GetSystemMetrics(SM_CXSCREEN), high = GetSystemMetrics(SM_CYSCREEN);
    (void)unused;
    window = CreateWindowExA(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "Static", "stand-in", WS_OVERLAPPEDWINDOW, 0, 0, wide, high, 0, 0, 0, 0);
    SetLayeredWindowAttributes(window, 0, 0, LWA_ALPHA);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    while (GetMessageA(&m, 0, 0, 0)) DispatchMessageA(&m);
    return 0;
}
static void begin(void)
{
    room[0] = 1;
    *(volatile float *)PLACE = VALUE;
    say("mod file %s", LoadLibraryA(DLL) ? "loaded" : "NOT loaded");
    CreateThread(0, 0, show, 0, 0, 0);
}
#else
#define BASE 0x400000
#include SOURCE
#endif
static DWORD size;
static BYTE *load(const char *name, DWORD base)
{
    HANDLE f = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    BYTE *at = VirtualAlloc((void *)base, size = GetFileSize(f, 0), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    DWORD done;
    if (!at) at = (BYTE *)base;
    ReadFile(f, at, size, &done, 0);
    CloseHandle(f);
    return at;
}
static void keep(const char *name, BYTE *at)
{
    DWORD done;
    HANDLE f = CreateFileA(name, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    WriteFile(f, at, size, &done, 0);
    CloseHandle(f);
}
void __stdcall start(void)
{
    BYTE *at;
    begin();
    Sleep(1500);
    at = load("first.bin", 0x30000000); Sleep(4000); keep("out1.bin", at); Sleep(4000); keep("out2.bin", at);
    VirtualFree(at, 0, MEM_RELEASE); Sleep(2500);
    at = load("second.bin", 0x38000000); Sleep(4000); keep("out3.bin", at);
#ifdef DLL
    say("window frame %s", GetWindowLongA(window, GWL_STYLE) & WS_THICKFRAME ? "kept" : "removed");
#endif
    ExitProcess(0);
}
