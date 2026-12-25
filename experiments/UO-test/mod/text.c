/* Text for COD (2003) and United Offensive when the screen is wider than 4:3.
   The engine draws text in 640x480 units and stretches it to the full width. This draws the same
   glyphs through the picture call instead, with the same width and height scale.
   No imports, no CRT, no static constructors. */
extern int (*g_sys)(int, ...);
extern float g_w, g_h, g_k, g_shift;

typedef struct { int height, width; float top, left, xskip; int iw, ih; float s, t, s2, t2; int glyph; char shader[32]; } Glyph;
typedef struct { Glyph g[256]; float scale, line; char name[64]; } Font; /* 20552 bytes */

enum { F_NORMAL, F_SMALL, F_BIG, F_EXTRA, F_BOLD, F_CONSOLE, F_MAX };
static Font *fonts[F_MAX];
static int pics[F_MAX][4];
static int n_width, n_pic, n_color, n_shader;

static int bits(float f) { union { float f; int i; } u; u.f = f; return u.i; }
static float absf(float f) { return f < 0 ? -f : f; }

static int same(const char *a, const char *b)
{
    while (*a && (*a | 32) == (*b | 32)) a++, b++;
    return !*a && !*b;
}

void text_nums(int width, int pic, int color, int shader)
{
    n_width = width; n_pic = pic; n_color = color; n_shader = shader;
}

void text_font(const char *name, int size, void *info)
{
    static const char *const names[F_MAX] = { "fonts/normalFont", "fonts/smallFont", "fonts/bigFont",
        "fonts/extraBigFont", "fonts/boldFont", "fonts/consoleFont" };
    int i, c, n = 0;
    Font *f = info;
    (void)size;
    if (!name || !f) return;
    for (i = 0; i < F_MAX && !same(name, names[i]); i++) ;
    if (i == F_MAX) return;
    fonts[i] = f;
    for (c = 0; c < 4; c++) pics[i][c] = 0;
    /* Up to four images per font: remember each by the digit in fontImage_N_SIZE. */
    for (c = 32; c < 256; c++) {
        const char *s = f->g[c].shader;
        int k = s[16] - '0';
        if (s[0] != 'f' || k < 0 || k > 3 || pics[i][k]) continue;
        pics[i][k] = g_sys(n_shader, s, 5);
        if (++n == 4) break;
    }
}

/* Color codes take two characters and no space. */
static int code(const char *s) { return s[0] == '^' && s[1] >= '0' && s[1] <= '9'; }

static float width(const Font *f, const char *s, float scale, int limit)
{
    float w = 0;
    int n = 0;
    while (*s && (limit <= 0 || n < limit)) {
        if (code(s)) { s += 2; continue; }
        w += f->g[(unsigned char)*s++].xskip;
        n++;
    }
    return w * scale * f->scale;
}

/* Same rule as the font picker in the game's own UI DLL, with its default sizes. */
static int pick(int font, float s)
{
    if (font == 2) return F_BIG;
    if (font == 3) return F_SMALL;
    if (font == 5) return F_CONSOLE;
    if (s <= .25f) return F_SMALL;
    if (font == 4) return s < .4f ? F_NORMAL : F_BOLD;
    return s >= .55f ? F_EXTRA : s >= .4f ? F_BIG : F_NORMAL;
}

/* In 640x480 units, with the font the engine would take. */
float text_width(int font, float scale, const char *s)
{
    const Font *f = fonts[pick(font, scale * g_h / 480)];
    return f ? width(f, s, scale, 0) : 0;
}

static int find(int font, float scale, const char *s, int limit)
{
    float real = (float)g_sys(n_width, s, font, bits(scale), limit), best = 0, d, tol = real * .03f;
    int i, hit = -1, first = pick(font, scale * g_h / 480);
    if (tol < 1.5f) tol = 1.5f;
    if (fonts[first] && absf(width(fonts[first], s, scale, limit) - real) <= tol) return first;
    for (i = 0; i < F_MAX; i++) {
        if (!fonts[i]) continue;
        d = absf(width(fonts[i], s, scale, limit) - real);
        if (d <= tol && (hit < 0 || d < best)) { hit = i; best = d; }
    }
    return hit;
}

