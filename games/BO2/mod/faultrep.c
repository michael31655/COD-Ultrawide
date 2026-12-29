/* TEST BUILD, not released. Black Ops II (2012) campaign ultrawide mod file.
   Built as a 32-bit faultrep.dll and placed beside t6sp.exe by the installer. The game loads
   this name itself and uses only ReportFault, which is passed on to Windows. d3d11.dll and
   dxgi.dll stay free for ReShade.

   Only stored numbers are changed: the 16:9 ratio, and the position and size of two things the
   game's scripts place wrongly on a wide screen, movies and the mission title. The EXE is not
   edited and no game code is changed, in the file or in memory. */
#include <windows.h>
#include <timeapi.h>

/* The installer finds this tag and stores the selected ratio directly after it. */
__declspec(dllexport) volatile struct { char tag[20]; float ratio; } CodUltrawide =
    { "COD-ULTRAWIDE-BO2", 16.0f / 9.0f };

/* ---- Steam build 26246181 of t6sp.exe. Any other program is left alone. ---- */
#define BASE   0x400000
#define STAMP  0x6ADF0AE4
#define IMAGE  0x3D50000
#define DATA   0xB32000
#define DATA_SIZE 0x35ABC64
#define RATIO  ((volatile DWORD *)0xB26A60) /* followed by 16:10 and 4:3 */
#define STOCK  0x3FE38E39                   /* exact bits of 16:9 */

/* Code bytes as stored in the EXE: first, middle and last. Steam's startup replaces them with
   the real code after its own checks. All must have changed before anything is written. */
static const struct { DWORD at, stored[4]; } samples[3] = {
    { 0x401000, { 0x427BA5B3, 0x608478C3, 0xA9DABE22, 0x52057BD4 } },
    { 0x6F4000, { 0x979D909C, 0x83489C7A, 0x4FCD2468, 0xDE2A2EE7 } },
    { 0x9E7530, { 0x2D715F1C, 0x84A6B0FE, 0x50A7C3D7, 0x4DB912D1 } },
};

/* ---- Log ---- */

static HANDLE logfile = INVALID_HANDLE_VALUE;
static DWORD started;
static char line[1200];
static int used;

static void add(const char *format, ...)
{
    va_list args;
    if (used > 1000) return; /* one piece never exceeds 200 characters */
    va_start(args, format);
    used += wvsprintfA(line + used, format, args);
    va_end(args);
}
static void begin(void) { used = 0; add("%lu ms  ", GetTickCount() - started); }
static void end(void)
{
    DWORD done;
    line[used++] = '\r'; line[used++] = '\n';
    if (logfile != INVALID_HANDLE_VALUE) WriteFile(logfile, line, used, &done, 0);
}
static void say(const char *text) { begin(); add("%s", text); end(); }

/* Small whole numbers are sizes or counts. Everything else is shown as a decimal number. */
static void add_value(DWORD bits)
{
    float v = *(float *)&bits;
    DWORD whole, part;
    if (bits < 0x10000) { add(" %lu", bits); return; }
    if (!(v > -1.0e6f && v < 1.0e6f) || (v > -1.0e-4f && v < 1.0e-4f)) { add(" 0x%08lX", bits); return; }
    if (v < 0) { add(" -"); v = -v; } else add(" ");
    whole = (DWORD)(LONG)v;
    part = (DWORD)(LONG)((v - (float)(LONG)whole) * 1000000.0f + 0.5f);
    if (part > 999999) { whole++; part = 0; }
    add("%lu.%06lu", whole, part);
}

