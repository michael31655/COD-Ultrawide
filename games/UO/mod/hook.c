/* United Offensive (2004) campaign, wide screens. Sits between a game DLL and the engine: every
   drawing call of uo_cgamex86.dll and uo_uix86.dll goes through one function pointer, and this
   replaces it. K is how much wider than 4:3 the screen is. At 4:3 or narrower nothing changes.
   Built twice by build.py: -DCG for uo_cgamex86.dll, -DUI for uo_uix86.dll. The h_ symbols are
   addresses inside the game DLL, supplied by build.py. No imports and no CRT. */
#include "image.h"
#ifdef UI
#include "ui.h"
#else
typedef int (*Sys)(int, ...);
#endif
Sys g_sys;
float g_w, g_h, g_k = 1, g_shift;
int g_ret;
static float side; /* width of the area beside the 4:3 picture, in pixels */

extern Sys h_sysptr;
int msg_add(int kind, const char *s, int time, int width);
void msg_draw(int kind, int x, int y, float alpha);
void cross_begin(char *hand, char **weapons, const unsigned char *entities, int stride, int number, int center);
void cross_end(void);
int shot_skip(const char *command);
void text_nums(int width, int pic, int color, int shader);
void text_font(const char *name, int size, void *info);
int text_draw(float x, float y, int font, float scale, const float *color, const char *s, float adjust, int limit, int style);
int text_draw_cursor(float x, float y, int font, float scale, const float *color, const char *s, int cursor, int ch, int limit, int style, int blink);

#ifdef CG
enum { CONFIG = 0x50, COLOR = 0x4a, PIC = 0x4b, GRADIENT = 0x4c, TURNED = 0x4d, QUAD = 0x4e, TEXT = 0x37, CURSOR = 0x38,
       WIDTH = 0x35, FONT = 0x34, SHADER = 0x31, SCENE = 0x47,
       COMMAND = 0xfb }; /* console command: 0, text */
#else
enum { CONFIG = 0x33, COLOR = 0x22, PIC = 0x23, TEXT = 0x39, CURSOR = 0x3a, WIDTH = 0x37, FONT = 0x36, SHADER = 0x1a };
#endif
#ifdef CG
extern int h_white; /* the solid color image */
enum { MENU = 0 };
#define WHITE h_white
#else
enum { MENU = 1 };
#define WHITE h_white_image
#endif

typedef union { int i; float f; void *p; } Arg;

static void config(const char *c) /* the engine just filled in its screen description */
{
    int w = *(const int *)(c + 0x84), h = *(const int *)(c + 0x88);
    if (w <= 0 || h <= 0) return;
    g_w = (float)w;
    g_h = (float)h;
    g_k = w * 3 > h * 4 ? g_w * 3 / (g_h * 4) : 1;
    side = (g_w - g_w / g_k) / 2;
}

