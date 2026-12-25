/* TEST BUILD, not released. Black Ops II (2012) campaign ultrawide mod file.
   Built as a 32-bit faultrep.dll and placed beside t6sp.exe by the installer. The game loads
   this name itself and uses only ReportFault, which is passed on to Windows. d3d11.dll and
   dxgi.dll stay free for ReShade.

   One stored number is changed: the 16:9 ratio. The EXE is not edited and no game code is
   changed, in the file or in memory. Everything else here only reads, for the log. */
#include <windows.h>
#include <timeapi.h>

/* The installer finds this tag and stores the selected ratio directly after it. */
__declspec(dllexport) volatile struct { char tag[20]; float ratio; } CodUltrawide =
    { "COD-ULTRAWIDE-BO2", 16.0f / 9.0f };

/* ---- Steam build 26246181 of t6sp.exe. Any other program is left alone. ---- */
#define BASE   0x400000
#define STAMP  0x6ADF0AE4
#define IMAGE  0x3D50000
#define CODE   0x401000
#define CODE_SIZE 0x5E6545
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

/* ---- Reading. ReadProcessMemory on ourselves cannot fault. ---- */

#define CHUNK 0x10000
static DWORD buffer[CHUNK / 4 + 4];

static BOOL read(DWORD at, void *out, DWORD n)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (void *)at, out, n, &got) && got == n;
}

static void neighbours(DWORD at, int before, int count)
{
    DWORD v;
    begin(); add("    from 0x%08lX:", at - before * 4);
    for (at -= before * 4; count--; at += 4) { if (read(at, &v, 4)) add_value(v); else add(" ?"); }
    end();
}

/* Lists places in the game's data where value a is directly followed by b, or by anything. */
static void find(const char *label, DWORD a, DWORD b, BOOL any)
{
    DWORD at[40], found = 0, skipped = 0, shown = 0, p, n, i;
    for (p = DATA; p < DATA + DATA_SIZE; p += CHUNK)
    {
        n = DATA + DATA_SIZE - p; if (n > CHUNK) n = CHUNK;
        n &= ~3u;
        if (!read(p, buffer, n + 4) && !read(p, buffer, n)) { skipped++; continue; }
        for (i = 0; i < n / 4; i++)
            if (buffer[i] == a && (any || buffer[i + 1] == b)) { if (found < 40) at[found] = p + i * 4; found++; }
    }
    begin(); add("  %s: %lu", label, found); if (skipped) add(", unreadable blocks %lu", skipped); end();
    for (i = 0; i < found && i < 40; i++)
        if (at[i] + 8 > shown) { neighbours(at[i], 20, 40); shown = at[i] + 80; } /* not already on the last line */
}

/* The game's own settings. Each one starts with the address of its name. */
static void settings(void)
{
    static const struct { const char *name; DWORD at; } list[] = {
        { "r_aspectRatio", 0xB1E5C4 }, { "r_aspectRatioWindow", 0xB1E5EC }, { "r_fullscreen", 0xB1A9E8 },
        { "r_mode", 0xB200C8 }, { "wideScreen", 0xA4FA38 }, { "cg_fov", 0xA77574 }, { "ui_safearea", 0xA1E02C },
        { "safeArea_horizontal", 0xA1E0A4 }, { "safeArea_vertical", 0xA1E058 },
        { "safeAreaTweakable_horizontal", 0xA41A24 }, { "safeAreaTweakable_vertical", 0xA41A08 },
    };
    int i;
    for (i = 0; i < (int)(sizeof list / sizeof list[0]); i++) find(list[i].name, list[i].at, 0, TRUE);
}

/* How many instructions name the ratio's address. Shows whether the game uses it. */
static void users(void)
{
    static BYTE bytes[CHUNK + 4];
    DWORD p, n, i, found = 0, skipped = 0, at[8];
    for (p = CODE; p < CODE + CODE_SIZE - 4; p += CHUNK)
    {
        n = CODE + CODE_SIZE - 3 - p; if (n > CHUNK) n = CHUNK;
        if (!read(p, bytes, n + 3)) { skipped++; continue; }
        for (i = 0; i < n; i++)
            if (*(DWORD *)(bytes + i) == (DWORD)RATIO) { if (found < 8) at[found] = p + i; found++; }
    }
    begin(); add("  code references to the ratio: %lu", found);
    for (i = 0; i < found && i < 8; i++) add(" 0x%08lX", at[i]);
    if (skipped) add(", unreadable blocks %lu", skipped);
    end();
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
    int second, changes = 0;
    BOOL warned = FALSE, again;
    float w, h, ratio;
    /* The game places its HUD again when a mission loads, so one look at the menu is not enough. */
    static const short later[] = { 45, 180, 480, 900, 1500 };
    int next = 0;
    for (second = 0; second < 1800; second++)
    {
        Sleep(1000);
        if (!warned && *RATIO != wanted) { warned = TRUE; say("The game put a different ratio back."); }
        now.w = now.h = now.style = 0;
        EnumWindows(each_window, (LPARAM)&now);
        if (!same(&now, &pending)) { pending = now; continue; } /* wait until it has settled */
        if (now.w < 640 || now.h < 400) continue;
        again = next < 5 && second >= later[next];
        if (again) next++;
        else if (same(&now, &logged) || changes >= 12) continue;
        else changes++;
        logged = now;
        w = (float)now.w; h = (float)now.h; ratio = w / h;
        begin(); add("Game window %ld x %ld, style 0x%08lX, ratio", now.w, now.h, now.style); add_value(*(DWORD *)&ratio);
        add(", screen as the game sees it %d x %d", GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)); end();
        find("size pairs in game data", now.w, now.h, FALSE);
        find("size pairs stored as decimals", *(DWORD *)&w, *(DWORD *)&h, FALSE);
        find("window ratio in game data", *(DWORD *)&ratio, 0, TRUE);
        find("16:9 in game data", STOCK, 0, TRUE);
        settings();
        say("  done");
    }
    say("Finished watching.");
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
    begin(); add("Black Ops II ultrawide, DLL test build 2. Selected ratio"); add_value(wanted); end();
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
    find("16:9 already copied into game data", STOCK, 0, TRUE); /* more than none could mean the write was too late */
    users();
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