static void open_log(HINSTANCE own)
{
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(own, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    while (n && path[n - 1] != '\\') n--;
    lstrcpyA(path + n, "COD-Ultrawide-BO2.log");
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (logfile != INVALID_HANDLE_VALUE) return;
    /* Steam can restart the game while the first process still holds the log. */
    wsprintfA(path + n, "COD-Ultrawide-BO2-%lu.log", GetCurrentProcessId());
    logfile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

/* ---- Reading and writing the game's own variables ----
   Everything below looks at the game's writable data only, which is always readable. A value is
   changed only when a whole group of numbers matches what the game's scripts calculate for the
   selected ratio. At 16:9 nothing matches and nothing is changed. */

#define D(a) ((volatile DWORD *)(a))
#define V(a) ((volatile float *)(a))
#define ROOT     0x03077B18 /* first of the game's screen elements */
#define SIZE     0x148      /* bytes in one element */
#define ELEMENTS 2048
#define LOADING_HASH 0x752B8F54 /* "r_loadingScreen", which the scripts set to 1 for a full-screen movie */
/* Parts of an element, counted in numbers of 4 bytes */
enum { WINDOW = 4, LEFT, TOP, RIGHT, BOTTOM, VECTORS, PARENT = 50, NEXT = 52, CHILD = 53, PIXELS = 68 };

static float aspect, unit;        /* selected ratio, and screen pixels per script unit */
static float movie_top, movie_low; /* where the scripts put the top of a movie: above the screen */
static float width, height;       /* picture in pixels */
static DWORD loading, loading_since; /* the setting's record, and when it was switched on */
static BOOL movie_seen;           /* during this loading screen */
static int dumps, movie_writes;

static BOOL same_place(float a, float b) { float d = a - b; return d < 0.05f && d > -0.05f; }
static BOOL element(DWORD at) { return at >= ROOT && at < ROOT + ELEMENTS * SIZE && (at - ROOT) % SIZE == 0; }

static void numbers(const char *label, DWORD at, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (i % 41 == 0) { if (i) end(); begin(); add("    %s 0x%08lX+%03X:", label, at, i * 4); }
        add_value(D(at)[i]);
    }
    end();
}
static void dump(const char *label, DWORD at) { if (dumps++ < 150) numbers(label, at, SIZE / 4); }

/* Elements that were changed are written to the log again later, to show whether it lasted. */
static struct { DWORD at, next; int left; } follow[8];
static void remember(DWORD at)
{
    int i, slot = 0;
    for (i = 0; i < 8; i++) { if (follow[i].at == at) { slot = i; break; } if (!follow[i].left) slot = i; }
    follow[slot].at = at; follow[slot].next = GetTickCount() + 1000; follow[slot].left = 4;
}
static void follow_up(void)
{
    int i;
    for (i = 0; i < 8; i++)
        if (follow[i].left && (LONG)(GetTickCount() - follow[i].next) >= 0)
        { follow[i].left--; follow[i].next += 2500; dump("later", follow[i].at); }
}

/* Movies before and between missions. The scripts keep the full width and let the top and bottom
   run off the screen. This keeps the full height instead and centres the picture. */
static void fix_movie(DWORD at)
{
    volatile float *e = V(at), *p = e + PIXELS;
    float side = (720.0f * aspect - 1280.0f) / 2;
    if (!movie_seen) { say("  Movie found."); dump("before", at); }
    e[LEFT] = side; e[RIGHT] = -side; e[TOP] = 0; e[BOTTOM] = 0;
    if (same_place(p[0], 0) && p[1] < -1 && same_place(p[2], width) && same_place(p[3], height - p[1]))
    { p[0] = side * unit; p[2] = width - side * unit; p[1] = 0; p[3] = height; }
    if (!movie_seen) { dump("after", at); remember(at); }
    movie_seen = TRUE; movie_writes++;
}

/* Mission title at the bottom left: strips that copy lines of text from a hidden picture. Above a
   ratio of 2 the game reads them at the wrong height and too narrow. While a strip is animated the
   game keeps rebuilding it from two saved states, so those need the same change. */
static int title_lines(volatile float *e) /* where the strip's top and bottom line numbers are, or 0 */
{
    int i;
    for (i = VECTORS; i + 3 < PARENT; i++)
        if (e[i] == 1.5f && e[i + 2] == 1.0f && e[i + 1] > 0 && e[i + 3] > e[i + 1] && e[i + 3] < 512) return i;
    return 0;
}
static BOOL fix_strip(volatile float *e)
{
    const float is = 1024.0f * 1.5f / 720.0f / aspect, want = 1024.0f * 1.5f / 720.0f / 2, right = 25 + 480 * aspect;
    BOOL changed = FALSE;
    int i, at = title_lines(e);
    float y0, y1;
    if (!at) return FALSE; /* not filled in yet, or not a title */
    y0 = e[at + 1]; y1 = e[at + 3];
    if (!same_place(e[TOP], y0 - 10)) return FALSE;
    for (i = VECTORS; i + 3 < PARENT; i++)
        if (same_place(e[i + 1], y0 * is) && same_place(e[i + 3], y1 * is)) { e[i + 1] = y0 * want; e[i + 3] = y1 * want; changed = TRUE; }
    if (same_place(e[RIGHT], 25 + 1024)) { e[RIGHT] = right; changed = TRUE; }
    return changed;
}
static void fix_title(DWORD at)
{
    static int logged;
    static DWORD last;
    volatile float *e = V(at), *p = e + PIXELS;
    int i;
    if (GetTickCount() - last > 20000) logged = 0;
    last = GetTickCount();
    for (i = 58; i <= 59; i++) /* the saved states */
    {
        DWORD state = D(at)[i];
        if (state >= DATA && state < DATA + DATA_SIZE - SIZE && !(state & 3) && V(state)[LEFT] == 25) fix_strip(V(state));
    }
    if (!fix_strip(e)) return;
    if (same_place(p[0], 25 * unit) && same_place(p[2], (25 + 1024) * unit)) p[2] = (25 + 480 * aspect) * unit;
    if (logged++ < 8) { dump("title after", at); remember(at); }
}

/* Movies inside a mission use a script HUD element of 640 by (480 x ratio / 16:9) instead. */
static struct { DWORD at; int size; } huds[8];
static int hud_count;
static DWORD tall; /* height the scripts calculate, in units of 480 to the screen */

static int hud_size(DWORD at, DWORD end_of_data) /* finds width and height, stored as one number or as two */
{
    int i;
    for (i = 2; i < 33 && at + i * 4 + 8 <= end_of_data; i++)
    {
        DWORD v = D(at)[i], n = D(at)[i + 1];
        if ((v & 0xFFFF) == 640 && (v >> 16) + 1 - tall < 3) return i;
        if (v == 640 && n + 1 - tall < 3) return -i;
    }
    return 0;
}
static void fix_hud(DWORD at, int size)
{
    DWORD w = (DWORD)(LONG)(640.0f * 16 / 9 / aspect + 0.5f);
    V(at)[0] = (float)(LONG)(640 - w) / 2; V(at)[1] = 0;
    if (size > 0) D(at)[size] = w | 480 << 16; else { D(at)[-size] = w; D(at)[-size + 1] = 480; }
}
static void find_huds(void)
{
    DWORD p, last = (DATA + DATA_SIZE) & ~3u, from;
    float high = (480.0f - (float)(LONG)(tall - 1)) / 2 + 0.01f, low = high - 1.02f; /* one unit of rounding either way */
    int size;
    for (p = DATA; p + 8 < last; p += 4)
    {
        float y;
        if (D(p)[0] & 0x7FFFFFFF) continue;
        y = V(p)[1];
        if (!(y < high && y > low) || !(size = hud_size(p, last))) continue;
        from = p;
        if (dumps++ < 100) { say("  Mission movie found."); numbers("before", from, 41); }
        fix_hud(p, size);
        if (dumps < 100) numbers("after", from, 41);
        if (hud_count < 8) { huds[hud_count].at = p; huds[hud_count++].size = size; }
        movie_seen = TRUE;
    }
}

static void find_loading(void)
{
    DWORD p;
    for (p = DATA; p < DATA + DATA_SIZE - 32 && !loading; p += 4)
        if (D(p)[2] == LOADING_HASH && D(p)[1] > 0x9EF000 && D(p)[1] < DATA && D(p)[4] < 16) loading = p; /* its name is stored elsewhere */
    if (loading) numbers("r_loadingScreen", loading, 12);
}

/* When a movie or title is on screen but not recognised, the log has to say what was there. */
static void explain_movie(void)
{
    DWORD at; int i, shown = 0;
    say("  A loading screen is open and no movie was recognised.");
    for (i = 0; i < ELEMENTS && shown < 6; i++)
    {
        at = ROOT + i * SIZE;
        if (element(D(at)[PARENT]) && V(at)[LEFT] == 0 && V(at)[RIGHT] == 0 && V(at)[TOP] != 0) { shown++; dump("unknown", at); }
    }
}

/* One quick look, about a hundred times a second */
static void look(void)
{
    static const short tries[] = { 0, 100, 300, 700, 1200, 2000, 3000 };
    static int tried, title_dumps;
    static DWORD title_since;
    static BOOL explained;
    DWORD at, now = GetTickCount(), child, container = 0, title = 0;
    BOOL on = loading && *(volatile BYTE *)(loading + 0x18);
    int i;
    for (at = ROOT; at < ROOT + ELEMENTS * SIZE; at += SIZE)
    {
        volatile float *e = V(at);
        if (movie_top < -2 && e[TOP] > movie_top - 0.05f && e[TOP] < movie_low + 0.05f && same_place(e[BOTTOM], -e[TOP]) && e[LEFT] == 0 && e[RIGHT] == 0
            && element(D(at)[PARENT])) fix_movie(at); /* closed ones keep their numbers but have no parent */
        if (aspect > 2.01f && e[LEFT] == 25 && (same_place(e[RIGHT], 25 + 1024) || same_place(e[RIGHT], 25 + 480 * aspect))) { title = at; fix_title(at); }
        if (D(at)[WINDOW] == 4 && element(child = D(at)[NEXT]) && V(child)[TOP] == -250) container = child;
    }
    if (title || !container || !element(child = D(container)[CHILD])) title_since = 0;
    else if (!title_since) title_since = now ? now : 1;
    else if (now - title_since > 1500 && title_dumps < 2)
    {
        title_dumps++; title_since = 0;
        say("  A mission title is open and was not recognised.");
        for (i = 0; i < 5 && element(child); i++, child = D(child)[NEXT]) dump("title", child);
    }
    follow_up();
    if (!on && loading_since) { begin(); add("Closed again. The movie was put in place %d times.", movie_writes); end(); }
    if (!on) { loading_since = 0; movie_writes = 0; tried = 0; hud_count = 0; movie_seen = explained = FALSE; return; }
    if (!loading_since) { loading_since = now ? now : 1; say("Loading screen or movie opened."); }
    if (movie_top >= -2) return;
    if (tried < 7 && now - loading_since >= (DWORD)tries[tried] && (hud_count || !movie_seen)) { tried++; find_huds(); }
    for (i = 0; i < hud_count; i++)
        if (hud_size(huds[i].at, DATA + DATA_SIZE) == huds[i].size) fix_hud(huds[i].at, huds[i].size); /* the scripts set the size a second time for some movies */
    if (!movie_seen && !explained && now - loading_since > 4000) { explained = TRUE; explain_movie(); }
}

/* ---- Game window ---- */

typedef struct { LONG w, h, style; } View;

static BOOL CALLBACK each_window(HWND window, LPARAM result)
{
    View *v = (View *)result;
    DWORD process = 0;
    RECT r;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId() && IsWindowVisible(window) && GetClientRect(window, &r)
        && r.right <= 32768 && r.bottom <= 32768 && r.right * r.bottom > v->w * v->h)
    { v->w = r.right; v->h = r.bottom; v->style = GetWindowLongA(window, GWL_STYLE); }
    return TRUE;
}
static BOOL same(const View *a, const View *b) { return a->w == b->w && a->h == b->h && a->style == b->style; }

