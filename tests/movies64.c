#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef AW
typedef struct { BYTE *data; int allocate; DWORD pitch; } Plane;
typedef struct { int total; DWORD yw, yh, cw, ch, current; Plane plane[3][5]; } Buffers;
#else
typedef struct { int allocate; BYTE *data; DWORD pitch; } Plane;
typedef struct { int total; DWORD yw, yh, cw, ch, current; Plane plane[2][4]; } Buffers;
#endif
static int wrong_share;
static int keep;
typedef DWORD *(*Open)(const void *, DWORD); typedef void (*Info)(DWORD *, Buffers *); typedef void (*One)(DWORD *); typedef int (*Frame)(DWORD *); typedef void (*Go)(DWORD *, DWORD, int);
static BYTE *const base = (BYTE *)0x140000000;
#ifdef AW
static const DWORD slots[6] = { 0xF7D4128, 0xF7D4120, 0xF7D4100, 0xF7D4118, 0xF7D40F0, 0xF7D4130 }, stamp = 0x6A7F341E, image = 0x0F7E6E00;
static const DWORD samples[5] = { 0x640000, 0x680000, 0x6B3000, 0x700000, 0x740000 };
#else
static const DWORD slots[6] = { 0x788115C, 0x78810FC, 0x7881124, 0x78810E4, 0x78810DC, 0x788110C }, stamp = 0x6A7DBBD5, image = 0x07943600;
static const DWORD samples[5] = { 0x080000, 0x100000, 0x250000, 0x400000, 0x600000 };
#endif
static const char *names[6] = { "BinkGetFrameBuffersInfo", "BinkRegisterFrameBuffers", "BinkClose", "BinkDoFrame", "BinkGoto", "BinkOpen" };
static void *fn[6];
static void *slot(int i) { return *(void **)(base + slots[i]); }
static DWORD hash(const BYTE *p, DWORD n, DWORD h) { while (n--) h = (h ^ *p++) * 16777619; return h; }

static int decode(const char *file, int modded, int way, DWORD *sums, int frames, DWORD real, int *wide)
{
    int menu = (strstr(file, "menus_bg_") || strstr(file, "mission_select_bg_")) && !strstr(file, "start_screen"), center = !!strstr(file, "bg_cac");
    HANDLE h = way ? CreateFileA(file, GENERIC_READ, 1, 0, 3, 0, 0) : 0;
    HANDLE map = way == 2 ? CreateFileMappingA(h, 0, PAGE_READONLY, 0, 0, 0) : 0; void *view = map ? MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0) : 0;
    DWORD *m = ((Open)(modded ? slot(5) : fn[5]))(way == 2 ? view : way ? (void *)h : (void *)file, way == 2 ? 0x04000000 : way ? 0x00800000 : 0);
    static BYTE *mem[2][3]; static DWORD size[2][3]; Buffers b; int f, p, n, bad = 0; DWORD y;
    DWORD before = m ? *m : 0;
    if (!m) { printf("  cannot open %s\n", file); return -1; }
    memset(&b, 0, sizeof b); ((Info)(modded ? slot(0) : fn[0]))(m, &b);
    if (!modded) real = b.yw;
#ifdef AW
    if (*m * (unsigned long long)real != (unsigned long long)b.yw * 1920 && real == 1920) { printf("  WRONG SHARE: movie says %lu wide, buffer is %lu\n", *m, b.yw); wrong_share++; }
#else
    if (modded && *m != before) { puts("  the movie's own width changed"); wrong_share++; }
#endif
    *wide = b.yw != real;
    if (!keep) for (f = 0; f < b.total; f++) for (p = 0; p < 3; p++)
    {
        DWORD w = p ? b.cw : b.yw, hh = p ? b.ch : b.yh, pitch = (w + 255) & ~255u;
        size[f][p] = pitch * hh + 8192; mem[f][p] = VirtualAlloc(0, size[f][p], MEM_COMMIT, PAGE_READWRITE); memset(mem[f][p], 0x5A, size[f][p]);
        b.plane[f][p].data = mem[f][p] + 4096; b.plane[f][p].pitch = pitch;
    }
    ((Info)(modded ? slot(1) : fn[1]))(m, &b);
    for (n = 0; n < frames; n++)
    {
        if (n == frames - 1) ((Go)(modded ? slot(4) : fn[4]))(m, frames + 20, 0);
        ((Frame)(modded ? slot(3) : fn[3]))(m);
        sums[n] = 2166136261u + b.current;
        for (p = 0; p < 3; p++)
        {
            Plane *q = &b.plane[b.current][p]; DWORD w = p ? b.cw : b.yw, r = p ? real / 2 : real, pad = menu && !center ? 0 : (w - r) / 2, hh = p ? b.ch : b.yh, x;
            for (y = 0; y < hh; y++)
            {
                BYTE *row = q->data + y * q->pitch; sums[n] = hash(row + pad, r, sums[n]);
                if (!menu) for (x = 0; x < pad; x++) if (row[x] != (p ? 128 : 0) || row[pad + r + x] != (p ? 128 : 0)) bad++;
                if (!keep) for (x = w; x < q->pitch; x++) if (row[x] != 0x5A) bad++;
            }
            if (!keep) for (x = 0; x < 4096; x++) if (mem[b.current][p][x] != 0x5A || mem[b.current][p][size[b.current][p] - 1 - x] != 0x5A) bad++;
        }
        ((One)GetProcAddress(GetModuleHandleA("bink2w64.dll"), "BinkNextFrame"))(m);
    }
    if (modded && menu && *wide && getenv("DUMP"))
    {
        FILE *o = fopen("menu.yuv", "wb"); Plane *q = b.plane[b.current]; int order[3] = { 0, 2, 1 };
        for (p = 0; p < 3; p++) for (y = 0; y < (order[p] ? 540u : 1080u); y++) fwrite(q[order[p]].data + y * q[order[p]].pitch, 1, order[p] ? b.cw : b.yw, o);
        fclose(o);
    }
    if (modded) printf("  buffer %lu wide, picture %lu, pixels wrong outside the picture %d\n", b.yw, real, bad);
    ((One)(modded ? slot(2) : fn[2]))(m);
    if (!keep) for (f = 0; f < b.total; f++) for (p = 0; p < 3; p++) VirtualFree(mem[f][p], 0, MEM_RELEASE);
    if (view) UnmapViewOfFile(view);
    if (map) CloseHandle(map);
    if (h) CloseHandle(h);
    return bad ? -1 : (int)real;
}

