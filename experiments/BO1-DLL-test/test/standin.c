/* Test program for the BO1 mod DLL. make-standin.py places this code in a scratch copy of the
   game's memory layout, in place of the icons, with its own entry point and imports. None of
   the game's startup, Steam or graphics code runs. It only calls the game's own HUD placement
   function, which is plain arithmetic, and checks what the DLL does to the result. */
#include <windows.h>

#define F(a) ((volatile float *)(a))
#define L(a) ((volatile LONG *)(a))
#define HUD 0xC78DA0
#define WORDS 30
DWORD WINAPI XInputGetState(DWORD, void *);
DWORD WINAPI XInputSetState(DWORD, void *);
DWORD WINAPI XInputGetCapabilities(DWORD, DWORD, void *);

static HANDLE out;
static int failures, checks;
static void print(const char *format, ...)
{
    char b[500]; DWORD n; va_list a;
    va_start(a, format); n = wvsprintfA(b, format, a); va_end(a);
    WriteFile(out, b, n, &n, 0);
}
static void check(int ok, const char *what) { checks++; if (!ok) failures++; print("%s  %s\r\n", ok ? "ok  " : "FAIL", what); }

static void copy(void *d, const volatile void *s, DWORD n) { BYTE *a = d; const volatile BYTE *b = s; while (n--) *a++ = *b++; }
static int equal(const volatile void *x, const void *y, DWORD n) { const volatile BYTE *a = x; const BYTE *b = y; while (n--) if (*a++ != *b++) return 0; return 1; }
static int near_px(float a, float b) { float d = a - b; return d < 0.05f && d > -0.05f; }
static DWORD sum(DWORD from, DWORD bytes) { DWORD h = 2166136261u, i; for (i = 0; i < bytes; i += 4) h = (h ^ *(volatile DWORD *)(from + i)) * 16777619u; return h; }

static float now[WORDS * 3], stock[WORDS * 3];

/* What the game does at startup, on level load and after a display change. */
static void place(int w, int h)
{
    float ratio = (float)w / (float)h;
    L(0x2B10C98)[0] = 1;
    L(0x2EE7514)[0] = w; L(0x2EE7518)[0] = h;
    F(0x2EE752C)[0] = ratio;
    F(0x2EE7530)[0] = h * ratio / w;
    ((void (__cdecl *)(void))0x481F70)();
}
/* The same numbers with the DLL unable to see them, for comparison. */
static void reference(int w, int h)
{
    int i;
    for (i = 0; i < 200; i++) /* the watcher may run in between, so take a run it missed */
    {
        place(w, h);
        copy(stock, F(HUD), sizeof stock);
        if (stock[20] == 0 && stock[24] == 0 && stock[6] == 0 && stock[10] == 0 && stock[11] == 0 && stock[23] == (float)h) return;
    }
    check(0, "could not read the stock record");
}
static int margin_ok(int w, int h, int m)
{
    int k, i; float sx = stock[4], sy = stock[5], real[4] = { m, m, w - m, h - m };
    copy(now, F(HUD), sizeof now);
    for (k = 0; k < 2; k++) for (i = 0; i < 4; i++)
    {
        if (!near_px(now[20 + 4 * k + i], real[i])) return 0;
        if (!near_px(now[6 + 4 * k + i], real[i] * (i & 1 ? sy : sx))) return 0;
    }
    for (i = 0; i < WORDS * 3; i++) /* everything else must be exactly the game's */
        if (!((i >= 6 && i < 14) || (i >= 20 && i < 28)) && *(DWORD *)&now[i] != *(DWORD *)&stock[i]) return 0;
    return 1;
}

static void size(int w, int h, int m)
{
    char t[120]; BYTE pad[64];
    reference(w, h);
    place(w, h); XInputGetState(0, pad);
    wsprintfA(t, "%d x %d: edges in by %d px right after the frame call, rest untouched", w, h, m);
    check(margin_ok(w, h, m), t);
    place(w, h); Sleep(60);
    wsprintfA(t, "%d x %d: same result from the watcher alone", w, h);
    check(margin_ok(w, h, m), t);
}

static int balanced(void) /* stack and saved registers around the three imported calls */
{
    BYTE pad[64]; DWORD a, b; 
    __asm__ volatile ("movl %%esp,%0" : "=r"(a));
    XInputGetState(0, pad); XInputSetState(0, pad); XInputGetCapabilities(0, 0, pad);
    __asm__ volatile ("movl %%esp,%0" : "=r"(b));
    return a == b;
}