static void watch(DWORD wanted)
{
    View logged = { 0, 0, 0 }, pending = { 0, 0, 0 }, now;
    int changes = 0, searches = 0;
    BOOL warned = FALSE;
    DWORD last = GetTickCount();
    aspect = *(float *)&wanted;
    /* 9/16 is what the game was seen to use. A public copy of the script shows it as 0.56. */
    movie_top = (720.0f - 720.0f * aspect * 0.5625f) / 2; movie_low = (720.0f - 720.0f * aspect * 0.56f) / 2;
    tall = (DWORD)(LONG)(480.0f * aspect * 0.5625f + 0.01f);
    for (;;)
    {
        Sleep(8);
        if (unit > 0) look();
        if (GetTickCount() - last < 1000) continue;
        last = GetTickCount();
        if (!warned && *RATIO != wanted) { warned = TRUE; say("The game put a different ratio back."); }
        now.w = now.h = now.style = 0;
        EnumWindows(each_window, (LPARAM)&now);
        if (!same(&now, &pending)) { pending = now; continue; } /* wait until it has settled */
        if (now.w < 640 || now.h < 400) continue;
        if (!loading && searches < 30) { searches++; find_loading(); }
        width = (float)now.w; height = (float)now.h; unit = height / 720.0f;
        if (same(&now, &logged) || changes >= 12) continue;
        changes++; logged = now;
        begin(); add("Game window %ld x %ld, style 0x%08lX, screen as the game sees it %d x %d", now.w, now.h, now.style,
            GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)); end();
        numbers("first element", ROOT, 13);
    }
}

