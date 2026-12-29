/* Runs inside the menu DLL each time the game loads it: writes down what screen the game really has,
   and helps where the settings file could not. Shared by the COD1 and UO test builds; addresses are in ui.h. */
#include "ui.h"
extern int g_ret;

/* Filled in by the installer: the chosen size, and 1 for a borderless window. All 0 = do nothing but log. */
volatile struct { char tag[16]; int w, h, borderless; } uw_preset = { "COD-ULTRAWIDE-S", 0, 0, 0 };

typedef struct { int l, t, r, b; } Rect;
typedef struct { void *thing; Rect r; } Found;
static struct {
    int (__stdcall *EnumThreadWindows)(unsigned, int (__stdcall *)(void *, void *), void *);
    int (__stdcall *GetWindowRect)(void *, Rect *);
    int (__stdcall *GetClientRect)(void *, Rect *);
    int (__stdcall *IsWindowVisible)(void *);
    int (__stdcall *GetWindowLongA)(void *, int);
    int (__stdcall *SetWindowLongA)(void *, int, int);
    int (__stdcall *SetWindowPos)(void *, void *, int, int, int, int, unsigned);
    int (__stdcall *GetSystemMetrics)(int);
    int (__stdcall *EnumDisplaySettingsA)(const char *, unsigned, void *);
} u;
static int ready;
enum { POOL = 256 }; /* MB, as in Settings.cs. Enough for the largest mission and 7680x2160. */

static int value(const char *name)
{
    union { int i; float f; } v;
    v.i = g_sys(UI_VALUE, name);
    return (int)v.f;
}

static void digits(char *to, int v)
{
    char d[12]; int n = 0;
    do d[n++] = (char)('0' + v % 10); while ((v /= 10) > 0);
    while (n) *to++ = d[--n];
    *to = 0;
}

static void set(const char *name, int v)
{
    char s[14];
    if (v < 0) { s[0] = '-'; digits(s + 1, -v); } else digits(s, v);
    g_sys(UI_SET, name, s);
}

static int functions(void)
{
    static const char *const names[] = { "EnumThreadWindows", "GetWindowRect", "GetClientRect", "IsWindowVisible",
        "GetWindowLongA", "SetWindowLongA", "SetWindowPos", "GetSystemMetrics", "EnumDisplaySettingsA" };
    void *m = h_GetModuleHandleA("user32.dll");
    unsigned n;
    if (!m) return 0;
    for (n = 0; n < sizeof names / sizeof *names; n++)
        if (!(((void **)&u)[n] = h_GetProcAddress(m, names[n]))) return 0;
    return 1;
}

/* Windows draws a program that does not declare itself DPI aware enlarged, so at 125% a 5120 pixel
   window becomes 6400 and its right and bottom parts leave the screen. The installer's Windows setting
   prevents that from the start. This is the second line of defence. Returns 0 = was being enlarged. */
static int dpi(void)
{
    void *m = h_GetModuleHandleA("user32.dll");
    int (__stdcall *is)(void) = (int (__stdcall *)(void))h_GetProcAddress(m, "IsProcessDPIAware");
    int (__stdcall *make)(void) = (int (__stdcall *)(void))h_GetProcAddress(m, "SetProcessDPIAware");
    int width;
    if (!is || !make) return 1;
    if (is()) return 1;
    width = u.GetSystemMetrics(0);
    make();
    return width == u.GetSystemMetrics(0); /* at 100% nothing changes */
}

static int __stdcall each(void *window, void *arg)
{
    Found *best = arg; Rect r;
    if (!u.IsWindowVisible(window) || !u.GetClientRect(window, &r)) return 1;
    if (!best->thing || r.r * r.b > best->r.r * best->r.b) { best->thing = window; best->r = r; }
    return 1;
}

static void *game_window(void)
{
    unsigned (__stdcall *thread)(void) = (unsigned (__stdcall *)(void))h_GetProcAddress(h_GetModuleHandleA("kernel32.dll"), "GetCurrentThreadId");
    Found best = { 0, { 0, 0, 0, 0 } };
    if (thread) u.EnumThreadWindows(thread(), each, &best);
    return best.thing;
}

