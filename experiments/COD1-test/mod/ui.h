/* uix86.dll, Call of Duty (2003), SHA-256 DD073804... , image base 0x40000000. The h_ symbols are
   addresses inside the game DLL, supplied by build.py. */
#ifndef UI_H
#define UI_H
#define N_SHADER 0x1a
#define N_COLOR 0x22
#define N_PIC 0x23
#define N_GLCONFIG 0x33
#define N_FONT 0x36
#define N_WIDTH 0x37
#define N_TEXT 0x39
#define N_TEXTCUR 0x3a

#define LOG_NAME "COD-Ultrawide-COD1.log"
#define LOG_TITLE "Call of Duty (2003) ultrawide, test build 2"

typedef int (*Sys)(int, ...);
extern Sys g_sys; /* the engine */
enum { UI_SET = 7, UI_VALUE = 8, UI_STRING = 9, UI_EXEC = 0x10 }; /* set(name, value), value(name), string(name, to, size), exec(2, text) */

/* The game DLL's own import slots. */
extern void *(__stdcall *h_GetModuleHandleA)(const char *);
extern void *(__stdcall *h_GetProcAddress)(void *, const char *);

/* A menu item that steps through a list of values. */
#define ITEM_CVAR 0x118
#define ITEM_DATA 0x254
extern int h_float_list(void *item, int handle);

int float_list(void *item, int handle);
void log_open(void);
void log_text(const char *s);
void log_int(const char *name, int value);
void window_start(int width, int height);
void window_later(void);
#endif
