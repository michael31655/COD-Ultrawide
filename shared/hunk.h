#define HUNK_OLD 0xA00000
#define HUNK_NEW 0x4000000

static void *(WINAPI *real_alloc)(void *, SIZE_T, DWORD, DWORD);
static BYTE *hunk;
static BOOL hunk_done;
static volatile DWORD *hunk_vars;
static DWORD hunk_count;

static volatile DWORD *find_hunk_size(void)
{
    volatile DWORD *found = 0;
    DWORD i, j;
    for (i = 0; i < hunk_count; i++) if (hunk_vars[i] == (DWORD)hunk)
        for (j = i > 64 ? i - 64 : 0; j < hunk_count && j <= i + 64; j++) if (hunk_vars[j] == HUNK_OLD)
        {
            if (found && found != hunk_vars + j) return 0;
            found = hunk_vars + j;
        }
    return found;
}

static void *WINAPI on_alloc(void *address, SIZE_T size, DWORD type, DWORD protection)
{
    if (!hunk_done && !hunk && !address && size == HUNK_OLD && type == MEM_RESERVE)
    {
        hunk = real_alloc(0, HUNK_NEW, type, protection);
        if (hunk) return hunk;
        hunk_done = TRUE;
        say("No room for a larger work memory. Unchanged.");
    }
    else if (hunk && !hunk_done && (BYTE *)address >= hunk && (BYTE *)address < hunk + HUNK_NEW)
    {
        volatile DWORD *note = address == hunk ? find_hunk_size() : 0;
        hunk_done = TRUE;
        if (note) { *note = HUNK_NEW; say("Work memory for screenshots raised from 10 to 64 MB."); }
        else say("Work memory not recognized (first use at %lu). Unchanged.", (DWORD)((BYTE *)address - hunk));
    }
    else if (!hunk_done && !address && size >= 0x400000)
    {
        static int seen;
        if (seen++ < 20) say("The game reserves %lu bytes, type %lX", (DWORD)size, type);
    }
    return real_alloc(address, size, type, protection);
}

static void watch_hunk(BYTE *vars, DWORD bytes)
{
    DWORD old, unused;
    if (!VirtualProtect(SLOT_ALLOC, 4, PAGE_READWRITE, &old)) return;
    hunk_vars = (volatile DWORD *)vars;
    hunk_count = bytes / 4;
    real_alloc = *SLOT_ALLOC;
    *SLOT_ALLOC = on_alloc;
    VirtualProtect(SLOT_ALLOC, 4, old, &unused);
}
