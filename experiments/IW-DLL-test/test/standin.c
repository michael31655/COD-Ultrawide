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
#define LAYOUTS (BASE + 0x525B1A0)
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

static int redirect(const char *name, P mine)
{
    BYTE *b = (BYTE *)GetModuleHandleA("dsound.dll"); ULONG_PTR *p = (ULONG_PTR *)b, real = (ULONG_PTR)GetProcAddress(GetModuleHandleA("user32.dll"), name);
    DWORD size = *(DWORD *)(b + *(DWORD *)(b + 60) + 80), i, old; int n = 0; MEMORY_BASIC_INFORMATION m;
    for (i = 0; i < size / 8; i++)
    {
        if (!(i & 511) && (!VirtualQuery(p + i, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))) { i += 511; continue; }
        if (p[i] == real) { VirtualProtect(p + i, 8, PAGE_READWRITE, &old); p[i] = (ULONG_PTR)mine; VirtualProtect(p + i, 8, old, &old); n++; }
    }
    return n;
}
/* Key presses for the mod alone. No key is really pressed. */
static volatile LONG f9, behind;
static HWND front;
static SHORT WINAPI keys(int k) { return k == VK_F9 && InterlockedExchange(&f9, 0) ? 1 : 0; }
static HWND WINAPI in_front(void) { return behind ? GetDesktopWindow() : front; }
static void press(void) { DWORD t = GetTickCount(); f9 = 1; while (f9 && GetTickCount() - t < 3000) Sleep(5); Sleep(150); }

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { return DefWindowProcA(w, m, a, b); }
static void pump(DWORD ms)
{
    DWORD start = GetTickCount(); MSG m;
    while (GetTickCount() - start < ms) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(10); }
}
/* The four layouts as read from the running game at 5120 x 1440, computed for any size. */
static float model[4][28];
static void make(int w, int h, int right)
{
    int k, i;
    for (k = 0; k < 4; k++)
    {
        float *p = model[k], across = k < 2 && !right ? w * 0.75f / 640 : h / 480.0f;
        for (i = 0; i < 28; i++) p[i] = 0;
        p[0] = across; p[1] = h / 480.0f; p[2] = w / 640.0f; p[3] = h / 480.0f; p[4] = 1 / across; p[5] = 480.0f / h;
        p[8] = p[16] = p[24] = w; p[9] = p[17] = p[25] = h; p[12] = p[20] = w / across; p[13] = p[21] = 480;
        p[26] = (w - 640 * across) / 2;
    }
    *(DWORD *)&model[3][27] = 1;
}
static void store(void) { int i; for (i = 0; i < 112; i++) F(LAYOUTS + i * 4) = model[i / 28][i % 28]; }
static int same(void)
{
    int i;
    for (i = 0; i < 112; i++) { float a = F(LAYOUTS + i * 4), b = model[i / 28][i % 28], d = a - b, m = b * 0.0002f; if (d > m || d < -m) return 0; }
    return 1;
}
static DWORD around(void) { return sum(LAYOUTS - 0x20000, 0x20000) ^ sum(LAYOUTS + 448, 0x20000) * 31; }

void Start(void)
{
    char *mode = GetCommandLineA(); P object = 0; HRESULT hr; DWORD text, ro, near_by, i;
    int w = 5120, h = 1440;
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--;
    if (*mode == 'w') { w = 2560; h = 1440; }
    if (*mode == 'u') { w = 3440; h = 1440; }
    front = CreateWindowExA(0, "STATIC", "", WS_POPUP, -30000, -30000, 10, 10, 0, 0, 0, 0); /* never shown */
    check(redirect("GetForegroundWindow", in_front) == 1 && redirect("GetAsyncKeyState", keys) == 1, "test keys are in place");
    for (i = 0; i < 0x40000; i += 4) if (i < 0x20000 || i >= 0x20000 + 448) D(LAYOUTS - 0x20000 + i) = i * 2654435761u;
    text = sum(CODE, CODE_SIZE); ro = sum(RDATA, RDATA_SIZE); near_by = around();
    Sleep(500);
    for (i = 0; i < 112; i++) if (D(LAYOUTS + i * 4)) break;
    check(i == 112, "empty layouts are left alone");
    make(w, h, 0); store(); Sleep(300);
    if (*mode == 'w' || *mode == 'x' || *mode == 'o')
    {
        check(same(), "layouts left alone");
        f9 = 1; Sleep(1000); f9 = 0;
        check(same(), "also with F9");
    }
    else
    {
        make(w, h, 1); check(same(), "both stretched layouts are right, the other two unchanged");
        behind = 1; press(); check(same(), "F9 in another program does nothing"); behind = 0;
        press(); make(w, h, 0); check(same(), "F9 puts the game's own numbers back");
        store(); Sleep(200); check(same(), "and they stay while it is off");
        press(); make(w, h, 1); check(same(), "F9 again corrects them");
        make(w, h, 0); store(); Sleep(200); make(w, h, 1); check(same(), "corrected again after the game writes them once");
        make(2560, 1440, 0); store(); Sleep(200); check(same(), "a change to a 16:9 size is left alone");
        make(3840, 1080, 0); store(); Sleep(200); make(3840, 1080, 1); check(same(), "a change to another wide size is corrected");
        make(w, h, 0); store(); Sleep(200);
    }
    if (*mode == 'r') /* the game writes its layouts on every frame and uses them a little later */
    {
        LARGE_INTEGER f, a, b; int late = 0, frames = 0; DWORD start = GetTickCount();
        QueryPerformanceFrequency(&f);
        while (GetTickCount() - start < 6000)
        {
            make(w, h, 0); store(); QueryPerformanceCounter(&a);
            do QueryPerformanceCounter(&b); while ((b.QuadPart - a.QuadPart) * 1000000 / f.QuadPart < 100);
            if (GetTickCount() - start > 3000) { frames++; if (F(LAYOUTS) != 3) late++; }
            Sleep(4);
        }
        print("      %d of %d frames not corrected within 0.1 ms\r\n", late, frames);
        check(late * 50 < frames, "at least 98% of frames corrected in time");
        Sleep(7000);
    }
    if (*mode == 'n')
    {
        WNDCLASSA c; HWND window; char *z = (char *)&c; ULONG_PTR v = BASE + 0x8B9D7A8;
        for (i = 0; i < sizeof c; i++) z[i] = 0;
        c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(0); c.lpszClassName = "iw-standin";
        RegisterClassA(&c); /* far outside every screen, so nobody sees it */
        window = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, "", WS_POPUP, -30000, -30000, w, h, 0, 0, c.hInstance, 0);
        ShowWindow(window, SW_SHOWNOACTIVATE);
        D(v) = D(v + 8) = w; D(v + 4) = D(v + 12) = h; F(v + 28) = F(v + 32) = (float)w / h;
        pump(4000); DestroyWindow(window);
    }
    check(near_by == around(), "nothing around the layouts has changed");
    check(ro == sum(RDATA, RDATA_SIZE), "read-only data is unchanged");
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
