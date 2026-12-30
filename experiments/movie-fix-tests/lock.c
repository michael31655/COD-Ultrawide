#include <windows.h>
extern BYTE pool[];
#define MENUS pool
#include "xinput1_3.c"
BYTE pool[850 * 400];
static BYTE store[4096], name[] = "main_lockout"; static void *list[4];
static DWORD at(const char *s) { DWORD v = 0; for (s += 2; *s; s++) v = v * 16 + (*s <= '9' ? *s - '0' : *s - 'a' + 10); return v; }
static void show(const char *t, Window *w) { say("%s style %d rect %d %d %d %d picture %lX motion %lX fore %d back %d %d %d %d", t, w->style, (int)w->rect[0], (int)w->rect[1], (int)w->rect[2], (int)w->rect[3], (DWORD)w->picture, (DWORD)w->motion, (int)(w->fore[0]*100), (int)w->back[0], (int)w->back[1], (int)w->back[2], (int)w->back[3]); }
void __stdcall start(void)
{
    static const char *where[5] = WHERE; int i, k; DWORD n;
    HANDLE f = CreateFileA("lock-data.bin", GENERIC_READ, 1, 0, OPEN_EXISTING, 0, 0); static BYTE d[0x1000]; BOOL (WINAPI *rd)(HANDLE, void *, DWORD, DWORD *, void *) = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "ReadFile");
    rd(f, d, 0x1000, &n, 0); logfile = (HANDLE)((HANDLE (WINAPI *)(DWORD))GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetStdHandle"))((DWORD)-11); CodUltrawide.ratio = 3.5555556f; started = GetTickCount();
#ifdef HIDDEN
    BYTE *place = pool + 600 * 400 + 200;
#else
    BYTE *place = pool + 7 * 400;
#endif
    for (k = 0; k < 400; k++) place[k] = d[at(where[0]) - START + k];
    for (i = 0; i < 4; i++) { list[i] = store + i * 0x1d0; for (k = 0; k < 0x1d0; k++) store[i * 0x1d0 + k] = d[at(where[i + 1]) - START + k]; }
    {
        Window *m = (Window *)place, *fog = (Window *)(store + 2 * 0x1d0);
        void (WINAPI *sleep)(DWORD) = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "Sleep");
        m->name = (char *)name; m->picture = (void *)0x1234; *(void **)(place + 0x188) = list;
        for (k = 0; k < 400; k++) pool[9 * 400 + k] = place[k];
        ((Window *)(pool + 9 * 400))->name = "main_lockouts";
        fog->rect[0] = -431.5f;
#ifdef HIDDEN
        n = GetTickCount(); while (!start_count && GetTickCount() - n < 9000) { sleep(8); fix_start_screen(); }
#else
        fix_start_screen();
#endif
        show("menu", m); for (i = 0; i < 4; i++) show(list[i] == (void *)fog ? "item was fog" : "item", list[i]);
        show("other", (Window *)(pool + 9 * 400));
        fog->rect[0] = -99; sleep(80); fix_start_screen(); say("moved once more: x now %d", (int)fog->rect[0]);
        k = lines; n = start_count; for (i = 0; i < 20; i++) { sleep(55); fix_start_screen(); }
        say("%s: 20 more checks, menus %d, fog x %d, first item is the picture %d", start_count == (int)n && list[0] == (void *)fog && fog->picture == (void *)0x1234 && !m->picture && ((Window *)(pool + 9 * 400))->picture ? "PASS" : "FAIL", start_count, (int)fog->rect[0], list[0] == (void *)fog);
    }
    ((void (WINAPI *)(UINT))GetProcAddress(GetModuleHandleA("kernel32.dll"), "ExitProcess"))(0);
}
