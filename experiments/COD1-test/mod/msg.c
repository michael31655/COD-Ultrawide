/* Game messages, bold messages and subtitles for COD (2003) and United Offensive.
   The game DLL hands each finished text to the engine (requests 2, 3, 4) and asks the engine every
   frame to draw the three lists (0x1c, 0x1d, 0x1f). The engine stretches them to the full width.
   Here the texts are kept and drawn with the game's own fonts at the right shape instead.
   Places, sizes and line breaks were measured in screenshots of the stock drawing. */
extern int (*g_sys)(int, ...);
extern float g_w, g_k, g_shift;
int text_draw(float x, float y, int font, float scale, const float *color, const char *s, float adjust, int limit, int style);
float text_width(int font, float scale, const char *s);

enum { MILLISECONDS = 5, TEXT = 0x37, TRANSLATE = 0x39, ROWS = 8, LONGEST = 120, FADE = 500 };
typedef struct { int start, time; char s[LONGEST + 8]; } Row;
typedef struct { Row row[ROWS]; int newest; } List;

static List lists[3];                                   /* messages, bold messages, subtitles */
static const int show[3] = { 4, 4, ROWS };              /* lines on the screen at most */
static const int font[3] = { 0, 4, 0 };
static const float size[3] = { .25f, 1.0f / 3, .25f };  /* a line is 48 times this high */

static int bits(float f) { union { float f; int i; } u; u.f = f; return u.i; }
static int code(const char *s) { return s[0] == '^' && s[1] >= '0' && s[1] <= '9'; }

/* Subtitles can arrive as the name of a text, such as SUBTITLE_SPOTTER_LINE66. */
static int is_name(const char *s)
{
    int n = 0, line = 0;
    for (; *s; s++, n++) {
        if (*s == '_') line = 1;
        else if (!((*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9'))) return 0;
    }
    return line && n > 3;
}

static void add(List *l, const char *s, int from, int to, char color, int now, int time)
{
    Row *r = &l->row[l->newest = (l->newest + 1) % ROWS];
    int n = 0;
    while (to > from && s[to - 1] == ' ') to--;
    if (color) { r->s[n++] = '^'; r->s[n++] = color; }
    while (from < to && n < (int)sizeof r->s - 1) r->s[n++] = s[from++];
    r->s[n] = 0;
    r->start = now;
    r->time = time;
}

/* 1 = kept here, 0 = let the engine deal with it. */
int msg_add(int kind, const char *s, int time, int width)
{
    List *l = &lists[kind];
    int now, from = 0, at = 0, space = -1, count = 0, n;
    char color = 0, last = 0, at_space = 0;
    if (!s) return 0;
    if (kind == 2 && is_name(s)) {
        s = (const char *)g_sys(TRANSLATE, s);
        if (!s || is_name(s)) return 0;
    }
    for (n = 0; s[n]; n++)
        if (((unsigned char)s[n] < 32 && s[n] != '\n') || (s[n] == '[' && s[n + 1] == '{') || n > 2000) return 0;
    if (width <= 0 || width > LONGEST) width = LONGEST;
    if (time <= 0) time = kind == 1 ? 8000 : 5000;
    now = g_sys(MILLISECONDS);
    for (;;) {
        int slash = s[at] == '\\' && s[at + 1] == 'n';
        if (!s[at] || s[at] == '\n' || slash) {
            if (s[at] || at > from || !at) add(l, s, from, at, color, now, time);   /* no empty line after a last line break */
            if (!s[at]) return 1;
            from = at += 1 + slash;
            if (!s[at]) return 1;
            space = -1; count = 0; color = last;
            continue;
        }
        if (code(s + at)) { last = s[at + 1]; at += 2; if (at - from <= LONGEST) continue; }
        else if (count == width || at - from >= LONGEST) {
            if (s[at] == ' ') { space = at; at_space = last; }
            if (space > from) { add(l, s, from, space, color, now, time); at = space; color = last = at_space; }
            else { add(l, s, from, at, color, now, time); color = last; }
            while (s[at] == ' ') at++;
            from = at; space = -1; count = 0;
            if (!s[at]) return 1;
            continue;
        }
        else {
            if (s[at] == ' ') { space = at; at_space = last; }
            at++; count++;
        }
    }
}

void msg_draw(int kind, int x, int y, float alpha)
{
    List *l = &lists[kind];
    int now = g_sys(MILLISECONDS), k, shown = 0;
    float color[4] = { 1, 1, 1, 0 }, old = g_shift, left = (float)x, base = (float)y;
    if (kind == 1) base -= 4;
    if (kind == 0) g_shift = -(g_w - g_w / g_k) / 2;        /* stays above the compass, at the left edge */
    for (k = 0; k < ROWS && shown < show[kind]; k++) {
        Row *r = &l->row[(l->newest - k + ROWS) % ROWS];
        int rest = r->time - (now - r->start);
        if (!r->time) continue;
        if (rest <= 0 || rest > r->time) { r->time = 0; continue; }
        color[3] = rest < FADE ? alpha * (float)rest / FADE : alpha;
        if (kind == 1) left = (float)x - text_width(font[kind], size[kind], r->s) / 2;
        if (r->s[0] && color[3] > 0 && !text_draw(left, base, font[kind], size[kind], color, r->s, 0, 0, 3))
            g_sys(TEXT, bits(left), bits(base), font[kind], bits(size[kind]), color, r->s, 0, 0, 3);
        base -= size[kind] * 48;
        shown++;
    }
    g_shift = old;
}
