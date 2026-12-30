#include <windows.h>
#include <stddef.h>

__declspec(dllexport) volatile struct { char tag[20]; float ratio; float fov; } CodUltrawide =
    { "COD-ULTRAWIDE-BO1", 16.0f / 9.0f, 0.0f };

#define BASE   0x400000
#define STAMP  0x4E601011
#define IMAGE  0x4277000
#define RATIO  ((volatile DWORD *)0xB613CC)
#define STOCK  0x3FE38E39
#define SCREEN ((volatile LONG *)0x2EE7514)
#define READY  ((volatile LONG *)0x2B10C98)
#define HUD    ((volatile float *)0xC78DA0)
#define FULL   ((volatile float *)0xC78E18)
#ifndef MENUS
#define MENUS  ((BYTE *)0xC84B8C)
#endif

enum { INV_X = 4, INV_Y = 5, VIRTUAL_A = 6, VIRTUAL_B = 10, VIEW = 16, REAL_A = 20, REAL_B = 24, FIELDS = 30 };

static HANDLE logfile = INVALID_HANDLE_VALUE;
static DWORD started;

static void say(const char *format, ...)
{
    char line[400];
    DWORD done;
    int n;
    va_list args;
    if (logfile == INVALID_HANDLE_VALUE) return;
    n = wsprintfA(line, "%lu ms  ", GetTickCount() - started);
    va_start(args, format);
    n += wvsprintfA(line + n, format, args);
    va_end(args);
    line[n++] = '\r'; line[n++] = '\n';
    WriteFile(logfile, line, n, &done, 0);
}

#include "forward.h"

