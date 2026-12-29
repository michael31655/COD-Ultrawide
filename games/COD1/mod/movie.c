/* Movies. Runs inside the menu DLL. Shared by Call of Duty (2003) and United Offensive; addresses are in ui.h.

   On any screen wider than 4:3 the engine fills the whole screen with black first, unless a mission is
   running. It hands that black over as an ordinary picture, and pictures of the same image are collected
   and drawn together. A movie is drawn at once, so the waiting black lands on top of it: sound, no picture.
   Right after the black the engine asks the menu DLL whether a menu covers the screen. Here one picture of
   another image and without any size is drawn at that moment. That sends the black off before the movie. */
#include "ui.h"
extern float g_w, g_h, g_k;

static int bits(float v) { union { float f; int i; } u; u.f = v; return u.i; }

static void pic(float x, float w, float h, int image)
{
    g_sys(UI_PIC, bits(x), 0, bits(w), bits(h), 0, 0, bits(1), bits(1), image);
}

static void flush(void) { pic(0, 0, 0, h_other_image); }

/* The movies are made for a full 4:3 screen. Positions are in the engine's 640x480 units, whole numbers. */
static int box(void) { return 2 * (int)(320 / g_k + 0.5f); }

/* ---- The engine's own note of the movie it plays. Layout checked in the data of both games. ---- */
#define NAME ((const char *)MOVIE_SLOT)
#define BY_ITSELF (*(volatile int *)(MOVIE_SLOT + 0x124)) /* 1 = started by the engine, 0 = shown by a menu */
#define TARGET (*(volatile int *)(MOVIE_SLOT + 0x14c))    /* the picture it should be at */
static int usable;      /* 0 = not looked yet, 1 = may be read and written, -1 = no */
static char playing;
static unsigned begun, looked, tries;
static unsigned (__stdcall *ticks)(void);
static int (__stdcall *keys)(unsigned char *);
static unsigned char before[256], after[256];

/* 1 = a movie's name stands there, 2 = one in the older format. Of a finished movie only the first letter is gone. */
static int named(int finished)
{
    const char *s = NAME;
    int n = 1;
    if (!usable) {
        void *k = h_GetModuleHandleA("kernel32.dll");
        int (__stdcall *bad)(void *, unsigned) = (int (__stdcall *)(void *, unsigned))h_GetProcAddress(k, "IsBadWritePtr");
        ticks = (unsigned (__stdcall *)(void))h_GetProcAddress(k, "GetTickCount");
        keys = (int (__stdcall *)(unsigned char *))h_GetProcAddress(h_GetModuleHandleA("user32.dll"), "GetKeyboardState");
        usable = bad && ticks && !bad((void *)MOVIE_SLOT, 0x150) ? 1 : -1;
    }
    if (usable < 0 || (finished ? s[0] != 0 : (s[0] | 32) != 'v')) return 0;
    if ((s[1] | 32) != 'i' || (s[2] | 32) != 'd' || (s[3] | 32) != 'e' || (s[4] | 32) != 'o') return 0;
    while (n < 64 && s[n]) n++;
    if (n < 10 || n == 64 || s[n - 4] != '.') return 0;
    if ((s[n - 3] | 32) == 'r' && (s[n - 2] | 32) == 'o' && (s[n - 1] | 32) == 'q') return 2;
    return (s[n - 3] | 32) == 'b' && (s[n - 2] | 32) == 'i' && (s[n - 1] | 32) == 'k';
}

static int movie(void) { return named(0); }

