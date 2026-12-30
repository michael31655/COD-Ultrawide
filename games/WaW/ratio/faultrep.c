#include <windows.h>

__declspec(dllexport) volatile struct { char tag[20]; float ratio, fov; } CodUltrawide =
    { "COD-ULTRAWIDE-WAW", 16.0f / 9.0f, 0 };

#define BASE 0x400000
#define STAMP 0x4AEA1F46
#define IMAGE 0x4B11000
#define RATIO_BITS ((volatile DWORD *)0x8AFAC0)
#define RATIO (*(volatile float *)0x8AFAC0)
#define STOCK 0x3FE38E39

#define MOVIE_GAP 12
#define SLOT_CLOSE    ((void **)0x7EB418)
#define SLOT_RECTS    ((void **)0x7EB41C)
#define SLOT_REGISTER ((void **)0x7EB424)
#define SLOT_OPEN     ((void **)0x7EB42C)
#define SLOT_INFO     ((void **)0x7EB434)
#define SLOT_DOFRAME  ((void **)0x7EB444)
#define VARS       ((BYTE *)0x8E6000)
#define VARS_BYTES 0x456FBA0

static const DWORD first[4] = { 0x9EF490B8, 0xD99B7253, 0x41466C85, 0xA8FF152A };
static const DWORD last[4]  = { 0xBFEEF012, 0x5CD25E0F, 0x93386A86, 0x4C38334A };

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
#include "fov.h"
#include "menus.h"
#include "../../../shared/borderless.h"

static void open_log(void)
{
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-WaW.log");
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

static BOOL same(DWORD address, const DWORD *stored)
{
    volatile DWORD *memory = (volatile DWORD *)address;
    int i;
    for (i = 0; i < 4; i++) if (memory[i] != stored[i]) return FALSE;
    return TRUE;
}

static DWORD WINAPI wait_and_set(void *unused)
{
    DWORD old;
    (void)unused;
    while (same(0x401000, first) || same(0x7EA9BF, last))
    {
        if (GetTickCount() - started > 120000) { say("The game did not start up. Nothing was changed."); return 0; }
        Sleep(1);
    }
    if (*RATIO_BITS != STOCK || !VirtualProtect((void *)RATIO_BITS, 4, PAGE_READWRITE, &old)) { say("The ratio could not be set. Nothing was changed."); return 0; }
    *RATIO_BITS = *(volatile DWORD *)&CodUltrawide.ratio;
    VirtualProtect((void *)RATIO_BITS, 4, old, &old);
    watch_menus();
    watch_movies();
    watch_fov(CodUltrawide.fov);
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

int WINAPI ReportFault(void *exception, DWORD options)
{
    char path[MAX_PATH + 16];
    int (WINAPI *report)(void *, DWORD) = 0;
    HMODULE library;
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    if (n && n < MAX_PATH)
    {
        lstrcpyA(path + n, "\\faultrep.dll");
        library = LoadLibraryA(path);
        if (library) report = (void *)GetProcAddress(library, "ReportFault");
    }
    return report ? report(exception, options) : 3;
}

BOOL WINAPI DllEntry(HINSTANCE self, DWORD reason, void *reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        if (supported())
        {
            HANDLE thread;
            own = self;
            started = GetTickCount();
            open_log();
            say("World at War ratio, movies and field of view, version 0.6.0");
            read_borderless();
            watch_borderless();
            thread = CreateThread(0, 0, wait_and_set, 0, 0, 0);
            if (thread) CloseHandle(thread);
        }
    }
    return TRUE;
}