static void compare_with_windows(void)
{
    static const struct { int ordinal, args; } f[] = { {2,2},{3,2},{4,3},{7,3},{8,3},{100,2} };
    HMODULE ours = GetModuleHandleA("xinput1_3.dll"), real;
    char path[MAX_PATH]; BYTE a[256], b[256]; int i, j, same = 1; DWORD ra, rb, n;
    n = GetModuleFileNameA(ours, path, MAX_PATH); (void)n;
    print("      mod loaded from %s\r\n", path);
    GetSystemDirectoryA(path, MAX_PATH - 20); lstrcatA(path, "\\xinput1_3.dll");
    real = LoadLibraryA(path);
    check(real && real != ours, "Windows copy is a different module");
    for (i = 0; i < (int)(sizeof f / sizeof f[0]); i++)
    {
        FARPROC x = GetProcAddress(ours, (char *)f[i].ordinal), y = GetProcAddress(real, (char *)f[i].ordinal);
        for (j = 0; j < 256; j++) a[j] = b[j] = 0;
        if (!x || !y) { same = 0; continue; }
        if (f[i].args == 2) { ra = ((DWORD (WINAPI *)(DWORD, void *))x)(0, a); rb = ((DWORD (WINAPI *)(DWORD, void *))y)(0, b); }
        else { ra = ((DWORD (WINAPI *)(DWORD, DWORD, void *))x)(0, 0, a); rb = ((DWORD (WINAPI *)(DWORD, DWORD, void *))y)(0, 0, b); }
        print("      export %d returns %lu, Windows %lu\r\n", f[i].ordinal, ra, rb);
        if (ra != rb) same = 0;
        for (j = 0; j < 256; j++) if (f[i].ordinal != 2 && f[i].ordinal != 100 && a[j] != b[j]) same = 0;
    }
    ((void (WINAPI *)(BOOL))GetProcAddress(ours, "XInputEnable"))(TRUE);
    check(same, "exports give the same answers as Windows");
}

static volatile LONG stop;
static DWORD WINAPI reader(void *p) /* a second thread asking for the controller state */
{
    BYTE pad[64]; (void)p;
    while (!stop) XInputGetState(0, pad);
    return 0;
}

