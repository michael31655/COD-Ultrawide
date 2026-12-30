#define MENU_LEFT   (-107.0f)
#define MENU_MORE   1000.0f
#define SMOKE_STEPS 22

typedef struct { float x, y, wide, high; int across, down; } Area;
typedef struct
{
    const char *name;
    Area shown, own;
    const char *group;
    int style, border, owner, owner_flags;
    float edge;
    int fixed, moving, next;
    float fore[4], back[4], line[4], outline[4];
    void *picture;
} Window;
typedef struct { int kind, what, value; } Step;
typedef struct { int count; Step **steps; } Motion;

typedef char window_size[sizeof(Window) == 0x9C ? 1 : -1];

static const signed char smoke_plan[SMOKE_STEPS] = { 16, 16, 6, -1, 1, 5, 16, 16, 67, 27, 1, 4, -2, 1, 3, -2, 1, 2, 16, -3, 1, 1 };
static const int smoke_numbers[3][2] = { { 961, 2242 }, { 50000, 100000 }, { 854, 1708 } };
static BYTE menu_buffer[0x10000];

static BOOL menu_read(const void *at, void *into, DWORD bytes)
{
    SIZE_T done = 0;
    return ReadProcessMemory((HANDLE)-1, at, into, bytes, &done) && done == bytes;
}

static BOOL menu_open(const MEMORY_BASIC_INFORMATION *m)
{
    return m->State == MEM_COMMIT && (m->Protect == PAGE_READWRITE || m->Protect == PAGE_EXECUTE_READWRITE);
}

static BOOL menu_writable(void *at, DWORD bytes)
{
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery(at, &m, sizeof m) == sizeof m && menu_open(&m) && (BYTE *)m.BaseAddress + m.RegionSize >= (BYTE *)at + bytes;
}

static void menu_place(volatile Area *a, float x, float y, float wide, float high)
{
    a->x = x; a->y = y; a->wide = wide; a->high = high;
}

static BOOL smoke_change(Window *at)
{
    Step *steps[SMOKE_STEPS], step;
    Motion motion;
    int i, n;
    if (!menu_read((BYTE *)at + 0x150, &motion, sizeof motion) || motion.count != SMOKE_STEPS || !menu_read(motion.steps, steps, sizeof steps)) return FALSE;
    for (i = 0; i < SMOKE_STEPS; i++)
    {
        n = -smoke_plan[i] - 1;
        if (!menu_read(steps[i], &step, sizeof step)) return FALSE;
        if (n < 0 ? step.kind || step.what != smoke_plan[i]
            : step.kind != 1 || step.what || (step.value != smoke_numbers[n][0] && step.value != smoke_numbers[n][1]) || !menu_writable(steps[i], sizeof step)) return FALSE;
    }
    for (i = 0; i < SMOKE_STEPS; i++) if (smoke_plan[i] < 0) *(volatile int *)&steps[i]->value = smoke_numbers[-smoke_plan[i] - 1][1];
    menu_place(&at->shown, at->shown.x, -240, 3416, 960);
    menu_place(&at->own, MENU_LEFT, -240, 3416, 960);
    return TRUE;
}

static BOOL menu_flat(const Window *w)
{
    const float *c = w->fore;
    if (w->own.y == 0 && w->own.high == 480) return !c[0] && !c[1] && !c[2] && c[3] == 0.275f;
    if (c[0] != 1 || c[1] != 1 || c[2] != 1 || c[3] != 1) return FALSE;
    return (w->own.y == 0 && (w->own.high == 64 || w->own.high == 66)) || (w->own.y == 420 && w->own.high == 70);
}

static int menu_change(Window *at)
{
    Window now;
    if (!menu_read(at, &now, sizeof now) || now.style != 3 || now.border || now.own.x != MENU_LEFT || now.own.across || now.own.down
        || now.shown.wide != now.own.wide || now.shown.high != now.own.high || !menu_writable(at, sizeof now)) return 0;
    if (now.own.wide == 1708 && now.own.high == 480 && now.own.y == 0) return smoke_change(at) ? 1 : 0;
    if (now.own.wide != 854 || !menu_flat(&now)) return 0;
    menu_place(&at->shown, now.shown.x - MENU_MORE, now.shown.y, 854 + MENU_MORE * 2, now.own.high);
    menu_place(&at->own, MENU_LEFT - MENU_MORE, now.own.y, 854 + MENU_MORE * 2, now.own.high);
    return 2;
}

static void menu_scan(int *smoke, int *flat)
{
    MEMORY_BASIC_INFORMATION m;
    BYTE *at = (BYTE *)0x10000;
    const DWORD part = sizeof menu_buffer, reach = sizeof(Area);
    for (; VirtualQuery(at, &m, sizeof m) == sizeof m; at = (BYTE *)m.BaseAddress + m.RegionSize)
    {
        BYTE *end = (BYTE *)m.BaseAddress + m.RegionSize, *from;
        if (end <= at) break;
        if (!menu_open(&m) || (m.Type != MEM_PRIVATE && m.AllocationBase != (void *)BASE)) continue;
        for (from = m.BaseAddress; from + reach < end; from += part - reach)
        {
            DWORD size = end - from < (int)part ? (DWORD)(end - from) : part, i;
            if (!menu_read(from, menu_buffer, size)) break;
            for (i = 0; i + reach <= size; i += 4) if (*(DWORD *)(menu_buffer + i) == 0xC2D60000)
            {
                int kind = menu_change((Window *)(from + i - 28));
                *smoke += kind == 1;
                *flat += kind == 2;
            }
        }
    }
}

static DWORD WINAPI menu_work(void *unused)
{
    DWORD pause = 2000;
    int lines = 0;
    (void)unused;
    for (;; Sleep(pause))
    {
        DWORD begin = GetTickCount();
        int smoke = 0, flat = 0;
        menu_scan(&smoke, &flat);
        begin = GetTickCount() - begin;
        pause = begin > 100 ? begin * 20 : 2000;
        if ((smoke || flat) && lines++ < 10) say("Menus: %d smoke layers and %d black bars or shades now cover the screen, search took %lu ms", smoke, flat, begin);
    }
    return 0;
}

static void watch_menus(void)
{
    HANDLE thread = CreateThread(0, 0, menu_work, 0, 0, 0);
    if (thread) { SetThreadPriority(thread, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(thread); }
}