/* Brightest color found on a few points of the picture that is on the screen now. */
static int bright(float from, float to)
{
    void *m = h_GetModuleHandleA("opengl32.dll");
    void (__stdcall *get)(unsigned, int *) = (void (__stdcall *)(unsigned, int *))h_GetProcAddress(m, "glGetIntegerv");
    void (__stdcall *from_buffer)(unsigned) = (void (__stdcall *)(unsigned))h_GetProcAddress(m, "glReadBuffer");
    void (__stdcall *pixels)(int, int, int, int, unsigned, unsigned, void *) =
        (void (__stdcall *)(int, int, int, int, unsigned, unsigned, void *))h_GetProcAddress(m, "glReadPixels");
    unsigned char c[4];
    int old = 0x0405, best = 0, n, k;
    if (!m || !get || !from_buffer || !pixels) return -1;
    get(0x0c02, &old);
    from_buffer(0x0404); /* the front */
    for (n = 1; n < 10; n++) {
        c[0] = c[1] = c[2] = c[3] = 0;
        pixels((int)(from + (to - from) * n / 10), (int)(g_h * (n % 3 + 1) / 4), 1, 1, 0x1908, 0x1401, c);
        for (k = 0; k < 3; k++) if (c[k] > best) best = c[k];
    }
    from_buffer(old);
    return best;
}

static void over(void)
{
    int n, pressed = 0;
    if (!playing) return;
    playing = 0;
    log_int("Movie over after milliseconds", (int)(ticks() - begun));
    /* Windows flips a mark for every press, so this also shows one that is over again. Which key is not kept. */
    if (!keys || !keys(after)) return;
    for (n = 1; n < 256; n++) if (before[n] != after[n]) pressed = 1;
    log_int("A key or button was pressed meanwhile", pressed);
}

static void begin(void)
{
    over();
    playing = 1; begun = looked = ticks(); tries = 0;
    if (keys) keys(before);
    log_text("");
    log_text(NAME);
}

static void watch(void)
{
    unsigned now;
    float side;
    if (!movie()) { over(); return; }
    if (!playing) begin();
    now = ticks();
    if (tries >= 40 || now - looked < 250) return;
    looked = now; tries++;
    side = (g_w - g_w / g_k) / 2;
    if (bright(side, g_w - side) < 40) {
        if (tries == 40) log_text("Movie not seen on the screen");
        return;
    }
    tries = 40;
    log_int("Movie seen after milliseconds", (int)(now - begun));
    if (g_k > 1) { log_int("Brightest point on the left side", bright(0, side - 8)); log_int("On the right side", bright(g_w - side + 8, g_w)); }
}

/* In place of the menu DLL's answer to "does a menu cover the screen?". Asked for every picture. */
int full_screen(void)
{
    int r = h_full_screen();
    if (g_k > 1) {
        flush();
        if (movie() && BY_ITSELF == 1) g_sys(UI_MOVIE_PLACE, 0, 320 - box() / 2, 0, box(), 480);
    }
    if (named(1) == 2) TARGET = 0; /* a second chance, see set_menu */
    watch();
    return r;
}

/* In place of the menu DLL's "open this menu". The engine closes all menus with 0 when it starts a movie,
   before it reads the file. It forgets to clear how far the previous movie had come, and on a fast PC the
   next one then rushes to that point: a short movie is over at once, a long one starts in the middle. */
int set_menu(int command, int menu)
{
    if (menu == 0 && movie()) {
        if (movie() == 2) TARGET = 0;
        begin();
    }
    return h_set_menu(command, menu);
}

/* A movie shown by a menu. Full width ones get the 4:3 shape and black sides. */
static char whole;
int movie_place(int handle, int x, int y, int w, int h)
{
    whole = x <= 0 && x + w >= 640;
    if (whole) { x = 320 - box() / 2; w = box(); }
    else { x = (int)(320 + (x - 320) / g_k); w = (int)(w / g_k); }
    return g_sys(UI_MOVIE_PLACE, handle, x, y, w, h);
}

int movie_draw(int handle)
{
    static const float black[4] = { 0, 0, 0, 1 };
    if (whole) {
        float edge = (float)(320 - box() / 2) * g_w / 640;
        g_sys(UI_COLOR, black);
        pic(0, edge, g_h, h_white_image);
        pic(g_w - edge, edge, g_h, h_white_image);
        g_sys(UI_COLOR, 0);
    }
    flush();
    return g_sys(UI_MOVIE_DRAW, handle);
}
