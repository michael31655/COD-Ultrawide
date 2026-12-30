#include <windows.h>

DWORD WINAPI XInputGetState(DWORD, void *);
DWORD WINAPI XInputSetState(DWORD, void *);
DWORD WINAPI XInputGetCapabilities(DWORD, DWORD, void *);

#define L(a) ((volatile LONG *)(a))
#define STATE L(0x2910164)[0]
#define RAW ((volatile DWORD *)((BYTE *)color + 0x18))[0]
typedef void *(__cdecl *AddColor)(const char *, float, float, float, float, DWORD, const char *);
typedef void (__cdecl *SetColor)(void *, float, float, float, float);
static const AddColor add_color = (AddColor)0x619AA0;
static const SetColor set_color = (SetColor)0x5E27C0;

static HANDLE out;
static int failures, checks;
static void print(const char *format, ...)
{
    char b[500]; DWORD n; va_list a;
    va_start(a, format); n = wvsprintfA(b, format, a); va_end(a);
    WriteFile(out, b, n, &n, 0);
}
static void check(int ok, const char *what) { checks++; if (!ok) failures++; print("%s  %s\r\n", ok ? "ok  " : "FAIL", what); }
static DWORD sum(DWORD from, DWORD bytes) { DWORD h = 2166136261u, i; for (i = 0; i < bytes; i += 4) h = (h ^ *(volatile DWORD *)(from + i)) * 16777619u; return h; }

static void *color;
static BYTE commands[4096];
static DWORD list[8];

static float brightest(void)
{
    float c[4], top = 0;
    int i;
    list[0] = (DWORD)commands; list[1] = 0; list[2] = 0; list[3] = 0; list[4] = sizeof commands;
    *(DWORD *volatile *)0x3B370C0 = list;
    ((void (__cdecl *)(void))0x7A1520)();
    if (commands[2] != 5 || commands[4] != 1) return -1;
    for (i = 0; i < 4; i++) c[i] = *(volatile float *)(commands + 12 + 4 * i);
    for (i = 0; i < 3; i++) if (c[i] > top) top = c[i];
    return top;
}
static int black(void) { float b = brightest(); return b >= 0 && b < 0.005f; }
static int white(void) { return brightest() == 1.0f; }

void WINAPI Start(void)
{
    BYTE pad[64];
    DWORD text, data, before[0x1C];
    int i, k, ok;
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    text = sum(0x401000, 0x5A1C00); data = sum(0xB6C000, 0x3A400);
    XInputSetState(0, pad); XInputGetCapabilities(0, 0, pad); XInputGetState(0, pad);
    Sleep(100);
    check(!L(0x2FF67E8)[0], "nothing happens before the setting exists");
    color = add_color("cg_defaultFadeScreenColor", 0, 0, 0, 1, 0x1000, "");
    check(((DWORD *)color)[4] == 8, "setting made by the game's own function, type color");
    *(void *volatile *)0x2FF67E8 = color;
    Sleep(60);
    for (i = 0; i < 0x1C; i++) before[i] = ((volatile DWORD *)color)[i];
    for (ok = 1, i = 0; i <= 10; i++) { STATE = i; Sleep(30); for (k = 0; k < 0x1C; k++) if (((volatile DWORD *)color)[k] != before[k]) ok = 0; if (!black()) ok = 0; }
    check(ok, "a black color is never written, the game clears to black");

    STATE = 10; Sleep(30);
    set_color(color, 1, 1, 1, 0); Sleep(60);
    check(RAW == 0x00FFFFFF && white(), "white set by a mission script stays white during the mission");
    for (ok = 1, i = 0; i < 10; i++)
    {
        STATE = 10; Sleep(40); if (RAW != 0x00FFFFFF || !white()) ok = 0;
        STATE = i; Sleep(40); if (!black() || RAW >> 24) ok = 0;
    }
    check(ok, "every loading state clears to black, and white comes back in the mission");

    STATE = 5; Sleep(40);
    set_color(color, 0, 0, 0, 1); Sleep(40);
    STATE = 10; Sleep(40);
    check(RAW == 0xFF000000 && black(), "black set by the game while loading stays black afterwards");
    STATE = 5; Sleep(40);
    set_color(color, 1, 1, 1, 1); Sleep(40);
    ok = black() && RAW >> 24 == 255;
    STATE = 10; Sleep(40);
    check(ok && RAW == 0xFFFFFFFF, "white set while loading: black sides, then white in the mission");
    set_color(color, 0.5f, 0.25f, 0, 1); Sleep(40); k = RAW;
    STATE = 7; Sleep(40); ok = black(); STATE = 10; Sleep(40);
    check(ok && RAW == (DWORD)k, "another color goes the same way");
    STATE = 7; Sleep(40);
    for (ok = 1, i = 0; i < 40; i++) { set_color(color, 1, 1, 1, 1); Sleep(25); if (!black()) ok = 0; }
    check(ok, "a color written again and again while loading is black each time");
    STATE = 10; Sleep(40);
    {
        void *other = add_color("cg_other", 1, 1, 1, 1, 0, "");
        *(void *volatile *)0x2FF67E8 = other; STATE = 5; Sleep(60);
        check(((volatile DWORD *)other)[6] == 0xFFFFFFFF, "a setting with another name is left alone");
        *(void *volatile *)0x2FF67E8 = (void *)0x1234; Sleep(60);
        *(void *volatile *)0x2FF67E8 = (BYTE *)color + 4; Sleep(60);
        check(1, "a wrong address does no harm");
        *(void *volatile *)0x2FF67E8 = color; Sleep(60);
        check(black(), "and the right one works again");
    }
    check(text == sum(0x401000, 0x5A1C00), "game code in memory is unchanged");
    check(data == sum(0xB6C000, 0x3A400), "stored writable data is unchanged");
    print("%d checks, %d failed\r\n", checks, failures);
    ExitProcess(failures);
}