static void facts(void)
{
    static int mode[64];    /* DEVMODEA, 156 bytes */
    void *w = game_window(); Rect r;
    log_int("Desktop width", u.GetSystemMetrics(0));
    log_int("Desktop height", u.GetSystemMetrics(1));
    ((unsigned short *)mode)[18] = 156;
    if (u.EnumDisplaySettingsA(0, 0xffffffffu, mode)) {
        log_int("Display mode width", mode[27]); log_int("Display mode height", mode[28]); log_int("Refresh rate", mode[30]);
    }
    if (!w) { log_text("Game window not found"); return; }
    u.GetWindowRect(w, &r);
    log_int("Window left", r.l); log_int("Window top", r.t); log_int("Window width", r.r - r.l); log_int("Window height", r.b - r.t);
    u.GetClientRect(w, &r);
    log_int("Picture width", r.r); log_int("Picture height", r.b);
    log_int("Window has a frame", (u.GetWindowLongA(w, -16) & 0x00c00000) == 0x00c00000);
}

/* Windowed mode at the full screen size: take the frame off and cover the screen. */
static void borderless(int width, int height)
{
    void *w; int style;
    if (!uw_preset.borderless || value("r_fullscreen") || width != u.GetSystemMetrics(0) || height != u.GetSystemMetrics(1)) return;
    if (!(w = game_window())) return;
    style = u.GetWindowLongA(w, -16);
    u.SetWindowLongA(w, -16, (style & ~0x00cf0000) | (int)0x80000000);
    u.SetWindowPos(w, 0, 0, 0, width, height, 0x0020 | 0x0004 | 0x0010 | 0x0200); /* frame changed, keep order and focus */
    log_text("Frame removed");
}

/* The engine's memory pool in MB. The original 128 is too small for the picture it takes when the player
   saves at a high resolution. It is made once, at the start, so a new value counts from the next start.
   uw_pool keeps what this run really has; shot.c goes by that. */
static void pool(void)
{
    int now = value("com_hunkmegs");
    if (!value("uw_pool")) set("uw_pool", now > 0 ? now : 128);
    log_int("Memory pool", value("uw_pool"));
    if (uw_preset.w <= 0 || now <= 0 || now >= POOL) return;
    set("com_hunkmegs", POOL);
    log_int("Memory pool from the next start", POOL);
}

/* Called once, right after the menu DLL asks for the screen size. */
void window_start(int width, int height)
{
    int aware = 1;
    log_open();
    log_int("Game width", width); log_int("Game height", height);
    log_int("Wanted width", uw_preset.w); log_int("Wanted height", uw_preset.h); log_int("Borderless wanted", uw_preset.borderless);
    log_int("r_mode", value("r_mode")); log_int("r_fullscreen", value("r_fullscreen"));
    log_int("r_customwidth", value("r_customwidth")); log_int("r_customheight", value("r_customheight")); log_int("cg_fov", value("cg_fov"));
    pool();
    ready = functions();
    if (ready) {
        aware = dpi();
        log_int("Windows scaling was already off", aware);
        borderless(width, height);
        facts();
    }
    /* The settings file was missing or has been reset: the custom size is not ours. Set it and restart the
       video once. A video mode the player picked in the menu leaves the custom size alone, so it is kept. */
    if (uw_preset.w > 0 && uw_preset.h > 0 && !value("uw_tried")
        && (value("r_customwidth") != uw_preset.w || value("r_customheight") != uw_preset.h)) {
        log_text("Settings were not in place. Setting them and restarting the video once.");
        set("uw_tried", 1);
        set("r_customwidth", uw_preset.w); set("r_customheight", uw_preset.h); set("r_mode", -1);
        set("r_fullscreen", !uw_preset.borderless);
        set("r_ignorehwgamma", 1);
        g_sys(UI_EXEC, 2, "vid_restart;");
    } else if (!aware && uw_preset.w > 0 && value("r_mode") == -1 && !value("uw_tried")) {
        /* The window was made while Windows was still enlarging it. Make it again. */
        log_text("Windows scaling was on. Restarting the video once.");
        set("uw_tried", 1);
        g_sys(UI_EXEC, 2, "vid_restart;");
    }
}

/* Called for menu pictures. Looks again after a few seconds, when the window has settled. */
void window_later(void)
{
    static unsigned first; static int done;
    unsigned (__stdcall *ticks)(void), now;
    if (done || !ready) return;
    ticks = (unsigned (__stdcall *)(void))h_GetProcAddress(h_GetModuleHandleA("kernel32.dll"), "GetTickCount");
    if (!ticks) { done = 1; return; }
    now = ticks();
    if (!first) { first = now | 1; return; }
    if (now - first < 5000) return;
    done = 1;
    log_text("After 5 seconds in the menu:");
    facts();
}