int main(int c, char **v)
{
    DWORD old, i; HMODULE bink = LoadLibraryA(v[1]), mod; int k, failed = 0;
    BYTE *nt = base + *(DWORD *)(base + 60);
    setvbuf(stdout, 0, _IONBF, 0);
    if (GetModuleHandleA(0) != (HMODULE)base || !bink) { puts("wrong base or no library"); return 1; }
    VirtualProtect(nt, 256, PAGE_READWRITE, &old); *(DWORD *)(nt + 8) = stamp; *(DWORD *)(nt + 80) = image;
#ifdef AW
    if (!VirtualAlloc(base + 0x620000, 0x130000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) { puts("no memory"); return 1; }
    *(DWORD *)(base + 0x633E48) = 0x3FE38E39;
#endif
    for (i = 0; i < 5; i++)
    {
#ifndef AW
        if (!VirtualAlloc(base + samples[i], 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) { puts("no memory"); return 1; }
#endif
        memset(base + samples[i], 0x33, 16);
    }
    VirtualAlloc((BYTE *)((ULONG_PTR)(base + slots[4]) & ~0xFFFFull), 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    for (i = 0; i < 6; i++) *(void **)(base + slots[i]) = fn[i] = (void *)GetProcAddress(bink, names[i]);
    VirtualProtect(base + (slots[4] & ~0xFFFu), 4096, PAGE_READONLY, &old);
    mod = LoadLibraryA("hid.dll");
    printf("mod loaded %d\n", mod != 0);
    { GUID g = { 0 }; ((void (WINAPI *)(GUID *))GetProcAddress(mod, "HidD_GetHidGuid"))(&g); printf("passes calls to Windows: %d\n", g.Data1 == 0x4D1E55B2); if (g.Data1 != 0x4D1E55B2) failed++; }
    for (i = 0; i < 400 && slot(5) == fn[5]; i++) Sleep(10);
#ifdef AW
    if (getenv("WINDOW"))
    {
        static const float numbers[] = { 0.6f, 0.6f, 1024, 288, 0.8f, 0.6f, 1.6f, 0.6f, 7, 0.6f }; MSG m; int n;
        BYTE *page = VirtualAlloc(base + 0x7E0000, 0x60000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        HWND w = CreateWindowExA(WS_EX_NOACTIVATE, "STATIC", "test", WS_POPUP | WS_VISIBLE, 0, 0, 1024, 288, 0, 0, 0, 0);
        memcpy(page + 0x20040, numbers, sizeof numbers);
        for (n = 0; n < 60; n++) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(100); }
        DestroyWindow(w); return 0;
    }
#endif
    printf("import table changed: %d\n", slot(5) != fn[5]); if (slot(5) == fn[5]) return 1;
#ifdef AW
    printf("ratio now %f\n", *(float *)(base + 0x633E48));
#endif
#ifdef AW
    for (keep = 0; keep < 2; keep++)
#endif
    for (k = 2; k < c; k++)
    {
        DWORD a[12], b[12]; int w, handle, real = decode(v[k], 0, 0, a, 12, 0, &w);
        for (handle = 0; handle < 3; handle++)
        {
            int r = decode(v[k], 1, handle, b, 12, real, &w), same = !memcmp(a, b, sizeof a);
            printf("%s %s%s%s: %s, picture %s\n", real > 0 && r > 0 && same ? "PASS" : "FAIL", strrchr(v[k], '\\') ? strrchr(v[k], '\\') + 1 : v[k], handle == 2 ? " (in memory)" : handle ? " (open file)" : "", keep ? " (library's buffers)" : "", w ? "widened" : "unchanged", same ? "identical" : "DIFFERENT");
            if (real <= 0 || r <= 0 || !same) failed++;
        }
    }
    failed += wrong_share; printf("failed %d\n", failed); return failed;
}