#ifdef CG
extern float h_scale_x;             /* pixels per 640-unit, horizontally */
extern char *h_weapon, **h_weapons; /* the weapon in hand, all weapons */
extern unsigned char h_entities[];  /* the byte at 3 of each entry is its weapon */
extern int h_mounted;               /* the entry of the mounted gun in use */
extern char h_view[];               /* the player's view, also used for the sky */
extern void h_crosshair(void), h_weapon_select(void);
extern int h_objectives(void);
extern void h_owner_draw(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
static int raw;                     /* the crosshair and scope code is already working in even pixels */

typedef struct { int x, y, w, h; float fov_x, fov_y; int rest[14]; } Scene;

static float widen(float fov) /* degrees */
{
    float r;
    __asm__("fmuls %2\n\tfptan\n\tfstp %%st(0)\n\tfmuls %3\n\tfld1\n\tfpatan\n\tfmuls %4"
            : "=t"(r) : "0"(fov), "m"((const float){ 0.00872664626f }), "m"(g_k), "m"((const float){ 114.591559f }));
    return r;
}

/* The engine gets the wide view. The game DLL keeps its own 4:3 horizontal angle for the crosshair,
   for finding screen positions and for mouse speed, and gets the matching vertical angle. */
static int scene(Scene *live)
{
    static float done; /* a view drawn twice must not be widened twice */
    Scene s = *live;
    if ((char *)live == h_view && s.w * 3 > s.h * 4) {
        s.fov_x = widen(s.fov_x);
        if (s.fov_y != done) live->fov_y = done = widen(s.fov_y);
        s.fov_y = done;
    }
    return g_sys(SCENE, &s);
}


void w_crosshair(void)
{
    float old = h_scale_x;
    cross_begin(h_weapon, h_weapons, h_entities, 0x188, h_mounted, 0x110);
    h_scale_x = old / g_k;
    raw = 1;
    h_crosshair();
    raw = 0;
    h_scale_x = old;
    cross_end();
}

void w_weapon_select(void)
{
    g_shift = side;
    h_weapon_select();
    g_shift = 0;
}

int w_objectives(void) /* the list at the top left */
{
    int r;
    g_shift = -side;
    r = h_objectives();
    g_shift = 0;
    return r;
}

/* HUD items keep their distance to the screen edge they belong to. */
void w_owner_draw(int x, int y, int w, int h, int tx, int ty, int id, int a, int b, int c, int d, int e, int f, int g, int i)
{
    if (id == 20 || (id >= 84 && id <= 91)) g_shift = -side;
    else if (id == 5 || id == 6 || id == 19 || id == 70 || (id >= 79 && id <= 83) || id == 93) g_shift = side;
    h_owner_draw(x, y, w, h, tx, ty, id, a, b, c, d, e, f, g, i);
    g_shift = 0;
}
#endif

static void place(Arg *a) /* a[1] = left, a[3] = width, in pixels of the stretched picture */
{
    float x = a[1].f, w = a[3].f;
    if (x <= .5f && x + w >= g_w - .5f) return; /* fades and the like still cover the screen */
    a[1].f = g_w / 2 + (x - g_w / 2) / g_k + g_shift;
    /* Thin frame lines stay at least one pixel wide. */
    if (w > 1) a[3].f = w / g_k > 1 ? w / g_k : 1;
}

/* Returns 1 with the result in g_ret, or 0 to pass the call on unchanged. */
int hook_c(Arg *a)
{
    Arg n[12];
    int i, count;
    switch (a[0].i) {
    case CONFIG:
        g_ret = g_sys(CONFIG, a[1].p);
        config(a[1].p);
#ifdef UI
        /* The menu DLL asks once, when it starts and before it reads the menu files. */
        window_start((int)g_w, (int)g_h);
#endif
        return 1;
    case SHADER:
        g_ret = g_sys(SHADER, a[1].p, a[2].i);
        image_name(a[1].p, g_ret, MENU);
        return 1;
    case COLOR:
        image_color(a[1].p);
        return 0;
    case FONT:
        g_ret = g_sys(FONT, a[1].p, a[2].i, a[3].p, a[4].i);
        text_font(a[1].p, a[2].i, a[3].p);
        return 1;
    }
#ifdef UI
    if (a[0].i == PIC) window_later();
    if (g_k > 1.001f && a[0].i == UI_MOVIE_PLACE) { g_ret = movie_place(a[1].i, a[2].i, a[3].i, a[4].i, a[5].i); return 1; }
    if (g_k > 1.001f && a[0].i == UI_MOVIE_DRAW) { g_ret = movie_draw(a[1].i); return 1; }
#endif
#ifdef CG
    if (a[0].i == COMMAND && shot_skip(a[2].p)) { g_ret = 0; return 1; }
#endif
    if (g_k <= 1.001f) return 0;
    switch (a[0].i) {
#ifdef CG
    /* Messages, bold messages, subtitles. The lists are still drawn by the engine too: they hold what was left to it. */
    case 2: case 3:
        g_ret = 0;
        return msg_add(a[0].i - 2, a[1].p, 0, a[2].i);
    case 4:
        g_ret = 0;
        return msg_add(2, a[1].p, a[2].i, a[3].i);
    case 0x1c: case 0x1d:
        msg_draw(a[0].i - 0x1c, a[1].i, a[2].i, a[3].f);
        return 0;
    case 0x1f:
        msg_draw(2, a[1].i, a[2].i, a[3].f);
        return 0;
#endif
    case TEXT:
        g_ret = 0;
        image_color(0); /* text always ends with the engine's white */
        return text_draw(a[1].f, a[2].f, a[3].i, a[4].f, a[5].p, a[6].p, a[7].f, a[8].i, a[9].i);
    case CURSOR:
        g_ret = 0;
        image_color(0);
        return text_draw_cursor(a[1].f, a[2].f, a[3].i, a[4].f, a[5].p, a[6].p, a[7].i, a[8].i, a[9].i, a[10].i, 1);
    case PIC:
#ifdef CG
        if (raw && a[9].i != h_white) return 0;
        /* fall through */
    case GRADIENT:
    case TURNED:
        if (raw && a[0].i != PIC) return 0;
#endif
        count = a[0].i == PIC ? 10 : 12;
        for (i = 0; i < count; i++) n[i] = a[i];
#ifdef CG
        if (raw) n[1].f += side;
        else
#endif
        if (a[0].i == PIC && a[1].f <= .5f && a[1].f + a[3].f >= g_w - .5f && image_fits(a[9].i, WHITE, MENU)) {
            image_sides(a[2].i, a[4].i, WHITE, PIC, COLOR, MENU);
            n[1].f = side;
            n[3].f = g_w / g_k;
        } else
        place(n);
        g_ret = g_sys(n[0].i, n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], n[9], n[10], n[11]);
        return 1;
#ifdef CG
    case QUAD: { /* a turned picture, given as four corners; the game turns first and scales last */
        float q[8];
        const float *from = a[1].p;
        for (i = 0; i < 8; i++) q[i] = i & 1 ? from[i] : from[i] / g_k + side + g_shift;
        g_ret = g_sys(QUAD, q, a[2].i, a[3].i);
        return 1;
    }
    case SCENE:
        g_ret = scene(a[1].p);
        return 1;
#endif
    }
    return 0;
}

int hook_sys(int, ...);
__asm__(".globl _hook_sys\n_hook_sys:\n\tleal 4(%esp), %eax\n\tpushl %eax\n\tcall _hook_c\n\taddl $4, %esp\n\t"
        "testl %eax, %eax\n\tjnz 1f\n\tjmp *_g_sys\n1:\tmovl _g_ret, %eax\n\tret");

/* Replaces dllEntry, which only stored the pointer. */
void w_entry(Sys sys)
{
    g_sys = sys;
    text_nums(WIDTH, PIC, COLOR, SHADER);
    h_sysptr = hook_sys;
}