void WINAPI Start(void)
{
    MEMORY_BASIC_INFORMATION m; BYTE pad[64]; int i, ok; DWORD text, rdata1, rdata2, data1, data2; unsigned short cw;
    HANDLE t; float want; char *mode = GetCommandLineA();
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    while (*mode) mode++;
    mode--; /* last character: n normal, x nothing may change */
    text = sum(0x401000, 0x5A1C00);
    if (*mode == 'x')
    {
        DWORD ratio = *(volatile DWORD *)0xB613CC;
        place(5120, 1440); copy(stock, F(HUD), sizeof stock);
        for (i = 0; i < 20; i++) XInputGetState(0, pad);
        Sleep(100);
        check(equal(F(HUD), stock, sizeof stock), "HUD record left alone");
        check(ratio == *(volatile DWORD *)0xB613CC && ratio == *(volatile DWORD *)(0x4663000 + 0x13000), "ratio left alone");
        print("%d checks, %d failed\r\n", checks, failures);
        ExitProcess(failures);
    }
    if (*mode == 'w') /* a record the mod does not understand: must be explained in the log */
    {
        for (i = 0; i < 700; i++) { place(5120, 1440); F(HUD)[29] = 5; Sleep(16); }
        check(F(HUD)[20] == 0, "HUD record left alone");
        print("%d checks, %d failed\r\n", checks, failures);
        ExitProcess(failures);
    }
    want = 5120.0f / 1440.0f;
    check(*F(0xB613CC) == want, "ratio is already 32:9 before the program's first instruction");
    VirtualQuery((void *)0xB613CC, &m, sizeof m);
    check(m.Protect == PAGE_READONLY, "read-only protection is back");
    XInputGetState(0, pad); Sleep(40);
    copy(now, F(HUD), sizeof now);
    for (ok = 1, i = 0; i < WORDS * 3; i++) if (now[i] != 0) ok = 0;
    check(ok, "nothing written while the HUD record is still empty");

    size(5120, 1440, 36); size(3840, 1080, 27); size(3440, 1440, 36); size(2560, 1080, 27);
    size(3840, 1600, 40); size(5120, 1600, 40); size(7680, 2160, 54); size(4096, 1152, 29); size(1920, 1080, 27); size(640, 480, 12);

    /* Every mix of the game's and our edges must be completed. */
    reference(5120, 1440);
    for (ok = 1, i = 0; i < 65536; i += 257 - (i & 3))
    {
        int k;
        place(5120, 1440); XInputGetState(0, pad);
        for (k = 0; k < 8; k++) { if (i >> k & 1) F(HUD)[6 + k] = stock[6 + k]; if (i >> (k + 8) & 1) F(HUD)[20 + k] = stock[20 + k]; }
        XInputGetState(0, pad);
        if (!margin_ok(5120, 1440, 36)) ok = 0;
    }
    check(ok, "half-updated records are completed");

    /* Anything unexpected must be left alone. */
    for (ok = 1, i = 0; i < WORDS; i++)
    {
        float bad;
        if ((i >= 6 && i < 14) || (i >= 20 && i < 28)) continue; /* edges, tested below */
        place(5120, 1440); XInputGetState(0, pad);
        bad = F(HUD)[i] + 7.0f; F(HUD)[i] = bad;
        copy(now, F(HUD), sizeof now);
        XInputGetState(0, pad); Sleep(20);
        if (!equal(F(HUD), now, sizeof now)) { ok = 0; print("      field %d was rewritten\r\n", i); }
    }
    check(ok, "a record that differs from the full-screen one is left alone");
    F(HUD)[18] = stock[18]; F(HUD)[19] = stock[19]; /* the game never fills these two */

    /* A write that crossed a resolution change: edges for the old size in the new record. */
    reference(3440, 1440); place(3440, 1440);
    for (i = 6; i < 14; i++) F(HUD)[i] = 1234.0f;
    for (i = 20; i < 28; i++) F(HUD)[i] = i & 1 ? 1404.0f : 5084.0f;
    XInputGetState(0, pad);
    check(margin_ok(3440, 1440, 36), "edges left over from another size are corrected");

    /* The game swaps in another record while it draws an item, then puts the old one back. */
    reference(5120, 1440); place(5120, 1440);
    {
        float saved[WORDS], other[WORDS];
        copy(saved, F(HUD), sizeof saved); saved[20] = 0; copy(other, stock, sizeof other);
        other[16] = 1024; other[17] = 512; other[22] = other[26] = 1024; other[23] = other[27] = 512;
        copy((void *)HUD, other, sizeof other);
        XInputGetState(0, pad); Sleep(40);
        check(equal(F(HUD), other, sizeof other), "a swapped-in record is left alone");
        copy((void *)HUD, saved, sizeof saved);
        Sleep(40);
        check(margin_ok(5120, 1440, 36), "and the margin is back after the swap");
    }
    place(5120, 1440); Sleep(30); L(0x2EE7514)[0] = 3440; copy(now, F(HUD), sizeof now);
    XInputGetState(0, pad); Sleep(30);
    check(equal(F(HUD), now, sizeof now), "nothing written while the screen size is changing");

    /* 24-bit floating point precision, as Direct3D 9 sets it. */
    __asm__ volatile ("fnstcw %0" : "=m"(cw)); cw &= ~0x300; __asm__ volatile ("fldcw %0" : : "m"(cw));
    size(5120, 1440, 36);
    XInputGetState(0, pad);
    copy(now, F(HUD), sizeof now);
    for (ok = 1, i = 0; i < 100000; i++) { XInputGetState(4, pad); if (i % 5000 == 0 && !equal(F(HUD), now, sizeof now)) ok = 0; }
    check(ok, "100000 repeated calls change nothing further");
    check(balanced(), "stack is balanced after each imported call");

    /* Recalculate as fast as possible while two threads adjust. */
    t = CreateThread(0, 0, reader, 0, 0, 0);
    for (i = 0; i < 300000; i++) place(i & 64 ? 5120 : 3440, 1440);
    place(5120, 1440);
    stop = 1; WaitForSingleObject(t, 5000);
    Sleep(80);
    check(margin_ok(5120, 1440, 36), "correct after 300000 recalculations against two threads");

    compare_with_windows();

    check(text == sum(0x401000, 0x5A1C00), "game code in memory is unchanged");
    rdata1 = sum(0x9A3000, 0xB613CC - 0x9A3000); rdata2 = sum(0xB613D0, 0xB6B800 - 0xB613D0);
    check(rdata1 == *(DWORD *)(0x4663000 + 0x13004) && rdata2 == *(DWORD *)(0x4663000 + 0x13008), "read-only data differs only in the ratio");
    data1 = sum(0xB6C000, 0x3A400); data2 = *(DWORD *)(0x4663000 + 0x1300C);
    check(data1 == data2, "stored writable data is unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
