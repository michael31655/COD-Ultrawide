/* Call of Duty 4 (2007) campaign movie file. Built as a 32-bit ddraw.dll and placed beside
   iw3sp.exe by the patcher. The game loads this name itself. Every DirectDraw call is passed
   on to Windows. d3d9.dll and dxgi.dll stay free for ReShade. No game code is edited. */
#include <windows.h>

/* ---- Steam build 2737681 of iw3sp.exe. Any other program is left alone. ---- */
#define BASE  0x400000
#define STAMP 0x473CCEB0
#define IMAGE 0x1D03000
#define RATIO (*(volatile float *)0x6C7E14) /* set by the patcher in the EXE */
#define MOVIE_GAP 11
#define SLOT_INFO     ((void **)0x65D324)
#define SLOT_REGISTER ((void **)0x65D334)
#define SLOT_CLOSE    ((void **)0x65D340)
#define SLOT_DOFRAME  ((void **)0x65D350)
#define SLOT_OPEN     ((void **)0x65D354)
#define SLOT_RECTS    ((void **)0x65D360)

/* Code bytes as stored in the EXE. Steam's startup replaces them with the real code after its
   own checks. Both places must have changed before anything is written. */
static const DWORD first[4] = { 0xD90BD54D, 0x35882DA9, 0x3DCDF4A1, 0x61141578 };
static const DWORD last[4]  = { 0x2D3AD946, 0x2D3BD963, 0xF539AC63, 0x29F07582 };

/* The patcher finds this and never replaces or removes a file without it. */
__declspec(dllexport) const char CodUltrawide[] = "COD-ULTRAWIDE-COD4-MOVIES";

static HMODULE own;
static HANDLE logfile = INVALID_HANDLE_VALUE;
static DWORD started;

static void say(const char *format, ...)
{
    char line[600];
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

#include "../../../shared/movies.h"

/* ---- Startup ---- */

#include "forward.h"

static BOOL same(DWORD address, const DWORD *stored)
{
    volatile DWORD *memory = (volatile DWORD *)address;
    int i;
    for (i = 0; i < 4; i++) if (memory[i] != stored[i]) return FALSE;
    return TRUE;
}

static BOOL supported(void)
{
    BYTE *base = (BYTE *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS32 *nt;
    if (base != (BYTE *)BASE) return FALSE;
    nt = (IMAGE_NT_HEADERS32 *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == STAMP && nt->OptionalHeader.SizeOfImage == IMAGE;
}

static DWORD WINAPI wait_and_set(void *unused)
{
    (void)unused;
    while (same(0x401000, first) || same(0x65C000, last))
    {
        if (GetTickCount() - started > 120000) { say("The game did not start up. Nothing was changed."); return 0; }
        Sleep(1);
    }
    watch_movies();
    return 0;
}

static void open_log(void)
{
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-COD4.log");
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void *process_exit)
{
    (void)process_exit;
    if (reason == DLL_PROCESS_ATTACH)
    {
        own = self;
        started = GetTickCount();
        DisableThreadLibraryCalls(self);
        if (supported())
        {
            HANDLE thread;
            open_log();
            say("Call of Duty 4 movies, version 1.1");
            thread = CreateThread(0, 0, wait_and_set, 0, 0, 0);
            if (thread) CloseHandle(thread);
        }
    }
    return TRUE;
}
