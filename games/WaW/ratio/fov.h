#define FOV_STOCK_BITS 0x42820000
#define FOV_MARK 0.002f
#define FOV_SETTINGS 8

typedef struct Setting
{
    const char *name, *text;
    WORD flags;
    BYTE type, modified;
    DWORD more;
    volatile LONG current[4], latched[4], reset[4], saved[4];
    volatile float least, most;
    struct Setting *next;
} Setting;

typedef char setting_size[sizeof(Setting) == 0x5C ? 1 : -1];

enum { FOV, FOV_SCALE, FOV_LEAST, ONLINE, LAN, ZOMBIES, MAP, MAP_SHORT };

static const struct { DWORD name; const char *is; DWORD text; const char *says; } known[FOV_SETTINGS] = {
    { 0x890538, "cg_fov", 0x890514, "The field of view angle in degrees" },
    { 0x890564, "cg_fovScale", 0x890540, "Scale applied to the field of view" },
    { 0x890594, "cg_fovMin", 0x890570, "The minimum possible field of view" },
    { 0x88329C, "onlinegame", 0, 0 },
    { 0x886F74, "systemlink", 0, 0 },
    { 0x874560, "zombiemode", 0, 0 },
    { 0x859ABC, "sv_mapname", 0, 0 },
    { 0x84D778, "mapname", 0, 0 } };

static Setting *place_of[FOV_SETTINGS], *odd_one[FOV_SETTINGS];
static int good[FOV_SETTINGS];

static float as_float(LONG bits) { union { LONG bits; float value; } u; u.bits = bits; return u.value; }
static LONG as_bits(float value) { union { LONG bits; float value; } u; u.value = value; return u.bits; }
static BOOL near_to(float a, float b) { return a - b < 0.0005f && b - a < 0.0005f; }

static int chosen_fov(float value) { return value >= 65 && value <= 105 ? (int)(value + 0.5f) : 0; }
static float fov_goal(int wanted) { return wanted == 65 ? 65.0f : wanted + FOV_MARK; }
static BOOL is_marked(float value) { return value > 65.001f && value < 106 && near_to(value, (int)value + FOV_MARK); }

static BOOL in_vars(const void *at, DWORD bytes)
{
    DWORD offset = (DWORD)at - (DWORD)VARS;
    return !(offset & 3) && offset < VARS_BYTES && VARS_BYTES - offset >= bytes;
}

static BOOL names_agree(void)
{
    int i;
    for (i = 0; i < FOV_SETTINGS; i++)
        if (lstrcmpA((const char *)known[i].name, known[i].is) || (known[i].text && lstrcmpA((const char *)known[i].text, known[i].says))) return FALSE;
    return TRUE;
}

static BOOL is_setting(const Setting *s, int which)
{
    float least, most, reset;
    if (!in_vars(s, sizeof *s) || s->modified > 1) return FALSE;
    if (known[which].text && s->text != (const char *)known[which].text) return FALSE;
    if (s->next && (!in_vars(s->next, sizeof *s) || ((LONG)s->next - (LONG)s) % (LONG)sizeof *s)) return FALSE;
    if (which == MAP || which == MAP_SHORT) return s->type == 7;
    if (which == ONLINE || which == LAN || which == ZOMBIES) return s->type == 0 || s->type == 5;
    least = s->least; most = s->most; reset = as_float(s->reset[0]);
    if (s->type != 1 || s->current[0] != s->latched[0] || !(least >= 0 && most <= 360 && least <= reset && reset <= most)) return FALSE;
    if (!(as_float(s->current[0]) >= least && as_float(s->current[0]) <= most)) return FALSE;
    if (which == FOV) return s->reset[0] == FOV_STOCK_BITS;
    return which == FOV_SCALE ? reset == 1 : reset >= 1 && reset <= 65;
}

static void find_settings(void)
{
    const DWORD *at = (const DWORD *)VARS, *end = at + VARS_BYTES / 4;
    int i;
    for (i = 0; i < FOV_SETTINGS; i++) { place_of[i] = odd_one[i] = 0; good[i] = 0; }
    for (; at < end; at++) if (*at - 0x84D778 <= 0x890594 - 0x84D778)
        for (i = 0; i < FOV_SETTINGS; i++) if (*at == known[i].name)
        {
            if (is_setting((Setting *)at, i)) { place_of[i] = (Setting *)at; good[i]++; }
            else if (!odd_one[i]) odd_one[i] = (Setting *)at;
        }
}

static BOOL is_noted(const Setting *s)
{
    const DWORD *at = (const DWORD *)VARS, *end = at + VARS_BYTES / 4;
    for (; at < end; at++) if (*at == (DWORD)s)
    {
        const Setting *owner = (const Setting *)((const BYTE *)at - 0x58);
        BOOL chained = in_vars(owner, sizeof *owner) && ((LONG)owner - (LONG)s) % (LONG)sizeof *s == 0
            && owner->name && owner->text && owner->type < 12 && owner->modified < 2;
        if (!chained) return TRUE;
    }
    return FALSE;
}

