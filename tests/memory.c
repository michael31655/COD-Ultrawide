#include <windows.h>
static void *slot, *slot2;
#define SLOT_ALLOC (&slot)
#define SLOT_FREE (&slot2)
static DWORD vars[0x700000];
#define VARS ((BYTE*)vars)
#define VARS_BYTES sizeof vars
void *memset(void *t,int v,size_t c){volatile BYTE*b=t;while(c--)*b++=(BYTE)v;return t;}
static void say(const char *f, ...) { char l[400]; DWORD d; int n; va_list a; va_start(a, f); n = wvsprintfA(l, f, a); va_end(a); l[n++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), l, n, &d, 0); }
#include "memory.h"
typedef void *(WINAPI *Alloc)(void *, SIZE_T, DWORD, DWORD);
typedef BOOL (WINAPI *Free)(void *, SIZE_T, DWORD);
static int failures, checks;
static void check(int ok, const char *what) { checks++; if (!ok) failures++; say("%s  %s", ok ? "ok  " : "FAIL", what); }
static DWORD WINAPI go(void*x){ (void)x; watch_memory(); return 0; }

static void clean(void)
{
    if (hunk) real_free(hunk, 0, MEM_RELEASE);
    hunk = 0; hunk_state = HUNK_NONE; hunk_count = hunk_room = 0;
    memset(vars, 0, sizeof vars);
}
static BYTE *reserve(void) { return ((Alloc)slot)(0, HUNK_OLD, MEM_RESERVE, PAGE_READWRITE); }
static BOOL drop(BYTE *at, DWORD size) { return ((Free)slot2)(at, size, MEM_DECOMMIT); }
static int large(DWORD n) { return n == hunk_room || (n > HUNK_OLD && n >= hunk_room - HUNK_PLACES * HUNK_STEP && n < hunk_room); }

void __stdcall start(void)
{
    BYTE *p; DWORD i, c; int ok;
    slot = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "VirtualAlloc");
    slot2 = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "VirtualFree");
    watch_alloc();

    clean(); vars[7] = HUNK_OLD; p = reserve(); ok = p && drop(p, vars[7]);
    check(ok && large(vars[7]) && hunk_state == HUNK_DONE, "one place: larger");
    check(((Alloc)slot)(p + vars[7] - 0x1600000, 0x1600000, MEM_COMMIT, PAGE_READWRITE) != 0, "22 MB at the end of it can be used");
    clean(); for (i = 0; i < HUNK_PLACES; i++) vars[1000 * i] = HUNK_OLD; p = reserve(); ok = drop(p, vars[5000]);
    for (i = 0; i < HUNK_PLACES; i++) if (i != 5 && vars[1000 * i] != HUNK_OLD) ok = 0;
    check(ok && large(vars[5000]), "eight places: only the right one is larger");
    clean(); for (i = 0; i <= HUNK_PLACES; i++) vars[1000 * i] = HUNK_OLD; p = reserve(); ok = drop(p, vars[5000]);
    for (i = 0; i <= HUNK_PLACES; i++) if (vars[1000 * i] != HUNK_OLD) ok = 0;
    check(ok, "nine places: nothing changed");
    clean(); vars[3] = HUNK_OLD; p = reserve(); vars[9] = HUNK_OLD; ok = drop(p, vars[9]);
    check(ok && vars[3] == HUNK_OLD && vars[9] == hunk_room, "size stored after the reserve: found, the other one is back");
    clean(); p = reserve(); vars[9] = vars[10] = HUNK_OLD; ok = drop(p, vars[9]);
    check(ok && vars[9] == HUNK_OLD && vars[10] == HUNK_OLD, "two new places: nothing changed");
    clean(); p = reserve(); ok = drop(p, HUNK_OLD);
    check(ok && hunk_state == HUNK_DONE, "no place at all: nothing changed");
    clean(); vars[3] = HUNK_OLD; p = reserve(); ok = drop(p, 0x500000);
    check(ok && vars[3] == HUNK_OLD, "another size given back: nothing changed");
    clean(); vars[3] = HUNK_OLD; p = reserve(); ok = ((Alloc)slot)(p, 4096, MEM_COMMIT, PAGE_READWRITE) == p;
    check(ok && vars[3] == HUNK_OLD, "used before the size is known: nothing changed");
    ok = drop(p, vars[3]);
    check(ok && vars[3] == HUNK_OLD, "and it stays that way");
    clean(); vars[3] = HUNK_OLD; p = reserve(); vars[3] = 77; ok = drop(p, 77);
    check(ok && vars[3] == 77, "a number that the game changed itself is not touched");
    clean(); vars[3] = HUNK_OLD; ok = ((Alloc)slot)(0, 0x900000, MEM_RESERVE, PAGE_READWRITE) && !hunk && vars[3] == HUNK_OLD;
    check(ok, "a reserve of another size is left alone");
    clean(); vars[3] = HUNK_OLD; reserve(); CreateThread(0, 0, go, 0, 0, &c); Sleep(2000);
    check(vars[3] == HUNK_OLD && hunk_state == HUNK_DONE, "never given back: old number again after a second");
    say("%d checks, %d failed", checks, failures);
    ExitProcess(failures);
}
