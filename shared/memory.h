#define HUNK_OLD 0xA00000

static void *(WINAPI *real_alloc)(void *, SIZE_T, DWORD, DWORD);
static BYTE *volatile hunk;

static void *WINAPI on_alloc(void *address, SIZE_T size, DWORD type, DWORD protection)
{
    void *result = real_alloc(address, size, type, protection);
    if (!hunk && result && !address && size == HUNK_OLD && type == MEM_RESERVE) hunk = result;
    if (!result) say("The game got no memory: %lu bytes, type %lX", (DWORD)size, type);
    return result;
}

static void watch_alloc(void)
{
    DWORD old, unused;
    if (!VirtualProtect(SLOT_ALLOC, 4, PAGE_READWRITE, &old)) return;
    real_alloc = *SLOT_ALLOC;
    *SLOT_ALLOC = on_alloc;
    VirtualProtect(SLOT_ALLOC, 4, old, &unused);
}

static void note_hunk(void)
{
    const volatile DWORD *data = (const volatile DWORD *)VARS;
    DWORD i, j;
    int lines = 0;
    say("Work memory at %lX", (DWORD)hunk);
    for (i = 0; hunk && i < VARS_BYTES / 4; i++) if (data[i] == (DWORD)hunk && lines++ < 8)
    {
        say("  address noted at %lX", (DWORD)(data + i));
        for (j = i > 64 ? i - 64 : 0; j < VARS_BYTES / 4 && j <= i + 64; j++) if (data[j] == HUNK_OLD)
            say("    size noted at %lX", (DWORD)(data + j));
    }
}

static void watch_memory(void)
{
    MEMORY_BASIC_INFORMATION m;
    DWORD low = 0xFFFFFFFF, low_block = 0xFFFFFFFF, lines = 0, begin = GetTickCount();
    BOOL noted = FALSE;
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
        if (!noted && GetTickCount() - begin > 5000) { noted = TRUE; note_hunk(); }
    }
}
