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
#define LOG_TITLE "Call of Duty (2003) ultrawide, build 8"

typedef int (*Sys)(int, ...);
extern Sys g_sys;
enum { UI_SET = 7, UI_VALUE = 8, UI_STRING = 9, UI_EXEC = 0x10 };

extern void *(__stdcall *h_GetModuleHandleA)(const char *);
extern void *(__stdcall *h_GetProcAddress)(void *, const char *);

#define ITEM_CVAR 0x118
#define ITEM_DATA 0x254
extern int h_float_list(void *item, int handle);

enum { UI_COLOR = 0x22, UI_PIC = 0x23, UI_MOVIE_DRAW = 0x4f, UI_MOVIE_PLACE = 0x50 };
#define MOVIE_SLOT 0x0086a4a8
extern int h_white_image, h_other_image;
extern int h_full_screen(void);
extern int h_set_menu(int command, int menu);
int movie_place(int handle, int x, int y, int w, int h);
int movie_draw(int handle);

int float_list(void *item, int handle);
void log_open(void);
void log_text(const char *s);
void log_int(const char *name, int value);
void window_start(int width, int height);
void window_later(void);
#endif
