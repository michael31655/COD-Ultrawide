/* COD Ultrawide, Call of Duty (2003) and United Offensive test builds.
   This code sits between a game DLL (cgame or ui) and the engine. The game DLL sends every drawing
   request through one pointer, so the requests can be corrected here without changing game code.
   No imports, no C runtime. Addresses of the game DLL come from cg.h or ui.h (-include). */

#include "image.h"
typedef int (*sys_t)(int, ...);

/* Filled by the game DLL's dllEntry, whose store instruction is pointed here. */
sys_t g_sys = 0;
float g_w = 0, g_h = 0;     /* screen in real pixels */
float g_k = 1;              /* how much wider than 4:3 the screen is; 1 = leave everything alone */
float g_shift = 0;          /* extra x in pixels while an edge-anchored item is drawn */
static float g_bias = 0;    /* left edge of the centred 4:3 area */
static int g_raw = 0;       /* inside the crosshair/scope function: x is already right */
int g_ret = 0;

int text_draw(float x, float y, int font, float scale, const float *color, const char *s, float adjust, int limit, int style);
int text_draw_cursor(float x, float y, int font, float scale, const float *color, const char *s, int cursor, int ch, int limit, int style, int blink);
void text_font(const char *name, int size, void *info);
int msg_add(int kind, const char *s, int time, int width);
void msg_draw(int kind, int x, int y, float alpha);
void cross_begin(char *hand, char **weapons, const unsigned char *entities, int stride, int number, int center);
void cross_end(void);
int shot_skip(const char *command);
void text_nums(int n_width, int n_pic, int n_color, int n_shader);

#ifdef UI_H
#define MENU 1
#define WHITE h_white_image
#else
#define MENU 0
#define WHITE WHITE_SHADER
#endif

static float f(int v) { union { int i; float f; } u; u.i = v; return u.f; }
static int i(float v) { union { int i; float f; } u; u.f = v; return u.i; }

static void setup(int w, int h)
{
    g_w = w; g_h = h; g_k = 1; g_bias = 0;
    if (w > 0 && h > 0 && 3 * w > 4 * h + 8) {
        g_k = (3.0f * w) / (4.0f * h);
        g_bias = (g_w - g_w / g_k) * 0.5f;
    }
}

/* x and width of a picture, from the game's stretched pixels to correct ones. */
static void squeeze(int *x, int *w)
{
    float a = f(*x), b = f(*w);
    if (a <= 0.5f && a + b >= g_w - 0.5f) return;      /* fades and overlays: keep full width */
    *x = i(a / g_k + g_bias + g_shift);
    *w = i(b / g_k);
}

#ifdef N_SCENE
static float tan_half(float deg)
{
    float r, one;
    __asm__("fptan" : "=t"(one), "=u"(r) : "0"(deg * 0.00872664626f));
    return r;
}
static float atan2x(float t)
{
    float r;
    __asm__("fld1\n\tfpatan" : "=t"(r) : "0"(t) : "st(1)");
    return r * 114.591559f;
}

/* The game derives the vertical FOV from the real width, which crops a wide screen. Widen both so the
   4:3 vertical view is kept. The horizontal value left in the game's own copy stays the 4:3 one:
   mouse sensitivity and the crosshair code expect that. */
static void scene(int *live)
{
    static int last;
    int copy[20], n;
    for (n = 0; n < 20; n++) copy[n] = live[n];
    if (live[2] > live[3] && f(live[4]) > 1 && f(live[4]) < 170) {
        copy[4] = i(atan2x(g_k * tan_half(f(live[4]))));
        if (live[5] != last) last = live[5] = i(atan2x(g_k * tan_half(f(live[5]))));
        copy[5] = live[5];
    }
    g_ret = g_sys(N_SCENE, copy);
}
#endif