static void line(int font, float x, float y, float scale, const float *color, const char *s, float adjust, float cell, int limit, int dark)
{
    static const float table[8][3] = { {0,0,0}, {1,0,0}, {0,1,0}, {1,1,0}, {0,0,1}, {0,1,1}, {1,0,1}, {1,1,1} };
    const Font *f = fonts[font];
    float c[4], u = scale * f->scale, py = g_h / 480, px = g_w / 640 / g_k;
    int n = 0, i;
    for (i = 0; i < 4; i++) c[i] = dark && i < 3 ? 0 : color[i];
    g_sys(n_color, c);
    x = g_w / 2 + (x - 320) * px + g_shift;
    y *= py;
    while (*s && (limit <= 0 || n < limit)) {
        const Glyph *g;
        if (code(s)) {
            if (!dark) {
                int k = s[1] - '0';
                for (i = 0; i < 3; i++) c[i] = table[k > 7 ? 7 : k][i];
                g_sys(n_color, c);
            }
            s += 2;
            continue;
        }
        g = &f->g[(unsigned char)*s++];
        n++;
        if (g->iw > 0 && g->ih > 0 && s[-1] != ' ') {
            int k = g->shader[16] - '0', pic = k >= 0 && k < 4 ? pics[font][k] : 0;
            g_sys(n_pic, bits(x + g->left * u * px), bits(y - g->top * u * py), bits(g->iw * u * px), bits(g->ih * u * py),
                  bits(g->s), bits(g->t), bits(g->s2), bits(g->t2), pic ? pic : g->glyph);
        }
        x += (cell > 0 ? cell : g->xskip * u + adjust) * px;
    }
    g_sys(n_color, 0);
}

/* 1 = drawn here, 0 = let the engine draw it. */
int text_draw(float x, float y, int font, float scale, const float *color, const char *s, float adjust, int limit, int style)
{
    static const float white[4] = { 1, 1, 1, 1 };
    const char *p;
    float cell = 0;
    int f;
    if (g_k <= 1.001f || !s || !*s) return 0;
    for (p = s; *p; p++) if ((unsigned char)*p < 32) return 0;
    f = find(font, scale, s, limit);
    if (f < 0) return 0;
    if (!color) color = white;
    /* The console font gets a fixed cell width here: the game places such strings by count times width. */
    if (font == 5 && adjust > 0) { cell = adjust; adjust = 0; }
    if (style == 3 || style == 6) {
        float o = style == 3 ? 1 : 2;
        line(f, x + o, y + o, scale, color, s, adjust, cell, limit, 1);
    }
    line(f, x, y, scale, color, s, adjust, cell, limit, 0);
    return 1;
}

/* The edit-field variant: the text, then the cursor character over it while blink is nonzero. */
int text_draw_cursor(float x, float y, int font, float scale, const float *color, const char *s, int cursor, int ch, int limit, int style, int blink)
{
    char one[2];
    int f, n = 0;
    const char *p = s;
    if (g_k <= 1.001f || !s) return 0;
    if (*s && !text_draw(x, y, font, scale, color, s, 0, limit, style)) return 0;
    f = *s ? find(font, scale, s, limit) : pick(font, scale * g_h / 480);
    if (f < 0 || !fonts[f]) return 0;
    while (*p && n < cursor) p++, n++;
    if (blink && color) {
        one[0] = (char)ch; one[1] = 0;
        line(f, x + (n ? width(fonts[f], s, scale, n) : 0), y, scale, color, one, 0, 0, 0, 0);
    }
    return 1;
}
