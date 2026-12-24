/* Black Ops (2010) campaign ultrawide mod file. The log and version details still say "test
   build" because the released DLL is exactly the file the player tested in game.
   Built as a 32-bit XINPUT1_3.dll and placed beside BlackOps.exe by the patcher. The game
   loads this name itself. Every XInput call is passed on to Windows, so controllers keep
   working. d3d9.dll and dxgi.dll stay free for ReShade.

   Only stored numbers are changed: the 16:9 ratio, and the edges the game keeps for placing
   HUD items. The EXE is not edited and no game code is changed, in the file or in memory. */
#include <windows.h>

/* The installer finds this tag and stores the selected ratio directly after it. */
__declspec(dllexport) volatile struct { char tag[20]; float ratio; } CodUltrawide =
    { "COD-ULTRAWIDE-BO1", 16.0f / 9.0f };

/* ---- Steam build 87954 of BlackOps.exe. Any other program is left alone. ---- */
#define BASE   0x400000
#define STAMP  0x4E601011
#define IMAGE  0x4277000
#define RATIO  ((volatile DWORD *)0xB613CC)
#define STOCK  0x3FE38E39               /* exact bits of 16:9 */
#define SCREEN ((volatile LONG *)0x2EE7514) /* width, height in pixels */
#define READY  ((volatile LONG *)0x2B10C98)  /* not zero while the renderer is running */
#define HUD    ((volatile float *)0xC78DA0)  /* placement record for HUD items and menus */
#define FULL   ((volatile float *)0xC78E18)  /* same record for full-screen drawing, never changed here */

/* Fields of a placement record, as indexes into its 30 floats. */
enum { INV_X = 4, INV_Y = 5, VIRTUAL_A = 6, VIRTUAL_B = 10, VIEW = 16, REAL_A = 20, REAL_B = 24, FIELDS = 30 };
/* Each edge group is left, top, right, bottom. */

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
    n += wvsprintfA(line + n, format, args); /* callers keep lines well under the buffer */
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

/* ---- HUD margin ---- */

static volatile LONG active; /* set once the ratio is in place */
static volatile LONG moved;  /* set once the HUD edges have been in place */
static volatile LONG frames; /* set once the game has asked for the controller state */
static LONG lines;

static BOOL near_px(float a, float b) { float d = a - b; return d < 0.05f && d > -0.05f; }

/* The game fills the record at startup, on level loads and after display changes, with edges
   exactly on the screen border. This moves them in by 2.5% of the height, the same number of
   pixels on all four sides. The compass is laid out 10 units past the right edge, which is why
   it was cut off.

   The game also swaps in other records for a moment while it draws some items, and a new
   record can be half written. So nothing is written unless every field that is not an edge
   matches the full-screen record bit for bit, and that record fits the current screen. The
   edges themselves are always corrected, whatever they hold, so a write that crosses a
   resolution change is put right on the next call. Repeated calls are harmless. */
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

/* The game asks for the controller state once a frame on its main thread, connected or not. */
DWORD WINAPI XInputGetState(DWORD index, void *state)
{
    if (!frames) { frames = 1; say("First controller check by the game."); }
    adjust_hud("frame");
    return pass_get_state(index, state);
}

/* Written once if the HUD has not been moved 10 seconds after the renderer started. */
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

/* Covers loading screens and times when the game window is not in front. */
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

/* ---- Startup ---- */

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
        if (!supported()) return TRUE; /* only pass calls on, without a log */
        open_log();
        say("Black Ops ultrawide, DLL test build 1. Ratio x 1000 = %d", (int)(CodUltrawide.ratio * 1000.0f));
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

/* The Windows copy exports its own DllMain as number 1. Nothing calls it. */
BOOL WINAPI Unused1(void *a, DWORD b, void *c) { (void)a; (void)b; (void)c; return TRUE; }
