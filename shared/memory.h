#define HUNK_OLD    0xA00000
#define HUNK_NEW    0x4000000
#define HUNK_SMALL  0x2000000
#define HUNK_STEP   0x10000
#define HUNK_PLACES 8

enum { HUNK_NONE, HUNK_WAITING, HUNK_DONE };

static void *(WINAPI *real_alloc)(void *, SIZE_T, DWORD, DWORD);
static BOOL (WINAPI *real_free)(void *, SIZE_T, DWORD);
static BYTE *volatile hunk;
static volatile LONG hunk_state;
static volatile LONG *hunk_places[HUNK_PLACES];
static DWORD hunk_count, hunk_room, hunk_since;

static DWORD find_hunk_size(volatile LONG **places)
{
    volatile LONG *data = (volatile LONG *)VARS;
    DWORD i, count = 0;
    for (i = 0; i < VARS_BYTES / 4; i++) if (data[i] == HUNK_OLD)
    {
        if (count < HUNK_PLACES) places[count] = data + i;
        count++;
    }
    return count;
}

static void restore_hunk_sizes(DWORD keep)
{
    DWORD i;
    for (i = 0; i < hunk_count; i++) if (i != keep) InterlockedCompareExchange(hunk_places[i], HUNK_OLD, hunk_room - i * HUNK_STEP);
}

static BOOL settle_hunk(void)
{
    return InterlockedCompareExchange(&hunk_state, HUNK_DONE, HUNK_WAITING) == HUNK_WAITING;
}

static void leave_hunk(const char *why)
{
    if (!settle_hunk()) return;
    restore_hunk_sizes(HUNK_PLACES);
    say("Work memory stays at %lu MB: %s", (DWORD)HUNK_OLD >> 20, why);
}

static void *reserve_hunk(DWORD protection)
{
    SYSTEM_INFO info;
    BYTE *result;
    DWORD i;
    GetSystemInfo(&info);
    hunk_room = (DWORD)info.lpMaximumApplicationAddress > 0xC0000000 ? HUNK_NEW : HUNK_SMALL;
    result = real_alloc(0, hunk_room, MEM_RESERVE, protection);
    if (!result) return 0;
    hunk_count = find_hunk_size(hunk_places);
    say("Work memory at %lX, room for %lu MB, places with its size: %lu", (DWORD)result, hunk_room >> 20, hunk_count);
    if (hunk_count > HUNK_PLACES) { hunk_count = 0; hunk = result; hunk_state = HUNK_DONE; return result; }
    hunk_since = GetTickCount();
    hunk = result;
    hunk_state = HUNK_WAITING;
    for (i = 0; i < hunk_count; i++) InterlockedCompareExchange(hunk_places[i], hunk_room - i * HUNK_STEP, HUNK_OLD);
    return result;
}

static void *WINAPI on_alloc(void *address, SIZE_T size, DWORD type, DWORD protection)
{
    void *result;
    if (!hunk && !address && size == HUNK_OLD && type == MEM_RESERVE && (result = reserve_hunk(protection)) != 0) return result;
    if (hunk && (BYTE *)address >= hunk && (BYTE *)address < hunk + hunk_room)
    {
        static int lines;
        if (hunk_state == HUNK_WAITING) leave_hunk("used too early");
        if (size > HUNK_OLD && lines < 10) { lines++; say("Large piece of work memory: %lu bytes", (DWORD)size); }
    }
    result = real_alloc(address, size, type, protection);
    if (!result) say("The game got no memory: %lu bytes, type %lX", (DWORD)size, type);
    return result;
}

static BOOL WINAPI on_free(void *address, SIZE_T size, DWORD type)
{
    if (hunk_state == HUNK_WAITING && address == hunk && type == MEM_DECOMMIT)
    {
        volatile LONG *found[HUNK_PLACES], *late = 0;
        DWORD i, k, count, keep = HUNK_PLACES;
        for (i = 0; i < hunk_count; i++) if (size == hunk_room - i * HUNK_STEP) keep = i;
        if (keep < HUNK_PLACES)
        {
            if (settle_hunk())
            {
                restore_hunk_sizes(keep);
                say("Work memory is now %lu KB, size kept at %lX", (DWORD)size >> 10, (DWORD)hunk_places[keep]);
            }
        }
        else if (size == HUNK_OLD)
        {
            restore_hunk_sizes(HUNK_PLACES);
            count = find_hunk_size(found);
            for (i = 0; count <= HUNK_PLACES && i < count; i++)
            {
                for (k = 0; k < hunk_count && hunk_places[k] != found[i]; k++) ;
                if (k < hunk_count) continue;
                if (late) { late = 0; break; }
                late = found[i];
            }
            if (!late) leave_hunk("its size was not found");
            else if (settle_hunk() && InterlockedCompareExchange(late, hunk_room, HUNK_OLD) == HUNK_OLD)
            {
                size = hunk_room;
                say("Work memory is now %lu KB, size found later at %lX", hunk_room >> 10, (DWORD)late);
            }
        }
        else leave_hunk("another size was used");
    }
    return real_free(address, size, type);
}

static void replace_slot(void **slot, void *with, void **before)
{
    DWORD old, unused;
    if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return;
    *before = *slot;
    *slot = with;
    VirtualProtect(slot, 4, old, &unused);
}

static void watch_alloc(void)
{
    replace_slot(SLOT_FREE, on_free, (void **)&real_free);
    if (real_free) replace_slot(SLOT_ALLOC, on_alloc, (void **)&real_alloc);
}

static void watch_memory(void)
{
    MEMORY_BASIC_INFORMATION m;
    DWORD low = 0xFFFFFFFF, low_block = 0xFFFFFFFF, lines = 0;
    for (;; Sleep(250))
    {
        BYTE *at = (BYTE *)0x10000;
        DWORD left = 0, block = 0;
        while (VirtualQuery(at, &m, sizeof m) == sizeof m)
        {
            BYTE *end = (BYTE *)m.BaseAddress + m.RegionSize;
            if (m.State == MEM_FREE) { left += m.RegionSize >> 10; if (m.RegionSize >> 10 > block) block = m.RegionSize >> 10; }
            if (end <= at) break;
            at = end;
        }
        if (low == 0xFFFFFFFF) say("The game may use %lu MB of address space", (DWORD)at >> 20);
        if (lines < 60 && (low == 0xFFFFFFFF || left + 65536 < low || block + 32768 < low_block))
        {
            lines++;
            low = left;
            low_block = block;
            say("Free: %lu MB, largest piece %lu MB", left >> 10, block >> 10);
        }
        if (hunk_state == HUNK_WAITING && GetTickCount() - hunk_since > 1000) leave_hunk("the game did not use its size");
    }
}
