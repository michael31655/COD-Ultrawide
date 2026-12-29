#define FOV_STOCK 65.0f
#define FOV_TOP 105.0f
#define FOV_MARK 0.002f
#define FOV_TOLERANCE 0.0005f
#define FOV_STEADY 1000

typedef struct Setting
{
    const char *name, *text;
    WORD flags;
    BYTE kind, modified;
    float current[4], latched[4], reset[4], least, most;
    void *check;
    struct Setting *next;
} Setting;

typedef char setting_size[sizeof(Setting) == 0x4C ? 1 : -1];

static float fov_goal;

static float bits_float(LONG bits) { union { LONG l; float f; } u; u.l = bits; return u.f; }
static LONG float_bits(float value) { union { LONG l; float f; } u; u.f = value; return u.l; }
static BOOL fov_near(float a, float b) { return a - b < FOV_TOLERANCE && b - a < FOV_TOLERANCE; }
static int fov_chosen(float value) { return value >= FOV_STOCK && value <= FOV_TOP ? (int)(value + 0.5f) : 0; }

static BOOL fov_replace(float value, DWORD steady)
{
    if (fov_near(value, fov_goal)) return FALSE;
    if (value == FOV_STOCK) return TRUE;
    return steady >= FOV_STEADY && value > FOV_STOCK && value < FOV_TOP + 1 && fov_near(value, (int)value + FOV_MARK);
}

static BOOL fov_text(DWORD address, const char *wanted)
{
    const volatile char *stored = (const volatile char *)address;
    if (stored[-1]) return FALSE;
    while (*wanted && *stored == *wanted) { stored++; wanted++; }
    return !*wanted && !*stored;
}

static BOOL fov_matches(const Setting *s)
{
    float now = s->current[0];
    return s->kind == 1 && s->modified < 2 && !s->check && float_bits(now) == float_bits(s->latched[0]) && s->reset[0] == FOV_STOCK
        && s->least >= 1 && s->least <= FOV_STOCK && s->most >= FOV_STOCK && s->most <= 180 && now >= s->least && now <= s->most;
}

static BOOL fov_writable(void *at)
{
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery(at, &m, sizeof m) == sizeof m && m.State == MEM_COMMIT && (m.Protect == PAGE_READWRITE || m.Protect == PAGE_WRITECOPY
        || m.Protect == PAGE_EXECUTE_READWRITE) && (BYTE *)m.BaseAddress + m.RegionSize >= (BYTE *)at + sizeof(Setting);
}

static int thousandths(float value) { return value > -1000000 && value < 1000000 ? (int)(value * 1000 + (value < 0 ? -0.5f : 0.5f)) : -1; }

static void fov_describe(const char *what, const Setting *s)
{
    say("Field of view: %s at %lX, type %d, flags %X, x 1000: now %d, waiting %d, own value %d, from %d to %d", what, (DWORD)s, s->kind, s->flags,
        thousandths(s->current[0]), thousandths(s->latched[0]), thousandths(s->reset[0]), thousandths(s->least), thousandths(s->most));
}

static Setting *fov_find(void)
{
    const volatile DWORD *data = (const volatile DWORD *)VARS;
    DWORD i, words = VARS_BYTES / 4, last_place = words - sizeof(Setting) / 4;
    int seen = 0;
    for (;; Sleep(1000))
    {
        Setting *named = 0, *other = 0;
        int names = 0, others = 0, users = 0;
        for (i = 0; i <= last_place; i++) if (data[i] == FOV_NAME)
        {
            if (data[i + 1] == FOV_TEXT) { names++; named = (Setting *)(data + i); }
            else { others++; other = (Setting *)(data + i); }
        }
        if (names == 1)
        {
            for (i = 0; i < words; i++) if (data[i] == (DWORD)named) users++;
            if (users && fov_matches(named) && fov_writable(named)) return named;
        }
        if ((names || others) && ++seen == 10)
        {
            say("Field of view: not the expected structure, %d places, %d without the description, %d pointers. Unchanged.", names, others, users);
            fov_describe("found", named ? named : other);
        }
    }
}

static DWORD WINAPI fov_work(void *unused)
{
    Setting *s;
    LONG held[2] = { 0, 0 };
    DWORD since[2] = { 0, 0 };
    int i, changes = 0;
    (void)unused;
    if (!fov_text(FOV_NAME, "cg_fov") || !fov_text(FOV_TEXT, "The field of view angle in degrees"))
    {
        say("Field of view: the names are not where they should be. Unchanged.");
        return 0;
    }
    say("Field of view: looking for the setting, wanted %d", (int)fov_goal);
    s = fov_find();
    fov_describe("setting found", s);
    if (s->most < fov_goal) { *(volatile float *)&s->most = fov_goal; say("Field of view: maximum raised."); }
    for (;; Sleep(5))
    {
        volatile LONG *cell[2] = { (volatile LONG *)&s->current[0], (volatile LONG *)&s->latched[0] };
        if (*(volatile DWORD *)&s->name != FOV_NAME || *(volatile BYTE *)&s->kind != 1)
        {
            say("Field of view: the setting is gone. Stopped.");
            return 0;
        }
        for (i = 0; i < 2; i++)
        {
            LONG old = *cell[i];
            DWORD now = GetTickCount();
            if (held[i] != old || !since[i]) { held[i] = old; since[i] = now; }
            if (!fov_replace(bits_float(old), now - since[i]) || !__sync_bool_compare_and_swap(cell[i], old, float_bits(fov_goal)) || i) continue;
            if (++changes <= 10) say("Field of view x 1000: %d, now %d.%s", thousandths(bits_float(old)), thousandths(fov_goal), changes == 10 ? " Later changes are not listed." : "");
        }
    }
}

static void watch_fov(void)
{
    int wanted = fov_chosen(*(const volatile float *)&CodUltrawide.fov);
    HANDLE thread;
    if (!wanted) return;
    fov_goal = wanted == 65 ? FOV_STOCK : wanted + FOV_MARK;
    thread = CreateThread(0, 0, fov_work, 0, 0, 0);
    if (thread) CloseHandle(thread);
}
