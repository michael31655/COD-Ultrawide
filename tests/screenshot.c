#include <windows.h>

#define GAME 0x400000
#define SLOT_ALLOC ((void **)0x6891CC)
#define SLOT_FREE  ((void **)0x6891C8)
#define VARS       ((BYTE *)0x723000)
#define VARS_BYTES 0xD208660
#define WORK       (*(BYTE *volatile *)0xD5E44EC)
#define SIZE       (*(volatile DWORD *)0xCB1A4E8)
#define USED       (*(volatile LONG *)0xCB9A500)

__attribute__((section(".game,\"bw\"#"))) BYTE space[0xDBFF000];

void *memset(void *t, int v, size_t c) { volatile BYTE *b = t; while (c--) *b++ = (BYTE)v; return t; }
static void say(const char *f, ...)
{
    char l[500]; DWORD d; int n; va_list a;
    va_start(a, f); n = wvsprintfA(l, f, a); va_end(a);
    l[n++] = '\r'; l[n++] = '\n';
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), l, n, &d, 0);
}
#include "../shared/memory.h"

static int checks, failures;
static void check(int ok, const char *what) { checks++; if (!ok) failures++; say("%s  %s", ok ? "ok  " : "FAIL", what); }
static void finish(void) { say("%d checks, %d failed", checks, failures); ExitProcess(failures); }

static char mode;
static DWORD written;
static void game_error(int code, const char *format, DWORD a, DWORD b, DWORD c, DWORD d)
{
    char text[400];
    wsprintfA(text, format + (*format < 32), a, b, c, d);
    say("      the game stops with: %s", text);
    check(mode == 'a' && a == 22118416 && code == 1, "without the fix this is the error from the game");
    finish();
}
static void game_assert(const char *file, int line) { say("      the game stops at %s %d", file, line); check(0, "no stop inside the game code"); finish(); }
static void *game_malloc(DWORD bytes) { return HeapAlloc(GetProcessHeap(), 0, bytes); }
static void game_free(void *p) { HeapFree(GetProcessHeap(), 0, p); }
static int game_write(const void *data, DWORD bytes)
{
    HANDLE f = CreateFileA("shot.jpg", GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    WriteFile(f, data, bytes, &written, 0); CloseHandle(f);
    return 1;
}
static void nothing(void) { }

static void put(DWORD at, void *to) { *(BYTE *)at = 0xE9; *(volatile DWORD *)(at + 1) = (DWORD)to - at - 5; }

static void load(const char *path)
{
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    static BYTE head[4096];
    IMAGE_NT_HEADERS32 *nt; IMAGE_SECTION_HEADER *s; DWORD done, old; int i;
    ReadFile(f, head, sizeof head, &done, 0);
    nt = (IMAGE_NT_HEADERS32 *)(head + ((IMAGE_DOS_HEADER *)head)->e_lfanew);
    s = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++)
    {
        SetFilePointer(f, s[i].PointerToRawData, 0, FILE_BEGIN);
        ReadFile(f, (BYTE *)GAME + s[i].VirtualAddress, s[i].SizeOfRawData, &done, 0);
        if (done != s[i].SizeOfRawData) { say("cannot read the game file"); ExitProcess(99); }
    }
    CloseHandle(f);
    *SLOT_ALLOC = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "VirtualAlloc");
    *SLOT_FREE = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "VirtualFree");
    put(0x4F7ED0, game_error); put(0x570F90, game_assert); put(0x66A5FD, game_malloc); put(0x669836, game_free);
    put(0x556C10, game_write); put(0x5EF6B0, nothing); put(0x4F4500, nothing); put(0x4F7740, nothing);
    VirtualProtect((void *)0x401000, 0x288000, PAGE_EXECUTE_READ, &old);
}

static void save_picture(DWORD width, DWORD height, void *pixels)
{
    DWORD a = height, c, d;
    __asm__ volatile ("push %5; push %4; push %3; mov $0x6244B0, %%ecx; call *%%ecx; add $12, %%esp" : "+a"(a), "=&c"(c), "=d"(d) : "S"("shot"), "D"(width), "b"(pixels) : "memory", "cc");
}

static DWORD free_space(void)
{
    MEMORY_BASIC_INFORMATION m; BYTE *at = 0; DWORD sum = 0;
    while (VirtualQuery(at, &m, sizeof m) == sizeof m) { BYTE *end = (BYTE *)m.BaseAddress + m.RegionSize; if (m.State == MEM_COMMIT && m.Type == MEM_PRIVATE) sum += m.RegionSize; if (end <= at) break; at = end; }
    return sum;
}

void WINAPI start(void)
{
    static BYTE yes[16], no[16];
    static const WORD sizes[][2] = { { 1920, 1080 }, { 5120, 1440 }, { 7680, 2160 } };
    char *path = GetCommandLineA();
    BYTE *pixels;
    DWORD i, x, y, wide, before;
    SYSTEM_INFO info;
    while (*path && *path != '|') path++;
    mode = path[1]; path += 3;
    load(path);
    yes[12] = 1;
    *(void *volatile *)0x142DD78 = yes; *(void *volatile *)0xD06800C = no;
    if (mode != 'a') watch_alloc();
    if (mode == 'd') { *(volatile DWORD *)0x900000 = HUNK_OLD; *(volatile DWORD *)0xD000000 = HUNK_OLD; }
    ((void (__cdecl *)(void))0x55E060)();
    say("      work memory at %lX, size %lu KB", (DWORD)WORK, SIZE >> 10);
    GetSystemInfo(&info); wide = (DWORD)info.lpMaximumApplicationAddress > 0xC0000000;
    if (mode == 'a') check(SIZE == HUNK_OLD, "the untouched game uses 10 MB");
    else check(hunk == WORK && hunk_state == HUNK_DONE && SIZE > (wide ? 0x3F00000u : 0x1F00000u) && SIZE <= hunk_room, "the game itself now uses the larger size");
    if (mode == 'd') check(*(volatile DWORD *)0x900000 == HUNK_OLD && *(volatile DWORD *)0xD000000 == HUNK_OLD, "two other numbers of the same size are back as they were");
    for (i = 0; i < (wide ? 3 : 2); i++)
    {
        char text[100];
        DWORD w = sizes[i][0], h = sizes[i][1];
        pixels = VirtualAlloc(0, w * h * 3, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) { BYTE *p = pixels + (y * w + x) * 3; p[0] = x * 255 / w; p[1] = y * 255 / h; p[2] = (x / 160 + y / 160) & 1 ? 200 : 40; }
        before = free_space(); written = 0;
        save_picture(w, h, pixels);
        wsprintfA(text, "screenshot of %lu x %lu saved by the game's own code, %lu KB", w, h, written >> 10);
        check(written > 10000 && USED == 0 && free_space() <= before + 0x10000, text);
        if (i == 1) CopyFileA("shot.jpg", "shot-5120.jpg", FALSE);
        VirtualFree(pixels, 0, MEM_RELEASE);
    }
    finish();
}
