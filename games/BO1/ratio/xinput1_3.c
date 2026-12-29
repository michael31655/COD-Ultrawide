#include <windows.h>
#include <stddef.h>

__declspec(dllexport) volatile struct { char tag[20]; float ratio; } CodUltrawide =
    { "COD-ULTRAWIDE-BO1", 16.0f / 9.0f };

#define BASE   0x400000
#define STAMP  0x4E601011
#define IMAGE  0x4277000
#define RATIO  ((volatile DWORD *)0xB613CC)
#define STOCK  0x3FE38E39
#define SCREEN ((volatile LONG *)0x2EE7514)
#define READY  ((volatile LONG *)0x2B10C98)
#define HUD    ((volatile float *)0xC78DA0)
#define FULL   ((volatile float *)0xC78E18)
#ifndef MENUS
#define MENUS  ((BYTE *)0xC84B8C)
#endif

enum { INV_X = 4, INV_Y = 5, VIRTUAL_A = 6, VIRTUAL_B = 10, VIEW = 16, REAL_A = 20, REAL_B = 24, FIELDS = 30 };

static HANDLE logfile = INVALID_HANDLE_VALUE;
static DWORD started;

static void say(const char *format, ...)
{
    char line[400];
    DWORD done;
    int n;
    va_list args;
    if (logfile == INVALID_HANDLE_VALUE) return;
    n = wsprintfA(line, "%lu ms  ", GetTickCount() - started);
    va_start(args, format);
    n += wvsprintfA(line + n, format, args);
    va_end(args);
    line[n++] = '\r'; line[n++] = '\n';
    WriteFile(logfile, line, n, &done, 0);
}

#include "forward.h"

