#include <windows.h>

#define BASE  0x400000
#define STAMP 0x473CCEB0
#define IMAGE 0x1D03000
#define RATIO (*(volatile float *)0x6C7E14)
#define MOVIE_GAP 11
#define SLOT_INFO     ((void **)0x65D324)
#define SLOT_REGISTER ((void **)0x65D334)
#define SLOT_CLOSE    ((void **)0x65D340)
#define SLOT_DOFRAME  ((void **)0x65D350)
#define SLOT_OPEN     ((void **)0x65D354)
#define SLOT_RECTS    ((void **)0x65D360)
#define SLOT_ALLOC    ((void **)0x65D150)
#define SLOT_FREE     ((void **)0x65D154)
#define VARS       ((BYTE *)0x6E1000)
#define VARS_BYTES 0x1A1D860
#define FOV_NAME 0x688530
#define FOV_TEXT 0x68850C

static const DWORD first[4] = { 0xD90BD54D, 0x35882DA9, 0x3DCDF4A1, 0x61141578 };
static const DWORD last[4]  = { 0x2D3AD946, 0x2D3BD963, 0xF539AC63, 0x29F07582 };

__declspec(dllexport) const struct { char tag[28]; float ratio, fov; } CodUltrawide = { "COD-ULTRAWIDE-COD4-MOVIES", 0, 0 };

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
#include "../../../shared/memory.h"
#include "smoke.h"
#include "fov.h"
#include "../../../shared/borderless.h"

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
    watch_smoke();
    watch_fov();
    watch_memory();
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
            say("Call of Duty 4 movies, version 0.5.1");
            read_borderless();
            watch_borderless();
            watch_alloc();
            thread = CreateThread(0, 0, wait_and_set, 0, 0, 0);
            if (thread) CloseHandle(thread);
        }
    }
    return TRUE;
}
