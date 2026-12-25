/* The Video Mode entry and the text log. Shared by the COD1 and UO test builds; game addresses are in ui.h.
   No imports and no CRT: Windows functions come from the import slots the game DLL already has. */
#include "ui.h"

/* ---- Video Mode list ---- */

static int same(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

static char *number(char *to, int value)
{
    char digits[12];
    int n = 0;
    unsigned v = value < 0 ? 0u - (unsigned)value : (unsigned)value;
    if (value < 0) *to++ = '-';
    do digits[n++] = (char)('0' + v % 10); while (v /= 10);
    while (n) *to++ = digits[--n];
    *to = 0;
    return to;
}

static int cvar_int(const char *name)
{
    union { int i; float f; } v;
    v.i = g_sys(UI_VALUE, name);
    return (int)v.f;
}

/* Runs in place of the reader for "cvarFloatList { "name" value ... }". The list itself comes from the
   game's own menu file. This adds one entry to Video Mode: r_mode -1, the size in r_customwidth and
   r_customheight. The menu's own Apply does the rest. */
int float_list(void *item, int handle)
{
    static char label[24];
    struct { const char *name[32]; const char *text[32]; float value[32]; int count, is_text; } *list;
    const char *cvar;
    char *p;
    int i, w, h, r = h_float_list(item, handle);
    if (!r) return r;
    cvar = *(const char **)((char *)item + ITEM_CVAR);
    list = *(void **)((char *)item + ITEM_DATA);
    if (!cvar || !list || !same(cvar, "ui_r_mode") || list->is_text || list->count < 1 || list->count >= 32) return r;
    for (i = 0; i < list->count; i++) if (list->value[i] == -1) return r;
    w = cvar_int("r_customwidth");
    h = cvar_int("r_customheight");
    if (w < 320 || h < 200 || w > 16384 || h > 16384) return r;
    p = number(label, w);
    *p++ = '*'; /* as in the game's own "2048*1536" */
    number(p, h);
    list->name[list->count] = label;
    list->value[list->count++] = -1;
    return r;
}

/* ---- Log beside the EXE ---- */

typedef void *(__stdcall *CreateFileFn)(const char *, unsigned, unsigned, void *, unsigned, unsigned, void *);
typedef int (__stdcall *WriteFileFn)(void *, const void *, unsigned, unsigned *, void *);
typedef int (__stdcall *CloseHandleFn)(void *);
typedef unsigned (__stdcall *FileNameFn)(void *, char *, unsigned);
typedef unsigned (__stdcall *GetEnvFn)(const char *, char *, unsigned);
typedef int (__stdcall *SetEnvFn)(const char *, const char *);
typedef void (__stdcall *LocalTimeFn)(unsigned short *);

static char path[300];  /* empty: no log */
static int writes;
static CreateFileFn create_file;
static WriteFileFn write_file;
static CloseHandleFn close_handle;

static void put(const char *s, int fresh)
{
    void *f;
    unsigned n = 0, done;
    if (!path[0] || writes++ >= 400) return;
    while (s[n]) n++;
    /* Append only, readable by others meanwhile. 2 = always a new file, 4 = open or create. */
    f = create_file(path, 4, 3, 0, fresh ? 2 : 4, 0x80, 0);
    if (f == (void *)-1) { path[0] = 0; return; }
    write_file(f, s, n, &done, 0);
    close_handle(f);
}

/* The game reloads this DLL when the video mode changes. A mark in the process's own environment tells
   that apart from a new start, so one start gives one log. */
void log_open(void)
{
    void *k = h_GetModuleHandleA("kernel32.dll");
    FileNameFn file_name;
    GetEnvFn get_env;
    SetEnvFn set_env;
    LocalTimeFn local_time;
    char mark[4], line[40], *p = line;
    unsigned short t[8];
    unsigned n, i;
    int again;
    path[0] = 0;
    writes = 0;
    if (!k) return;
    create_file = (CreateFileFn)h_GetProcAddress(k, "CreateFileA");
    write_file = (WriteFileFn)h_GetProcAddress(k, "WriteFile");
    close_handle = (CloseHandleFn)h_GetProcAddress(k, "CloseHandle");
    file_name = (FileNameFn)h_GetProcAddress(k, "GetModuleFileNameA");
    get_env = (GetEnvFn)h_GetProcAddress(k, "GetEnvironmentVariableA");
    set_env = (SetEnvFn)h_GetProcAddress(k, "SetEnvironmentVariableA");
    local_time = (LocalTimeFn)h_GetProcAddress(k, "GetLocalTime");
    if (!create_file || !write_file || !close_handle || !file_name || !get_env || !set_env || !local_time) return;
    n = file_name(0, path, sizeof path - sizeof LOG_NAME);
    if (!n || n >= sizeof path - sizeof LOG_NAME) { path[0] = 0; return; }
    while (n && path[n - 1] != '\\') n--;
    if (!n) { path[0] = 0; return; }
    for (i = 0; i < sizeof LOG_NAME; i++) path[n + i] = LOG_NAME[i];

    again = get_env(LOG_NAME, mark, sizeof mark) != 0;
    if (!again) set_env(LOG_NAME, "1");
    put(again ? "\r\nVideo restarted " : LOG_TITLE "\r\nGame started ", !again);
    local_time(t);
    for (i = 0; i < 7; i++) {
        if (i == 2) continue; /* day of the week */
        if (t[i] < 10) *p++ = '0';
        p = number(p, t[i]);
        *p++ = i < 1 || i == 1 ? '-' : i == 3 ? ' ' : i < 6 ? ':' : '\r';
    }
    *p++ = '\n';
    *p = 0;
    put(line, 0);
}

void log_text(const char *s)
{
    put(s, 0);
    put("\r\n", 0);
}

void log_int(const char *name, int value)
{
    char s[14];
    number(s, value);
    put(name, 0);
    put(" = ", 0);
    log_text(s);
}
