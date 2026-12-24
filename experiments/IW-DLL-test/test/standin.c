/* Test program for the IW mod DLL. make-standin.py places it in a program with the game's memory
   layout. None of the game's code is included or run. The test plays the part of the game's own
   startup by replacing the stored read-only data, and checks what the DLL does before and after. */
#include <windows.h>

#define BASE 0x140000000ull
#define CODE (BASE + 0x1000)
#define CODE_SIZE 0x1427E00
#define RDATA (BASE + 0x1435000)
#define RDATA_SIZE 0x30C000
#define DATA (BASE + 0x1741000)
#define DATA_SIZE 0x995249C
#define D(a) (*(volatile DWORD *)(a))
#define F(a) (*(volatile float *)(a))
#define STOCK 0x3FE38E39u
#define A (RDATA + 0x51230)
#define B (RDATA + 0x1A0104)
#define C (RDATA + 0x30BFFC) /* the very last value */
typedef void *P;
HRESULT WINAPI DirectSoundCreate8(P, P *, P);
HRESULT WINAPI DirectSoundCaptureCreate(P, P *, P);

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
    WNDCLASSA c; HWND window; char *z = (char *)&c; int i; ULONG_PTR v = BASE + 0x8B9D7A8, hud = DATA + 0x500000;
    for (i = 0; i < (int)sizeof c; i++) z[i] = 0;
    c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "iw-standin";
    RegisterClassA(&c);
    window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    D(v) = D(v + 8) = w; D(v + 4) = D(v + 12) = h; F(v + 24) = F(v + 28) = F(v + 32) = (float)w / h;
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
    MEMORY_BASIC_INFORMATION m; DWORD r, text, wait, i; char *mode = GetCommandLineA(); ULONG_PTR target = A; P object = 0; HRESULT hr;
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    Sleep(200);
    refer(0x4F0001, A); refer(0x1000003, A);
    if (*mode == 'm') { D(CODE + 0x4F0001) = D(CODE + 0x1000003) = 0; refer(0x1427001, B); target = B; }
    if (*mode == 'k') refer(0x1427001, B);
    text = sum(CODE, CODE_SIZE);
    unpack(*mode == 'h' ? 10 : *mode == 't' ? 8 : 12, *mode);
    r = sum(RDATA, RDATA_SIZE);
    if (*mode == 'k' || *mode == 'z' || *mode == 'x' || *mode == 't')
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
        lstrcpyA(path + n, "\\dsound.dll");
        check(!GetModuleHandleA(path), "the Windows copy is not loaded before it is needed");
        object = (P)1; hr = DirectSoundCreate8(0, &object, 0);
        print("      DirectSoundCreate8 returned 0x%08lX\r\n", hr);
        check(GetModuleHandleA(path) != 0 && GetModuleHandleA(path) != GetModuleHandleA("dsound.dll"), "function 11 reaches the Windows copy");
        check(hr ? object != (P)1 || hr < 0 : object != 0 && object != (P)1, "and gives a sensible answer");
        hr = DirectSoundCreate8(0, 0, 0);
        check(hr == (HRESULT)0x80070057, "bad arguments are answered by Windows itself");
        hr = DirectSoundCaptureCreate(0, 0, 0);
        check(hr == (HRESULT)0x80070057, "function 6 too");
    }
    check(text == sum(CODE, CODE_SIZE), "code bytes in memory are unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
