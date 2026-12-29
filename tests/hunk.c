#include <windows.h>
static void *slot;
#define SLOT_ALLOC (&slot)
static void say(const char *f, ...) { char l[400]; DWORD d; int n; va_list a; va_start(a, f); n = wvsprintfA(l, f, a); va_end(a); l[n++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), l, n, &d, 0); }
#include "hunk.h"
static DWORD vars[0x700000];
typedef void *(WINAPI *Alloc)(void *, SIZE_T, DWORD, DWORD);
static void run(const char *name, int note_first, DWORD first_use, int extra)
{
    BYTE *p; DWORD i, t; MEMORY_BASIC_INFORMATION m;
    for (i = 0; i < 0x700000; i++) vars[i] = 0;
    vars[5] = HUNK_OLD;
    if (extra) vars[0x500010 + 9] = HUNK_OLD;
    hunk = 0; hunk_done = FALSE; slot = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "VirtualAlloc");
    watch_hunk((BYTE *)vars, sizeof vars);
    ((Alloc)slot)(0, 0x800000, MEM_RESERVE, PAGE_READWRITE);
    if (note_first) vars[0x500010] = HUNK_OLD;
    p = ((Alloc)slot)(0, HUNK_OLD, MEM_RESERVE, PAGE_READWRITE); vars[0x500010 + 3] = (DWORD)p; vars[0x500010] = HUNK_OLD;
    t = GetTickCount(); ((Alloc)slot)(p + first_use, 0x1000, MEM_COMMIT, PAGE_READWRITE); t = GetTickCount() - t;
    VirtualQuery(p + 0x3000, &m, sizeof m);
    say("%s: size note %lu MB, other number %lu MB, reserved from here %lu MB, search %lu ms", name, vars[0x500010] >> 20, vars[5] >> 20, (DWORD)(m.RegionSize >> 20), t);
    if (vars[0x500010] == HUNK_NEW) { BYTE *q = ((Alloc)slot)(p, 22118416, MEM_COMMIT, PAGE_READWRITE); if (q) q[22118415] = 1; say("  22118416 bytes usable: %d", q != 0); }
}
void __stdcall start(void) { run("normal", 1, 0, 0); run("noted late", 0, 0, 0); run("first used at the top", 1, 0x9FF000, 0); run("two candidates", 1, 0, 1); ExitProcess(0); }