static void open_log(void)
{
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-BO1.log");
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

static volatile LONG active;
static volatile LONG moved;
static volatile LONG frames;
static LONG lines;

static BOOL near_px(float a, float b) { float d = a - b; return d < 0.05f && d > -0.05f; }

static void adjust_hud(const char *caller)
{
    static const BYTE groups[4] = { VIRTUAL_A, VIRTUAL_B, REAL_A, REAL_B };
    float hud[FIELDS], full[FIELDS], target[FIELDS], edge[4], margin;
    LONG width = SCREEN[0], height = SCREEN[1];
    int i, g, changed = 0;

    if (!active || !*READY || width < 640 || height < 480 || width > 16384 || height > 16384) return;
    for (i = 0; i < FIELDS; i++) { hud[i] = HUD[i]; full[i] = FULL[i]; target[i] = full[i]; }

    if (full[VIEW] != (float)width || full[VIEW + 1] != (float)height) return;
    if (full[REAL_A] != 0 || full[REAL_A + 1] != 0 || full[REAL_A + 2] != full[VIEW] || full[REAL_A + 3] != full[VIEW + 1]) return;
    if (!(full[INV_X] > 0) || !(full[INV_Y] > 0)) return;

    margin = (float)(int)(full[VIEW + 1] * 0.025f + 0.5f);
    edge[0] = margin; edge[1] = margin; edge[2] = full[VIEW] - margin; edge[3] = full[VIEW + 1] - margin;
    for (i = 0; i < 4; i++)
    {
        target[VIRTUAL_A + i] = target[VIRTUAL_B + i] = edge[i] * full[i & 1 ? INV_Y : INV_X];
        target[REAL_A + i] = target[REAL_B + i] = edge[i];
    }

    for (i = 0; i < FIELDS; i++)
    {
        BOOL is_edge = (i >= VIRTUAL_A && i < VIRTUAL_A + 8) || (i >= REAL_A && i < REAL_A + 8);
        if (!is_edge && *(DWORD *)&hud[i] != *(DWORD *)&full[i]) return;
    }
    for (g = 0; g < 4; g++) for (i = groups[g]; i < groups[g] + 4; i++)
        if (!near_px(hud[i], target[i])) { HUD[i] = target[i]; changed++; }

    moved = 1;
    if (changed && lines < 200)
    {
        lines++;
        say("HUD edges moved in by %d pixels at %ld x %ld (%d values, %s)", (int)margin, width, height, changed, caller);
    }
}

typedef struct
{
    const char *name;
    float rect[4]; LONG align[2];
    float client[4]; LONG client_align[2];
    DWORD unused;
    LONG style;
    DWORD unused2;
    float back[4];
    DWORD unused3[3];
    float fore[4];
    DWORD unused4[13];
    void *picture;
    DWORD unused5[3];
    LONG items;
    DWORD unused6[5];
    void *motion;
} Window;
typedef char window_layout[offsetof(Window, style) == 0x38 && offsetof(Window, fore) == 0x5C && offsetof(Window, picture) == 0xA0 && offsetof(Window, items) == 0xB0 && offsetof(Window, motion) == 0xC8 ? 1 : -1];

static BOOL copy(const void *from, void *to, DWORD size)
{
    SIZE_T done;
    return from && ReadProcessMemory(GetCurrentProcess(), from, to, size, &done) && done == size;
}

static BOOL is_rect(const float *r, float x, float y, float w, float h) { return r[0] == x && r[1] == y && r[2] == w && r[3] == h; }

static void fix_start_screen(void)
{
    int i, k;
    float width = 640.0f * (16.0f / 9.0f) / CodUltrawide.ratio;
    for (i = 0; i < 850; i++)
    {
        Window *menu = (Window *)(MENUS + i * 400), item;
        char name[13];
        Window *list[4], *fog;
        if (menu->style != 1 || menu->items != 4 || !menu->picture || menu->align[0] != 4 || menu->align[1] != 4 ||
            !is_rect(menu->rect, 0, 0, 640, 480)) continue;
        if (!copy(menu->name, name, sizeof name) || name[12] || lstrcmpA(name, "main_lockout")) continue;
        if (!copy(*(void **)((BYTE *)menu + 0x188), list, sizeof list)) continue;
        for (k = 0; k < 4; k++)
        {
            if (!copy(list[k], &item, sizeof item)) break;
            if (k == 0 && !(item.style == 3 && is_rect(item.rect, -192, -40, 384, 96))) break;
            if (k == 1 && !is_rect(item.rect, -320, -22, 640, 22)) break;
            if (k == 2 && !(item.style == 3 && item.align[0] == 4 && item.motion && is_rect(item.rect, -107, 0, 1708, 480))) break;
            if (k == 3 && !is_rect(item.rect, -60, 100, 120, 20)) break;
        }
        if (k < 4) continue;
        fog = list[2];
        fog->motion = 0;
        fog->rect[0] = fog->client[0] = (640.0f - width) / 2;
        fog->rect[2] = fog->client[2] = width;
        for (k = 0; k < 4; k++) fog->fore[k] = 1;
        fog->picture = menu->picture;
        menu->picture = 0;
        (*(Window ***)((BYTE *)menu + 0x188))[2] = list[0];
        (*(Window ***)((BYTE *)menu + 0x188))[0] = fog;
        if (lines < 200) { lines++; say("Start screen set to 16:9, x %d, width %d of 640.", (int)fog->rect[0], (int)width); }
    }
}

DWORD WINAPI XInputGetState(DWORD index, void *state)
{
    if (!frames) { frames = 1; say("First controller check by the game."); }
    adjust_hud("frame");
    if (active && *READY) fix_start_screen();
    return pass_get_state(index, state);
}

static void explain(void)
{
    int i;
    say("HUD not moved. Screen %ld x %ld, full-screen record %d x %d", SCREEN[0], SCREEN[1], (int)FULL[VIEW], (int)FULL[VIEW + 1]);
    for (i = 0; i < FIELDS; i += 6)
    {
        const volatile DWORD *a = (const volatile DWORD *)HUD + i, *b = (const volatile DWORD *)FULL + i;
        say("  fields %d on: HUD %08lX %08lX %08lX %08lX %08lX %08lX, full %08lX %08lX %08lX %08lX %08lX %08lX", i,
            a[0], a[1], a[2], a[3], a[4], a[5], b[0], b[1], b[2], b[3], b[4], b[5]);
    }
}

static DWORD WINAPI watch(void *unused)
{
    DWORD ready = 0;
    BOOL explained = FALSE;
    (void)unused;
    while (active)
    {
        Sleep(8);
        adjust_hud("watch");
        if (moved || explained || !*READY) continue;
        if (!ready) ready = GetTickCount() | 1;
        else if (GetTickCount() - ready > 10000) { explained = TRUE; explain(); }
    }
    return 0;
}

static BOOL supported(void)
{
    BYTE *base = (BYTE *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS32 *nt;
    if (base != (BYTE *)BASE) return FALSE;
    nt = (IMAGE_NT_HEADERS32 *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == STAMP && nt->OptionalHeader.SizeOfImage == IMAGE;
}

static BOOL set_ratio(DWORD wanted)
{
    DWORD old, unused;
    if (!VirtualProtect((void *)RATIO, 4, PAGE_READWRITE, &old)) return FALSE;
    *RATIO = wanted;
    VirtualProtect((void *)RATIO, 4, old, &unused);
    return *RATIO == wanted;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void *process_exit)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DWORD wanted = *(volatile DWORD *)&CodUltrawide.ratio;
        own = self;
        started = GetTickCount();
        DisableThreadLibraryCalls(self);
        if (!supported()) return TRUE;
        open_log();
        say("Black Ops ultrawide, version 1.1. Ratio x 1000 = %d", (int)(CodUltrawide.ratio * 1000.0f));
        if (*RATIO != STOCK)
            say("BlackOps.exe is already edited (0x%08lX). Nothing was changed. Reopen the installer.", *RATIO);
        else if (!set_ratio(wanted))
            say("The ratio could not be set. Nothing else was changed.");
        else
        {
            HANDLE thread;
            say("Ratio set.");
            active = 1;
            thread = CreateThread(0, 0, watch, 0, 0, 0);
            if (thread) CloseHandle(thread);
            else say("No watcher thread. The HUD is still checked every frame.");
        }
    }
    else if (reason == DLL_PROCESS_DETACH && process_exit) say("The game closed.");
    return TRUE;
}

BOOL WINAPI Unused1(void *a, DWORD b, void *c) { (void)a; (void)b; (void)c; return TRUE; }
