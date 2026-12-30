#define SMOKE_LEFT   (-107.0f)
#define SMOKE_WIDE   1708.0f
#define SMOKE_HIGH   480.0f
#define SMOKE_STEPS  22
#define SMOKE_ITEMS  64

typedef struct { float x, y, wide, high; int across, down; } Area;
typedef struct { Area shown, own; } Smoke;
typedef struct { int kind, what, value; } Step;

typedef char area_size[sizeof(Area) == 24 ? 1 : -1];

static const signed char smoke_plan[SMOKE_STEPS] = { 16, 16, 6, -1, 1, 0, 16, 16, 67, 27, 1, 4, -2, 1, 3, -2, 1, 2, 16, -3, 1, 1 };
static const int smoke_numbers[2][3][2] = {
    { { 107, 534 }, { 60000, 120000 }, { 854, 1708 } },
    { { 961, 2242 }, { 100000, 200000 }, { 854, 1708 } }
};
static const int smoke_sign[2] = { 6, 5 };

static Smoke *smoke_found[SMOKE_ITEMS];
static BYTE smoke_buffer[0x10000];

static BOOL smoke_read(const void *at, void *into, DWORD bytes)
{
    SIZE_T done = 0;
    return ReadProcessMemory((HANDLE)-1, at, into, bytes, &done) && done == bytes;
}

static BOOL smoke_open(const MEMORY_BASIC_INFORMATION *m)
{
    return m->Protect == PAGE_READWRITE || m->Protect == PAGE_EXECUTE_READWRITE;
}

static BOOL smoke_writable(void *at, DWORD bytes)
{
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery(at, &m, sizeof m) == sizeof m && m.State == MEM_COMMIT && smoke_open(&m)
        && (BYTE *)m.BaseAddress + m.RegionSize >= (BYTE *)at + bytes;
}

#include "frames.h"

static BOOL smoke_area(const Area *a, BOOL done)
{
    return a->x == SMOKE_LEFT && a->y == (done ? -SMOKE_HIGH / 2 : 0) && a->wide == (done ? SMOKE_WIDE * 2 : SMOKE_WIDE)
        && a->high == (done ? SMOKE_HIGH * 2 : SMOKE_HIGH) && !a->across && !a->down;
}

static BOOL smoke_steps(Smoke *at, Step **steps, int *layer)
{
    struct { int count; Step **steps; } motion;
    Step step;
    int i, n;
    if (!smoke_read((BYTE *)at + 328, &motion, sizeof motion) || motion.count != SMOKE_STEPS
        || !smoke_read(motion.steps, steps, SMOKE_STEPS * sizeof *steps)) return FALSE;
    if (!smoke_read(steps[5], &step, sizeof step) || step.kind) return FALSE;
    *layer = step.what == smoke_sign[1];
    if (step.what != smoke_sign[*layer]) return FALSE;
    for (i = 0; i < SMOKE_STEPS; i++)
    {
        if (i == 5) continue;
        if (!smoke_read(steps[i], &step, sizeof step)) return FALSE;
        if (smoke_plan[i] > 0) { if (step.kind || step.what != smoke_plan[i]) return FALSE; continue; }
        n = -smoke_plan[i] - 1;
        if (step.kind != 1 || step.what || (step.value != smoke_numbers[*layer][n][0] && step.value != smoke_numbers[*layer][n][1])
            || !smoke_writable(steps[i], sizeof step)) return FALSE;
    }
    return TRUE;
}

static void smoke_grow(volatile Area *a)
{
    a->y = -SMOKE_HIGH / 2;
    a->wide = SMOKE_WIDE * 2;
    a->high = SMOKE_HIGH * 2;
}

static BOOL smoke_change(Smoke *at)
{
    Step *steps[SMOKE_STEPS];
    Smoke now;
    int i, layer;
    if (!smoke_read(at, &now, sizeof now) || !smoke_area(&now.own, FALSE) || now.shown.wide != SMOKE_WIDE || now.shown.high != SMOKE_HIGH
        || !smoke_steps(at, steps, &layer) || !smoke_writable(at, sizeof *at)) return FALSE;
    for (i = 0; i < SMOKE_STEPS; i++) if (smoke_plan[i] < 0) *(volatile int *)&steps[i]->value = smoke_numbers[layer][-smoke_plan[i] - 1][1];
    smoke_grow(&at->shown);
    smoke_grow(&at->own);
    return TRUE;
}

static int smoke_scan(int count, int *tints)
{
    MEMORY_BASIC_INFORMATION m;
    BYTE *at = (BYTE *)0x10000;
    const DWORD part = sizeof smoke_buffer, reach = sizeof(Area);
    for (; VirtualQuery(at, &m, sizeof m) == sizeof m; at = (BYTE *)m.BaseAddress + m.RegionSize)
    {
        BYTE *end = (BYTE *)m.BaseAddress + m.RegionSize, *from;
        if (end <= at) break;
        if (m.State != MEM_COMMIT || !smoke_open(&m) || (m.Type != MEM_PRIVATE && m.AllocationBase != (void *)BASE)) continue;
        for (from = m.BaseAddress; from + reach < end; from += part - reach)
        {
            DWORD size = end - from < (int)part ? (DWORD)(end - from) : part, i;
            if (!smoke_read(from, smoke_buffer, size)) break;
            for (i = 0; i + reach <= size; i += 4)
            {
                Smoke *item = (Smoke *)(from + i - sizeof(Area));
                DWORD value = *(DWORD *)(smoke_buffer + i);
                if (frame_mark(value)) *tints += frame_check(from + i, value);
                if (value != 0xC2D60000 || !smoke_area((Area *)(smoke_buffer + i), FALSE)) continue;
                if (count < SMOKE_ITEMS && smoke_change(item)) smoke_found[count++] = item;
            }
        }
    }
    return count;
}

static DWORD WINAPI smoke_work(void *unused)
{
    int count = 0, lines = 0, tries = 0, tints = 0, told = 0;
    DWORD pause = 1000;
    BOOL settled = FALSE;
    (void)unused;
    for (;; Sleep(pause))
    {
        DWORD begin = GetTickCount();
        int before, kept = 0, i;
        Smoke now;
        for (i = 0; i < count; i++)
            if ((smoke_read(smoke_found[i], &now, sizeof now) && smoke_area(&now.own, TRUE)) || smoke_change(smoke_found[i]))
                smoke_found[kept++] = smoke_found[i];
        if (kept < count) settled = FALSE;
        before = count = kept;
        pause = 1000;
        if (settled) continue;
        count = smoke_scan(count, &tints);
        if (tints != told && lines < 10) say("Menu shades: %d more now cover the screen", tints - told);
        told = tints;
        settled = count && count == before;
        begin = GetTickCount() - begin;
        if (begin > 50) pause = begin * 20;
        if (!count && ++tries == 30) say("Menu smoke: not found yet, still looking");
        if (settled && lines++ < 10) say("Menu smoke: %d layers now cover the screen, search took %lu ms", count, begin);
    }
    return 0;
}

static void watch_smoke(void)
{
    HANDLE thread = CreateThread(0, 0, smoke_work, 0, 0, 0);
    if (thread) CloseHandle(thread);
}
