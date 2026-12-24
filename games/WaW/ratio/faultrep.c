/* World at War (2008) campaign ratio file. Built as a 32-bit faultrep.dll and placed
   beside CoDWaW.exe by the patcher. The game loads this name itself and uses only
   ReportFault, which is forwarded to Windows. Leaves d3d9.dll free for ReShade. */
#include <windows.h>

/* The patcher finds this tag and stores the selected ratio directly after it. */
__declspec(dllexport) volatile struct { char tag[20]; float ratio; } CodUltrawide =
    { "COD-ULTRAWIDE-WAW", 16.0f / 9.0f };

/* Steam build 252004 of CoDWaW.exe. CoDWaWmp.exe and anything else are left alone. */
#define BASE 0x400000
#define STAMP 0x4AEA1F46
#define IMAGE 0x4B11000
#define RATIO ((volatile DWORD *)0x8AFAC0)
#define STOCK 0x3FE38E39 /* exact bits of 16:9 */

/* First and last code bytes as stored in the EXE. Steam's startup replaces them
   with the real code after its own checks. Both must have changed before writing. */
static const DWORD first[4] = { 0x9EF490B8, 0xD99B7253, 0x41466C85, 0xA8FF152A };
static const DWORD last[4]  = { 0xBFEEF012, 0x5CD25E0F, 0x93386A86, 0x4C38334A };

static BOOL same(DWORD address, const DWORD *stored)
{
    volatile DWORD *memory = (volatile DWORD *)address;
    int i;
    for (i = 0; i < 4; i++) if (memory[i] != stored[i]) return FALSE;
    return TRUE;
}

static DWORD WINAPI wait_and_set(void *unused)
{
    DWORD start = GetTickCount(), old;
    (void)unused;
    while (same(0x401000, first) || same(0x7EA9BF, last))
    {
        if (GetTickCount() - start > 120000) return 0;
        Sleep(1);
    }
    if (*RATIO != STOCK || !VirtualProtect((void *)RATIO, 4, PAGE_READWRITE, &old)) return 0;
    *RATIO = *(volatile DWORD *)&CodUltrawide.ratio;
    VirtualProtect((void *)RATIO, 4, old, &old);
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
    return report ? report(exception, options) : 3; /* frrvErr */
}

BOOL WINAPI DllEntry(HINSTANCE self, DWORD reason, void *reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        if (supported())
        {
            HANDLE thread = CreateThread(0, 0, wait_and_set, 0, 0, 0);
            if (thread) CloseHandle(thread);
        }
    }
    return TRUE;
}
