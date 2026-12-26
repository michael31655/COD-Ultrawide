#include <windows.h>
extern BYTE pool[];
#define MENUS pool
#include "xinput1_3.c"
BYTE pool[850 * 400];
static BYTE store[4096], name[] = "main_lockout"; static void *list[4];
static DWORD at(const char *s) { DWORD v = 0; for (s += 2; *s; s++) v = v * 16 + (*s <= '9' ? *s - '0' : *s - 'a' + 10); return v; }
static void show(const char *t, Window *w) { say("%s style %d rect %d %d %d %d picture %lX motion %lX fore %d", t, w->style, (int)w->rect[0], (int)w->rect[1], (int)w->rect[2], (int)w->rect[3], (DWORD)w->picture, (DWORD)w->motion, (int)(w->fore[0]*100)); }
void __stdcall start(void)
{
    static const char *where[5] = { "0x74b82", "0x75059", "0x75295", "0x753fa", "0x75725" }; int i, k; DWORD n;
    HANDLE f = CreateFileA("bo1.bin", GENERIC_READ, 1, 0, OPEN_EXISTING, 0, 0); static BYTE d[0x1000]; BOOL (WINAPI *rd)(HANDLE, void *, DWORD, DWORD *, void *) = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "ReadFile");
    rd(f, d, 0x1000, &n, 0); logfile = (HANDLE)((HANDLE (WINAPI *)(DWORD))GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetStdHandle"))((DWORD)-11); CodUltrawide.ratio = 3.5555556f;
    for (k = 0; k < 400; k++) pool[7 * 400 + k] = d[at(where[0]) - 0x74b00 + k];
    for (i = 0; i < 4; i++) { list[i] = store + i * 0x1d0; for (k = 0; k < 0x1d0; k++) store[i * 0x1d0 + k] = d[at(where[i + 1]) - 0x74b00 + k]; }
    { Window *m = (Window *)(pool + 7 * 400); m->name = (char *)name; m->picture = (void *)0x1234; *(void **)((BYTE *)m + 0x188) = list;
      /* same head, wrong name: must stay */ for (k = 0; k < 400; k++) pool[9 * 400 + k] = pool[7 * 400 + k]; ((Window *)(pool + 9 * 400))->name = "main_lockouts";
      fix_start_screen(); show("menu", m); for (i = 0; i < 4; i++) show(list[i] == store + 2 * 0x1d0 ? "item was fog" : "item", list[i]); show("other", (Window *)(pool + 9 * 400)); fix_start_screen(); say("second call done, lines %d", lines);
      n = GetTickCount(); for (i = 0; i < 100000; i++) fix_start_screen(); say("100000 calls took %lu ms", GetTickCount() - n); }
    ((void (WINAPI *)(UINT))GetProcAddress(GetModuleHandleA("kernel32.dll"), "ExitProcess"))(0);
}