static void open_log(void)
{
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-BO1.log");
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

#include "../../../shared/borderless.h"

static volatile LONG active;
static volatile LONG moved;
static volatile LONG frames;
static LONG lines;

static BOOL near_px(float a, float b) { float d = a - b; return d < 0.05f && d > -0.05f; }

static void adjust_hud(const char *caller)
{
    static const BYTE groups[4] = { VIRTUAL_A, VIRTUAL_B, REAL_A, REAL_B };
    float hud[FIELDS], full[FIELDS], target[FIELDS], edge[4], margin;
    LONG width = SCREEN[0], height = SCREEN[1];
    int i, g, changed = 0;

    if (!active || !*READY || width < 640 || height < 480 || width > 16384 || height > 16384) return;
    for (i = 0; i < FIELDS; i++) { hud[i] = HUD[i]; full[i] = FULL[i]; target[i] = full[i]; }

    if (full[VIEW] != (float)width || full[VIEW + 1] != (float)height) return;
    if (full[REAL_A] != 0 || full[REAL_A + 1] != 0 || full[REAL_A + 2] != full[VIEW] || full[REAL_A + 3] != full[VIEW + 1]) return;
    if (!(full[INV_X] > 0) || !(full[INV_Y] > 0)) return;

    margin = (float)(int)(full[VIEW + 1] * 0.025f + 0.5f);
    edge[0] = margin; edge[1] = margin; edge[2] = full[VIEW] - margin; edge[3] = full[VIEW + 1] - margin;
    for (i = 0; i < 4; i++)
    {
        target[VIRTUAL_A + i] = target[VIRTUAL_B + i] = edge[i] * full[i & 1 ? INV_Y : INV_X];
        target[REAL_A + i] = target[REAL_B + i] = edge[i];
    }

    for (i = 0; i < FIELDS; i++)
    {
        BOOL is_edge = (i >= VIRTUAL_A && i < VIRTUAL_A + 8) || (i >= REAL_A && i < REAL_A + 8);
        if (!is_edge && *(DWORD *)&hud[i] != *(DWORD *)&full[i]) return;
    }
    for (g = 0; g < 4; g++) for (i = groups[g]; i < groups[g] + 4; i++)
        if (!near_px(hud[i], target[i])) { HUD[i] = target[i]; changed++; }

    moved = 1;
    if (changed && lines < 200)
    {
        lines++;
        say("HUD edges moved in by %d pixels at %ld x %ld (%d values, %s)", (int)margin, width, height, changed, caller);
    }
}

typedef struct
{
    const char *name;
    float rect[4]; LONG align[2];
    float home[4]; LONG home_align[2];
    DWORD unused;
    BYTE style, unused2[3];
    DWORD unused3[8];
    float fore[4];
    float back[4];
    DWORD unused4[9];
    void *picture;
    DWORD unused5[3];
    LONG items;
    DWORD unused6[5];
    void *motion;
} Window;
typedef char window_layout[offsetof(Window, style) == 0x38 && offsetof(Window, fore) == 0x5C && offsetof(Window, back) == 0x6C && offsetof(Window, picture) == 0xA0 && offsetof(Window, items) == 0xB0 && offsetof(Window, motion) == 0xC8 ? 1 : -1];

static BOOL copy(const void *from, void *to, DWORD size)
{
    SIZE_T done;
    return from && ReadProcessMemory(GetCurrentProcess(), from, to, size, &done) && done == size;
}

static DWORD start_checks;
static void start_note(int number, const char *why, const Window *w)
{
    if (start_checks & 1u << number) return;
    start_checks |= 1u << number;
    say("Start screen: %s. At %lX, style %d, picture %lX, motion %lX, items %ld", why, (DWORD)w, w->style, (DWORD)w->picture, (DWORD)w->motion, w->items);
    say("  rect %d %d %d %d, home %d %d %d %d, align %ld %ld", (int)w->rect[0], (int)w->rect[1], (int)w->rect[2], (int)w->rect[3],
        (int)w->home[0], (int)w->home[1], (int)w->home[2], (int)w->home[3], w->align[0], w->align[1]);
}

static Window *start_menus[4], *start_pictures[4];
static int start_count;

static BOOL fix_start_menu(Window *menu)
{
    static DWORD no_motion[64];
    float width = 640.0f * (16.0f / 9.0f) / CodUltrawide.ratio, x = (640.0f - width) / 2;
    Window seen, item, *list[8], **place, *fog = 0;
    int k, at = 0;
    for (k = 0; k < start_count; k++) if (start_menus[k] == menu && !menu->picture)
    {
        if (start_pictures[k]->rect[0] != x) start_pictures[k]->rect[0] = x;
        return TRUE;
    }
    if (start_count == 4 || !copy(menu, &seen, sizeof seen)) return FALSE;
    start_note(0, "menu found", menu);
    if (seen.style != 1 || !seen.picture || seen.items < 1 || seen.items > 8) { start_note(1, "the menu is not as expected", menu); return FALSE; }
    if (!copy((BYTE *)menu + 0x188, &place, 4) || !copy(place, list, seen.items * 4)) { start_note(2, "its items cannot be read", menu); return FALSE; }
    for (k = 0; k < seen.items; k++)
    {
        if (!copy(list[k], &item, sizeof item)) { start_note(2, "its items cannot be read", menu); return FALSE; }
        start_note(8 + k, "item", list[k]);
        if (item.style != 3 || !item.motion || item.align[0] != 4 || item.home[2] < 1000) continue;
        if (fog) { start_note(3, "two items look like the fog", list[k]); return FALSE; }
        fog = list[k];
        at = k;
    }
    if (!fog) { start_note(4, "no item looks like the fog", menu); return FALSE; }

    fog->motion = no_motion;
    fog->rect[0] = fog->home[0] = x;
    fog->rect[1] = fog->home[1] = 0;
    fog->rect[2] = fog->home[2] = width;
    fog->rect[3] = fog->home[3] = 480;
    for (k = 0; k < 4; k++) fog->fore[k] = 1;
    fog->picture = seen.picture;
    for (k = at; k > 0; k--) place[k] = list[k - 1];
    place[0] = fog;
    for (k = 0; k < 4; k++) menu->back[k] = k == 3;
    start_pictures[start_count] = fog;
    start_menus[start_count++] = menu;
    MemoryBarrier();
    menu->picture = 0;
    say("Start screen set to 16:9, x %d, width %d of 640.", (int)x, (int)width);
    return TRUE;
}

static BOOL is_start_menu(const char *name)
{
    char text[13];
    return copy(name, text, sizeof text) && !text[12] && !lstrcmpA(text, "main_lockout");
}

static void search_start_menu(void)
{
    static DWORD block[0x4000];
    static const char *names[16];
    MEMORY_BASIC_INFORMATION m;
    int pass, count = 0, windows = 0, i;
    DWORD begin = GetTickCount();
    for (pass = 0; pass < 2; pass++)
    {
        BYTE *at = (BYTE *)0x10000;
        while (at < (BYTE *)0xFFFE0000 && VirtualQuery(at, &m, sizeof m) == sizeof m)
        {
            BYTE *end = (BYTE *)m.BaseAddress + m.RegionSize, *p = m.BaseAddress;
            if (end <= at) break;
            at = end;
            if (m.State != MEM_COMMIT || (m.Protect != PAGE_READWRITE && m.Protect != PAGE_WRITECOPY)) continue;
            for (; p < end; p += sizeof block)
            {
                DWORD size = (DWORD)(end - p) < sizeof block ? (DWORD)(end - p) : sizeof block, n;
                if ((BYTE *)block >= p && (BYTE *)block < p + size) continue;
                if (!copy(p, block, size)) continue;
                if (!pass)
                {
                    const char *text = (const char *)block;
                    for (n = 0; n + 13 <= size; n++) if (text[n] == 'm' && *(const DWORD *)(text + n + 5) == 0x6B636F6C && is_start_menu((char *)p + n) && count < 16)
                        names[count++] = (char *)p + n;
                }
                else for (n = 0; n < size / 4; n++) for (i = 0; i < count; i++) if (block[n] == (DWORD)names[i] && (BYTE *)(names) != p + n * 4)
                {
                    Window *w = (Window *)(p + n * 4), seen;
                    if (!copy(w, &seen, sizeof seen) || seen.rect[3] != 480 || seen.items < 1 || seen.items > 8) continue;
                    windows++;
                    say("Start screen: a window with the name at %lX", (DWORD)w);
                    fix_start_menu(w);
                }
            }
        }
    }
    say("Start screen: searched memory in %lu ms. Names %d, windows %d.", GetTickCount() - begin, count, windows);
}

static void fix_start_screen(void)
{
    static DWORD last, first, searches;
    DWORD now = GetTickCount();
    int i, used = 0, found = 0;
    if (now - last < 50) return;
    last = now;
    if (!first) first = now;
    for (i = 0; i < 850; i++)
    {
        Window *menu = (Window *)(MENUS + i * 400);
        if (menu->items < 1 || menu->rect[2] <= 0) continue;
        used++;
        if (is_start_menu(menu->name) && fix_start_menu(menu)) found++;
    }
    if (!found && !start_count && searches < 3 && now - first > 6000 * (searches + 1))
    {
        searches++;
        say("Start screen: not in the list of %d menus.", used);
        search_start_menu();
    }
}

typedef struct Setting
{
    const char *name, *text;
    DWORD hash, flags, type;
    BYTE changed, loaded, unused[2];
    union { float number; BYTE on; const char *string; DWORD raw[4]; } now, saved, reset, other;
    float low, high;
    DWORD unused2[2];
    struct Setting *next;
    DWORD unused3;
} Setting;
typedef char setting_layout[sizeof(Setting) == 0x70 && offsetof(Setting, now) == 0x18 && offsetof(Setting, saved) == 0x28 && offsetof(Setting, low) == 0x58 ? 1 : -1];

#define SETTINGS      ((Setting *)0x2621BF0)
#define SETTING_COUNT (*(volatile LONG *)0x261CBD4)
#define SETTING_LIST  ((Setting *volatile *)0x261CBE8)
#define SETTING_MAX   0x1000

enum { SWITCH = 0, NUMBER = 1, STRING = 7, COLOR = 8 };

static float wanted_fov(void)
{
    float fov = CodUltrawide.fov;
    return fov >= 65.0f && fov <= 105.0f ? fov : 0.0f;
}

static BOOL is_setting(const Setting *s, const char *name, DWORD type, float low, float high)
{
    char text[32];
    int n = lstrlenA(name) + 1;
    if (s < SETTINGS || s >= SETTINGS + SETTING_MAX || ((DWORD)s - (DWORD)SETTINGS) % sizeof(Setting)) return FALSE;
    if (s->type != type || !copy(s->name, text, n) || text[n - 1] || lstrcmpA(text, name)) return FALSE;
    return type != NUMBER || (s->low == low && s->high == high);
}

#define FOV_NOW   ((Setting *volatile *)0x2FF6888)
#define FOV_START ((Setting *volatile *)0x2FF669C)
#define FOV_GUN   ((Setting *volatile *)0x2FF6784)
#define ZOMBIES   ((Setting *volatile *)0x243FDD4)
#define ARCADE    ((Setting *volatile *)0x247FDE8)
#define ZOOMED    45.0f

static Setting *level, *real_now, *real_start, *real_gun;
static Setting view_now, view_start, view_gun;

static BOOL find_settings(void)
{
    static DWORD last;
    DWORD now = GetTickCount();
    LONG i, count;
    Setting *a = *FOV_NOW, *b = *FOV_START, *c = *FOV_GUN;
    if (a != &view_now && a != real_now) { if (!is_setting(a, "cg_fov", NUMBER, 1.0f, 160.0f)) return FALSE; real_now = a; }
    if (b != &view_start && b != real_start) { if (!is_setting(b, "cg_fov_default", NUMBER, 65.0f, 80.0f)) return FALSE; real_start = b; }
    if (c != &view_gun && c != real_gun) { if (!is_setting(c, "cg_fovCompMax", NUMBER, 1.0f, 160.0f)) return FALSE; real_gun = c; }
    if (!real_now || !real_start || !real_gun) return FALSE;
    if (level) return TRUE;
    if (last && now - last < 200) return FALSE;
    last = now | 1;
    if (!is_setting(*ZOMBIES, "zombiemode", SWITCH, 0, 0) || !is_setting(*ARCADE, "zombietron", SWITCH, 0, 0)) return FALSE;
    count = SETTING_COUNT;
    if (count > SETTING_MAX) return FALSE;
    for (i = 0; i < count; i++) if (is_setting(SETTING_LIST[i], "mapname", STRING, 0, 0)) { level = SETTING_LIST[i]; return TRUE; }
    return FALSE;
}

static BOOL in_campaign(void)
{
    const char *name = level->now.string;
    char map[64];
    int n;
    if ((*ZOMBIES)->now.on || (*ARCADE)->now.on) return FALSE;
    for (n = 0; n < 63; n++) if (!copy(name + n, map + n, 1)) return FALSE; else if (!map[n]) break;
    map[n] = 0;
    return n && (n < 8 || lstrcmpA(map + n - 8, "frontend"));
}

#define SIDES      ((Setting *volatile *)0x2FF67E8)
#define STATE      ((volatile DWORD *)0x2910164)
#define IN_LEVEL   10
#define ANY_COLOR  0x00FFFFFF
#define NEAR_BLACK 0x00010000

static void darken_sides(void)
{
    static Setting *known;
    static LONG own_color;
    static BOOL changed;
    static int notes;
    Setting *s = *SIDES;
    volatile LONG *color;
    LONG seen;
    if (!s) return;
    if (s != known)
    {
        if (!is_setting(s, "cg_defaultFadeScreenColor", COLOR, 0, 0)) return;
        known = s;
        changed = FALSE;
    }
    color = (volatile LONG *)&s->now.raw[0];
    seen = *color;
    if (*STATE < IN_LEVEL)
    {
        if (!(seen & ANY_COLOR) || (seen & ANY_COLOR) == NEAR_BLACK) return;
        if (InterlockedCompareExchange(color, (seen & ~ANY_COLOR) | NEAR_BLACK, seen) != seen) return;
        own_color = seen;
        changed = TRUE;
        if (notes < 50) { notes++; say("Loading movie: the sides had color %02X%02X%02X, now black.", seen & 255, seen >> 8 & 255, seen >> 16 & 255); }
    }
    else if (changed)
    {
        changed = FALSE;
        if ((seen & ANY_COLOR) == NEAR_BLACK) InterlockedCompareExchange(color, own_color, seen);
    }
}

static float widened(float number, float fov)
{
    if (number > 65.0f && number <= real_start->now.number) return fov;
    if (number <= ZOOMED) return number;
    if (number < 65.0f) return ZOOMED + (number - ZOOMED) * (fov - ZOOMED) / (65.0f - ZOOMED);
    return number > fov ? number : fov;
}

static volatile LONG fov_busy;

static BOOL swap(float *place, float from, float to)
{
    LONG a = *(LONG *)&from, b = *(LONG *)&to;
    return InterlockedCompareExchange((volatile LONG *)place, b, a) == a;
}

static void adjust_fov(void)
{
    static BOOL on;
    static int notes;
    static float shown, script;
    float fov = wanted_fov(), seen;
    if (!active || fov == 0 || InterlockedExchange(&fov_busy, 1)) return;
    if (find_settings())
    {
        if (in_campaign())
        {
            if (*FOV_NOW != &view_now)
            {
                view_now = *real_now;
                script = real_now->now.number;
                view_now.now.number = shown = widened(script, fov);
            }
            else
            {
                seen = view_now.now.number;
                if (seen != shown) swap(&real_now->now.number, script, seen == fov ? real_start->now.number : seen);
                script = real_now->now.number;
                shown = widened(script, fov);
                if (seen != shown && !swap(&view_now.now.number, seen, shown)) shown = seen;
            }
            if (*FOV_START != &view_start) { view_start = *real_start; view_start.now.number = fov; }
            if (*FOV_GUN != &view_gun) { view_gun = *real_gun; view_gun.now.number = fov + 20.0f; }
            MemoryBarrier();
            if (*FOV_NOW != &view_now) *FOV_NOW = &view_now;
            if (*FOV_START != &view_start) *FOV_START = &view_start;
            if (*FOV_GUN != &view_gun) *FOV_GUN = &view_gun;
            if (!on && notes < 50) { notes++; say("FOV set to %d in a campaign level.", (int)(fov + 0.5f)); }
            on = TRUE;
        }
        else if (on)
        {
            on = FALSE;
            if (*FOV_NOW == &view_now) *FOV_NOW = real_now;
            if (*FOV_START == &view_start) *FOV_START = real_start;
            if (*FOV_GUN == &view_gun) *FOV_GUN = real_gun;
            if (notes < 50) { notes++; say("FOV back to the game's own number outside the campaign."); }
        }
    }
    InterlockedExchange(&fov_busy, 0);
}

DWORD WINAPI XInputGetState(DWORD index, void *state)
{
    if (!frames) { frames = 1; say("First controller check by the game."); }
    adjust_hud("frame");
    adjust_fov();
    return pass_get_state(index, state);
}

static void explain(void)
{
    int i;
    say("HUD not moved. Screen %ld x %ld, full-screen record %d x %d", SCREEN[0], SCREEN[1], (int)FULL[VIEW], (int)FULL[VIEW + 1]);
    for (i = 0; i < FIELDS; i += 6)
    {
        const volatile DWORD *a = (const volatile DWORD *)HUD + i, *b = (const volatile DWORD *)FULL + i;
        say("  fields %d on: HUD %08lX %08lX %08lX %08lX %08lX %08lX, full %08lX %08lX %08lX %08lX %08lX %08lX", i,
            a[0], a[1], a[2], a[3], a[4], a[5], b[0], b[1], b[2], b[3], b[4], b[5]);
    }
}

static DWORD WINAPI watch(void *unused)
{
    DWORD ready = 0;
    BOOL explained = FALSE;
    (void)unused;
    while (active)
    {
        Sleep(8);
        adjust_hud("watch");
        darken_sides();
        if (*READY) fix_start_screen();
        if (moved || explained || !*READY) continue;
        if (!ready) ready = GetTickCount() | 1;
        else if (GetTickCount() - ready > 10000) { explained = TRUE; explain(); }
    }
    return 0;
}

static DWORD WINAPI follow_fov(void *unused)
{
    (void)unused;
    while (active)
    {
        Sleep(8);
        adjust_fov();
    }
    return 0;
}

static BOOL supported(void)
{
    BYTE *base = (BYTE *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS32 *nt;
    if (base != (BYTE *)BASE) return FALSE;
    nt = (IMAGE_NT_HEADERS32 *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == STAMP && nt->OptionalHeader.SizeOfImage == IMAGE;
}

static BOOL set_ratio(DWORD wanted)
{
    DWORD old, unused;
    if (!VirtualProtect((void *)RATIO, 4, PAGE_READWRITE, &old)) return FALSE;
    *RATIO = wanted;
    VirtualProtect((void *)RATIO, 4, old, &unused);
    return *RATIO == wanted;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void *process_exit)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DWORD wanted = *(volatile DWORD *)&CodUltrawide.ratio;
        own = self;
        started = GetTickCount();
        DisableThreadLibraryCalls(self);
        if (!supported()) return TRUE;
        open_log();
        say("Black Ops ultrawide, version 0.8.1. Ratio x 1000 = %d, FOV %d", (int)(CodUltrawide.ratio * 1000.0f), (int)(wanted_fov() + 0.5f));
        read_borderless();
        watch_borderless();
        if (*RATIO != STOCK)
            say("BlackOps.exe is already edited (0x%08lX). Nothing was changed. Reopen the installer.", *RATIO);
        else if (!set_ratio(wanted))
            say("The ratio could not be set. Nothing else was changed.");
        else
        {
            HANDLE thread;
            say("Ratio set.");
            active = 1;
            thread = CreateThread(0, 0, watch, 0, 0, 0);
            if (thread) CloseHandle(thread);
            else say("No watcher thread. The HUD is still checked every frame.");
            thread = wanted_fov() ? CreateThread(0, 0, follow_fov, 0, 0, 0) : 0;
            if (thread) CloseHandle(thread);
        }
    }
    else if (reason == DLL_PROCESS_DETACH && process_exit) say("The game closed.");
    return TRUE;
}

BOOL WINAPI Unused1(void *a, DWORD b, void *c) { (void)a; (void)b; (void)c; return TRUE; }