/* 1 = dealt with, the result is in g_ret. 0 = pass the request on unchanged. a[0] is the request number. */
__attribute__((used)) int route(int *a)
{
    int x, w;
    if (a[0] == N_GLCONFIG) {
        g_ret = g_sys(a[0], a[1]);
        setup(((int *)a[1])[0x84 / 4], ((int *)a[1])[0x88 / 4]);
#ifdef UI_H
        window_start(((int *)a[1])[0x84 / 4], ((int *)a[1])[0x88 / 4]);
#endif
        return 1;
    }
    if (a[0] == N_SHADER) {
        g_ret = g_sys(a[0], a[1], a[2]);
        image_name((const char *)a[1], g_ret, MENU);
        return 1;
    }
    if (a[0] == N_COLOR) { image_color((const float *)a[1]); return 0; }
    if (a[0] == N_FONT) {
        g_ret = g_sys(a[0], a[1], a[2], a[3], a[4]);
        text_nums(N_WIDTH, N_PIC, N_COLOR, N_SHADER);
        text_font((const char *)a[1], a[2], (void *)a[3]);
        return 1;
    }
#ifdef UI_H
    if (a[0] == N_PIC) window_later();
    if (g_k > 1 && a[0] == UI_MOVIE_PLACE) { g_ret = movie_place(a[1], a[2], a[3], a[4], a[5]); return 1; }
    if (g_k > 1 && a[0] == UI_MOVIE_DRAW) { g_ret = movie_draw(a[1]); return 1; }
#endif
#ifdef CGAME
    if (a[0] == N_COMMAND && shot_skip((const char *)a[2])) { g_ret = 0; return 1; }
#endif
    if (g_k <= 1) return 0;
    x = a[1]; w = a[3];
    switch (a[0]) {
    case N_PIC:
        if (!g_raw) {
            squeeze(&x, &w);
            if (x == a[1] && w == a[3] && f(x) <= 0.5f && f(x) + f(w) >= g_w - 0.5f && image_fits(a[9], WHITE, MENU)) {
                image_sides(a[2], a[4], WHITE, N_PIC, N_COLOR, MENU);
                x = i(g_bias); w = i(g_w / g_k);
            }
        }
#ifdef WHITE_SHADER
        else if (a[9] == WHITE_SHADER) x = i(f(x) + g_bias);   /* bars given in 640x480 positions */
#endif
        g_ret = g_sys(a[0], x, a[2], w, a[4], a[5], a[6], a[7], a[8], a[9]);
        return 1;
#ifdef N_GRADIENT
    case N_GRADIENT:
        squeeze(&x, &w);
        g_ret = g_sys(a[0], x, a[2], w, a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11]);
        return 1;
#endif
#ifdef N_QUAD
    case N_QUAD: {
        float v[8]; int n;
        for (n = 0; n < 8; n++) v[n] = ((float *)a[1])[n];
        for (n = 0; n < 8; n += 2) v[n] = v[n] / g_k + g_bias + g_shift;
        g_ret = g_sys(a[0], v, a[2], a[3]);
        return 1; }
#endif
#ifdef N_SCENE
    case N_SCENE:
        scene((int *)a[1]);
        return 1;
#endif
#ifdef CGAME
    /* Messages, bold messages, subtitles. The lists are still drawn by the engine too: they hold what was left to it. */
    case 2: case 3:
        g_ret = 0;
        return msg_add(a[0] - 2, (const char *)a[1], 0, a[2]);
    case 4:
        g_ret = 0;
        return msg_add(2, (const char *)a[1], a[2], a[3]);
    case 0x1c: case 0x1d:
        msg_draw(a[0] - 0x1c, a[1], a[2], f(a[3]));
        return 0;
    case 0x1f:
        msg_draw(2, a[1], a[2], f(a[3]));
        return 0;
#endif
    case N_TEXT:
        g_ret = 0;
        image_color(0); /* text always ends with the engine's white */
        return text_draw(f(a[1]), f(a[2]), a[3], f(a[4]), (float *)a[5], (const char *)a[6], f(a[7]), a[8], a[9]);
    case N_TEXTCUR:
        g_ret = 0;
        image_color(0);
        return text_draw_cursor(f(a[1]), f(a[2]), a[3], f(a[4]), (float *)a[5], (const char *)a[6], a[7], a[8], a[9], a[10], a[11]);
    }
    return 0;
}

__asm__(
    ".globl _hook_sys\n_hook_sys:\n"
    "    leal 4(%esp), %eax\n"
    "    pushl %eax\n"
    "    call _route\n"
    "    addl $4, %esp\n"
    "    testl %eax, %eax\n"
    "    jz 1f\n"
    "    movl _g_ret, %eax\n"
    "    ret\n"
    "1:  jmp *_g_sys\n");

#ifdef CGAME
/* The crosshair and scope function works from the screen centre in real pixels. */
void crosshair(void)
{
    float old = XSCALE;
    cross_begin(WEAPON, WEAPONS, ENTITIES, 0x178, MOUNTED, 0xf0);
    XSCALE = old / g_k;
    g_raw = 1;
    CROSSHAIR();
    g_raw = 0;
    cross_end();
    XSCALE = old;
}

/* Border fill for a reduced view size. Already in real pixels. */
void tile_pic(int x, int y, int w, int h, int s1, int t1, int s2, int t2, int shader)
{
    g_sys(N_PIC, x, y, w, h, s1, t1, s2, t2, shader);
}

/* One HUD item. Items that belong to a screen edge keep their 4:3 distance to that edge. */
int owner_draw(int a, int b, int c, int d, int e, int g, int item, int j, int k, int l, int m, int n, int o, int p, int q)
{
    int r;
    if (g_k > 1) {
        if (item == 20 || (item >= 84 && item <= 91)) g_shift = -g_bias;                    /* compass, stance, tank */
        else if (item == 5 || item == 6 || item == 19 || item == 70 || item == 93
            || (item >= 79 && item <= 83)) g_shift = g_bias;                                /* ammo, weapon, health */
    }
    r = OWNER_DRAW(a, b, c, d, e, g, item, j, k, l, m, n, o, p, q);
    g_shift = 0;
    return r;
}
#endif