static const char *what_is_wrong(void)
{
    MEMORY_BASIC_INFORMATION m;
    int i;
    for (i = FOV; i <= ZOMBIES; i++) if (good[i] != 1) return known[i].is;
    if (good[MAP] > 1 || good[MAP_SHORT] > 1 || good[MAP] + good[MAP_SHORT] == 0) return known[MAP].is;
    for (i = FOV_SCALE; i < FOV_SETTINGS; i++)
        if (place_of[i] && ((LONG)place_of[i] - (LONG)place_of[FOV]) % (LONG)sizeof(Setting)) return "the distance between settings";
    if (!is_noted(place_of[FOV])) return "the pointer to the setting";
    if (!VirtualQuery(place_of[FOV], &m, sizeof m) || m.State != MEM_COMMIT || !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return "the memory protection";
    return 0;
}

static void describe(int which)
{
    const DWORD *raw = (const DWORD *)(place_of[which] ? place_of[which] : odd_one[which]);
    int i;
    if (!raw) { say("  %s: found 0 times", known[which].is); return; }
    say("  %s: %d good, first at %lX", known[which].is, good[which], (DWORD)raw);
    for (i = 0; i < 24 && in_vars(raw + i, 32); i += 8)
        say("    %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX", raw[i], raw[i + 1], raw[i + 2], raw[i + 3], raw[i + 4], raw[i + 5], raw[i + 6], raw[i + 7]);
}

static BOOL is_on(int which) { const Setting *s = place_of[which]; return s->type == 0 ? (s->current[0] & 0xFF) != 0 : s->current[0] != 0; }

static int map_kind(int which)
{
    static const char zombies[] = "nazi_zombie";
    MEMORY_BASIC_INFORMATION m;
    const volatile char *map;
    int i;
    if (!place_of[which]) return 0;
    map = (const volatile char *)place_of[which]->current[0];
    if (!map || !VirtualQuery((const void *)map, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))
        || (BYTE *)m.BaseAddress + m.RegionSize < (BYTE *)map + sizeof zombies || !map[0]) return 0;
    for (i = 0; zombies[i]; i++) if ((map[i] | 0x20) != (zombies[i] | 0x20)) return 1;
    return 2;
}

static int campaign(void)
{
    int a = map_kind(MAP), b = map_kind(MAP_SHORT);
    if (is_on(ONLINE) || is_on(LAN) || is_on(ZOMBIES) || a == 2 || b == 2) return 2;
    return a || b;
}

static BOOL replace_now(float value, int wanted, float before, DWORD steady)
{
    if (near_to(value, fov_goal(wanted))) return FALSE;
    if (value == 65) return !before || is_marked(before) || steady >= 150;
    return steady >= 1000 && (value == wanted || is_marked(value));
}

static BOOL wait_for_setting(void)
{
    int misses = 0, matches = 0;
    DWORD begin = GetTickCount();
    const char *wrong;
    for (;; Sleep(matches ? 100 : GetTickCount() - begin < 600000 ? 2000 : 5000))
    {
        find_settings();
        if (!good[FOV] && !odd_one[FOV]) { matches = 0; continue; }
        wrong = what_is_wrong();
        if (!wrong) { if (++matches == 2) return TRUE; continue; }
        matches = 0;
        if (++misses < 10) continue;
        say("Field of view: not the expected structure (%s). Unchanged.", wrong);
        { int i; for (i = 0; i < FOV_SETTINGS; i++) describe(i); }
        return FALSE;
    }
}

static void watch_fov(float setting)
{
    int wanted = chosen_fov(setting), i, kind, lines = 0;
    float goal = fov_goal(wanted);
    struct { LONG bits; float before; DWORD since; } held[2] = { { 0, 0, 0 }, { 0, 0, 0 } };
    Setting *s;
    if (!wanted) return;
    say("Field of view %d is wanted.", wanted);
    if (!names_agree()) { say("Field of view: the names are not where they should be. Unchanged."); return; }
    if (!wait_for_setting()) return;
    s = place_of[FOV];
    say("Field of view setting found at %lX, flags %X, now %d, own value 65, from %d to %d.", (DWORD)s, s->flags, (int)as_float(s->current[0]), (int)s->least, (int)s->most);
    for (;; Sleep(5))
    {
        if (s->name != (const char *)known[FOV].name || s->type != 1) { say("Field of view: the setting is gone. Stopped."); return; }
        for (i = 0; i < 2; i++)
        {
            volatile LONG *cell = i ? s->latched : s->current;
            LONG old = *cell;
            float value = as_float(old), to = goal;
            DWORD now = GetTickCount();
            if (old != held[i].bits) { held[i].before = as_float(held[i].bits); held[i].bits = old; held[i].since = now; }
            if (is_marked(value) || replace_now(value, wanted, held[i].before, now - held[i].since))
            {
                kind = campaign();
                if (kind == 2 && is_marked(value)) to = 65;
                else if (kind != 1 || !replace_now(value, wanted, held[i].before, now - held[i].since)) continue;
                if (value == to) continue;
                if (to > s->most) { say("Field of view: maximum raised from %d.", (int)s->most); s->most = to; }
                if (InterlockedCompareExchange(cell, as_bits(to), old) == old && !i && lines < 10 && (int)value != (int)to)
                    say("Field of view %d, now %d.%s", (int)value, (int)to, ++lines == 10 ? " Later changes are not listed." : "");
            }
        }
    }
}
