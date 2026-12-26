/* Runs the wrappers with the game's own binkw32.dll on a real movie, outside the game. No C library.
   test.exe binkw32.dll|movie|ratio x 1000|frames|out.gray */
#include <windows.h>
#define RATIO (*(volatile float *)&test_ratio)
static float test_ratio;
#ifndef MOVIE_GAP
#define MOVIE_GAP 11 /* Call of Duty 4. Build with -DMOVIE_GAP=12 for World at War. */
#endif
static void *slots[6];
#define SLOT_INFO (slots)
#define SLOT_REGISTER (slots + 1)
#define SLOT_CLOSE (slots + 2)
#define SLOT_DOFRAME (slots + 3)
#define SLOT_OPEN (slots + 4)
#define SLOT_RECTS (slots + 5)
static void say(const char *format, ...)
{
    char line[600]; DWORD done; int n; va_list args;
    va_start(args, format); n = wvsprintfA(line, format, args); va_end(args);
    line[n++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, n, &done, 0);
}
#include "movies.h"
static int number(const char *s) { int n = 0; while (*s >= '0' && *s <= '9') n = n * 10 + *s++ - '0'; return n; }
static BYTE *raw[2][3];
static DWORD size[3];
static Buffers info;
void __stdcall start(void)
{
    char *v[5], *s = GetCommandLineA(); HMODULE b; Movie *m; int f, p, i, n = 0, frames, bad = 0; HANDLE o;
    void (WINAPI *next)(Movie *); void (WINAPI *track)(DWORD, DWORD *); DWORD none = 0, y, x, done;
    static const char *names[6] = { "_BinkGetFrameBuffersInfo@8", "_BinkRegisterFrameBuffers@8", "_BinkClose@4", "_BinkDoFrame@4", "_BinkOpen@8", "_BinkGetRects@8" };
    while (*s && *s != '#') s++;
    for (i = 0; i < 5; i++) { v[i] = ++s; while (*s && *s != '|' && *s != '"') s++; *s = 0; }
    b = LoadLibraryA(v[0]); if (!b) { say("no library %s", v[0]); ExitProcess(1); }
    test_ratio = number(v[2]) / 1000.0f; frames = number(v[3]);
    for (i = 0; i < 6; i++) slots[i] = (void *)GetProcAddress(b, names[i]);
    next = (void *)GetProcAddress(b, "_BinkNextFrame@4"); track = (void *)GetProcAddress(b, "_BinkSetSoundTrack@8");
    if (!watch_movies()) ExitProcess(1);
    track(0, &none);
    /* From here on only through the slots, like the game. */
    m = ((Movie *(WINAPI *)(const char *, DWORD))slots[4])(v[1], 0x400 | 0x4000); if (!m) { say("open failed"); ExitProcess(1); }
    ((void (WINAPI *)(Movie *, Buffers *))slots[0])(m, &info);
    say("game buffers %d x %d, %d x %d, total %d", info.yw, info.yh, info.cw, info.ch, info.total);
    for (f = 0; f < 2; f++) for (p = 0; p < 3; p++)
    {   /* guard bytes around each plane, and a pitch wider than the picture like a real texture */
        DWORD w = p ? info.cw : info.yw, h = p ? info.ch : info.yh, pitch = w + 64; size[p] = pitch * h;
        raw[f][p] = VirtualAlloc(0, size[p] + 128, 0x3000, 4); memset(raw[f][p], 0xAA, size[p] + 128);
        info.plane[f][p].data = raw[f][p] + 64; info.plane[f][p].pitch = pitch; info.plane[f][p].allocate = 0;
    }
    ((void (WINAPI *)(Movie *, Buffers *))slots[1])(m, &info);
    for (i = 0; i < frames; i++) { ((LONG (WINAPI *)(Movie *))slots[3])(m); n = ((LONG (WINAPI *)(Movie *, DWORD))slots[5])(m, 0); if (i + 1 < frames) next(m); }
    say("frame shown %d, rects %d (listed %d): %d %d %d %d", info.current, n, m->rects, m->rect[0].left, m->rect[0].top, m->rect[0].width, m->rect[0].height);
    for (f = 0; f < 2; f++) for (p = 0; p < 3; p++)
    {
        for (i = 0; i < 64; i++) if (raw[f][p][i] != 0xAA || raw[f][p][64 + size[p] + i] != 0xAA) bad++;
        for (y = 0; y < (p ? info.ch : info.yh); y++) for (x = 0; x < 64; x++) if (info.plane[f][p].data[y * info.plane[f][p].pitch + (p ? info.cw : info.yw) + x] != 0xAA) bad++;
    }
    say("bytes written outside the buffers: %d", bad);
    o = CreateFileA(v[4], GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    for (p = 0; p < 3; p++) for (y = 0; y < (p ? info.ch : info.yh); y++) WriteFile(o, info.plane[info.current & 1][p].data + y * info.plane[0][p].pitch, p ? info.cw : info.yw, &done, 0);
    CloseHandle(o);
    ((void (WINAPI *)(Movie *))slots[2])(m); say("closed, still listed: %d", find_wide(m) != 0); ExitProcess(0);
}