/* ---- Main work ---- */

static BOOL supported(void)
{
    BYTE *base = (BYTE *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS32 *nt;
    if (base != (BYTE *)BASE) return FALSE;
    nt = (IMAGE_NT_HEADERS32 *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == STAMP && nt->OptionalHeader.SizeOfImage == IMAGE;
}

static BOOL unpacked(void)
{
    int s, i;
    for (s = 0; s < 3; s++)
    {
        const volatile DWORD *memory = (const volatile DWORD *)samples[s].at;
        for (i = 0; i < 4 && memory[i] == samples[s].stored[i]; i++) { }
        if (i == 4) return FALSE;
    }
    return TRUE;
}

static BOOL set_ratio(DWORD wanted)
{
    DWORD old, unused;
    if (!VirtualProtect((void *)RATIO, 4, PAGE_READWRITE, &old)) return FALSE;
    *RATIO = wanted;
    VirtualProtect((void *)RATIO, 4, old, &unused);
    return *RATIO == wanted;
}

static DWORD WINAPI work(void *own)
{
    DWORD wanted = *(volatile DWORD *)&CodUltrawide.ratio;
    BOOL ready;
    (void)own;
    begin(); add("Black Ops II ultrawide, DLL test build 4. Selected ratio"); add_value(wanted); end();
    timeBeginPeriod(1); /* so that Sleep(1) is one millisecond, not sixteen */
    while (!(ready = unpacked()) && GetTickCount() - started <= 120000) Sleep(1);
    if (!ready) { timeEndPeriod(1); say("The game did not finish starting within two minutes. Nothing was changed."); return 0; }
    /* Write first, log afterwards. The renderer reads the ratio soon after this. */
    if (RATIO[0] != STOCK || RATIO[1] != 0x3FCCCCCD || RATIO[2] != 0x3FAAAAAB)
    {
        timeEndPeriod(1);
        begin(); add("Unexpected values at the ratio: 0x%08lX 0x%08lX 0x%08lX. Nothing was changed.", RATIO[0], RATIO[1], RATIO[2]); end();
        return 0;
    }
    ready = set_ratio(wanted);
    timeEndPeriod(1);
    if (!ready) { say("The ratio could not be set."); return 0; }
    say("Ratio set.");
    watch(wanted);
    return 0;
}

/* ---- Passed on to the Windows copy, loaded on first use ---- */

static void *windows(const char *name)
{
    char path[MAX_PATH + 16];
    HMODULE library;
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    if (!n || n >= MAX_PATH) return 0;
    lstrcpyA(path + n, "\\faultrep.dll");
    library = LoadLibraryA(path);
    return library ? (void *)GetProcAddress(library, name) : 0;
}

int WINAPI ReportFault(void *exception, DWORD options)
{
    int (WINAPI *report)(void *, DWORD) = windows("ReportFault");
    return report ? report(exception, options) : 3; /* frrvErr */
}

/* The game does not use this one, but parts of Windows import it and would find this file.
   Its arguments are undocumented, so the stack is handed over untouched. */
static void *WINAPI __attribute__((used)) core_hang(void) { return windows("ReportCoreHang"); }
__attribute__((naked)) void ReportCoreHang(void) { __asm__("call _core_hang@0\n\tjmp *%eax"); }

BOOL WINAPI DllEntry(HINSTANCE self, DWORD reason, void *process_exit)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        started = GetTickCount();
        DisableThreadLibraryCalls(self);
        if (supported()) /* otherwise only pass ReportFault on, without a log */
        {
            HANDLE thread;
            open_log(self);
            thread = CreateThread(0, 0, work, 0, 0, 0);
            if (thread) CloseHandle(thread);
        }
    }
    else if (reason == DLL_PROCESS_DETACH && process_exit && supported())
    {
        char text[80]; /* the worker's line buffer may be half full */
        DWORD done, n = wsprintfA(text, "%lu ms  The game closed. Steam's log has the exit code.\r\n", GetTickCount() - started);
        if (logfile != INVALID_HANDLE_VALUE) WriteFile(logfile, text, n, &done, 0);
    }
    return TRUE;
}
