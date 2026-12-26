/* Black sides for the movies of Call of Duty 4 and World at War. Included by their mod files,
   which define RATIO, MOVIE_GAP, the six SLOT_ addresses in the game's import table and say().

   Both games stretch every movie over the whole screen, and their code is encrypted on disk. So
   the game is told that a movie is wider than it is, the Bink library draws the real picture into
   the middle, and both sides are filled with black. Only the import table changes, in memory. */

/* The compiler calls this by itself, and there is no C library here. */
void *memset(void *to, int value, size_t count) { volatile BYTE *b = to; while (count--) *b++ = (BYTE)value; return to; }

typedef struct { LONG allocate; BYTE *data; DWORD pitch; } Plane;
typedef struct { LONG total; DWORD yw, yh, cw, ch, current; Plane plane[2][4]; } Buffers; /* Y, cR, cB, A */
typedef struct
{
    DWORD width, height, unused[MOVIE_GAP]; /* differs between the two library versions */
    struct { LONG left, top, width, height; } rect[8];
    LONG rects;
} Movie;

static Movie *(WINAPI *real_open)(const char *, DWORD);
static void (WINAPI *real_info)(Movie *, Buffers *);
static void (WINAPI *real_register)(Movie *, Buffers *);
static LONG (WINAPI *real_doframe)(Movie *);
static LONG (WINAPI *real_rects)(Movie *, DWORD);
static void (WINAPI *real_close)(Movie *);

/* One entry for each open movie that gets black sides. */
static struct Wide { Movie *movie; DWORD real_yw, real_cw, yw, cw, ypad, cpad; Buffers *game, inner; } wide[4];

static struct Wide *find_wide(Movie *movie)
{
    int i;
    for (i = 0; i < 4; i++) if (movie && wide[i].movie == movie) return &wide[i];
    return 0;
}

static Movie *WINAPI on_open(const char *name, DWORD flags)
{
    Movie *movie = real_open(name, flags);
    int i;
    BOOL chosen;
    if (!movie) return movie;
    /* Every full-screen movie is 16:9 and at least 640 wide. The screens inside missions are
       180 wide or less and stay as they are. */
    chosen = RATIO > 1.8f && RATIO < 6 && movie->width >= 640 && movie->width * 9 == movie->height * 16;
    for (i = 0; chosen && i < 4; i++) if (!wide[i].movie || wide[i].movie == movie)
    {
        ZeroMemory(&wide[i], sizeof wide[i]);
        wide[i].movie = movie;
        break;
    }
    if (i == 4) chosen = FALSE;
    /* With this flag the first argument is the movie's data, not its name. */
    say("Movie %s, %lu x %lu, %s", flags & 0x04000000 ? "from memory" : name, movie->width, movie->height,
        chosen ? "black sides" : "unchanged");
    return movie;
}

static void WINAPI on_close(Movie *movie)
{
    struct Wide *w = find_wide(movie);
    real_close(movie);
    if (w) w->movie = 0;
}

static void WINAPI on_info(Movie *movie, Buffers *info)
{
    struct Wide *w = find_wide(movie);
    DWORD scale;
    real_info(movie, info);
    if (!w) return;
    scale = info->cw ? info->yw / info->cw : 0;
    if (scale != 2 || info->yw > 4096) { say("Unexpected movie buffer %lu, %lu", info->yw, info->cw); w->movie = 0; return; }
    w->real_yw = info->yw;
    w->real_cw = info->cw;
    w->cpad = (DWORD)(info->cw * (RATIO * 9 / 16 - 1) / 2 / 16 + 0.5f) * 16; /* aligned for the library */
    w->ypad = w->cpad * 2;
    info->cw = w->cw = w->real_cw + 2 * w->cpad;
    info->yw = w->yw = w->real_yw + 2 * w->ypad;
    say("Movie buffer %lu x %lu, now %lu wide", w->real_yw, info->yh, w->yw);
}

/* The library gets its own list with the picture's place inside the game's wider buffers. */
static void place(struct Wide *w)
{
    int f, p;
    w->inner = *w->game;
    w->inner.yw = w->real_yw;
    w->inner.cw = w->real_cw;
    for (f = 0; f < 2; f++) for (p = 0; p < 4; p++)
        if (w->inner.plane[f][p].data) w->inner.plane[f][p].data += p == 1 || p == 2 ? w->cpad : w->ypad;
}

static void WINAPI on_register(Movie *movie, Buffers *info)
{
    struct Wide *w = find_wide(movie);
    if (!w || info->yw != w->yw || info->cw != w->cw) { real_register(movie, info); return; }
    w->game = info;
    place(w);
    real_register(movie, &w->inner);
}

static void fill(BYTE *row, DWORD count, BYTE value) { while (count--) *row++ = value; }

static void blacken(struct Wide *w)
{
    int f, p;
    DWORD y;
    for (f = 0; f < w->game->total && f < 2; f++) for (p = 0; p < 3; p++)
    {
        const Plane *plane = &w->game->plane[f][p];
        DWORD pad = p ? w->cpad : w->ypad, width = p ? w->real_cw : w->real_yw, height = p ? w->game->ch : w->game->yh;
        if (!plane->data || plane->pitch < width + 2 * pad) continue;
        for (y = 0; y < height; y++)
        {
            BYTE *row = plane->data + y * plane->pitch;
            fill(row, pad, p ? 128 : 0);
            fill(row + pad + width, pad, p ? 128 : 0);
        }
    }
}

static LONG WINAPI on_doframe(Movie *movie)
{
    struct Wide *w = find_wide(movie);
    LONG result;
    if (!w || !w->game) return real_doframe(movie);
    place(w); /* the game may have moved its buffers since the last frame */
    result = real_doframe(movie);
    blacken(w);
    w->game->current = w->inner.current;
    return result;
}

/* Which part of the picture changed. Always the whole wide buffer, sides included. */
static LONG WINAPI on_rects(Movie *movie, DWORD flags)
{
    struct Wide *w = find_wide(movie);
    LONG count = real_rects(movie, flags);
    if (!w || !w->game || count <= 0) return count;
    movie->rect[0].left = movie->rect[0].top = 0;
    movie->rect[0].width = w->yw;
    movie->rect[0].height = w->game->yh;
    return movie->rects = 1;
}

/* ---- Putting them in place ---- */

/* Call once the game's code is decrypted. */
static BOOL watch_movies(void)
{
    struct { void **slot; const char *name; void **real; void *ours; } hook[6] = {
        { SLOT_INFO, "_BinkGetFrameBuffersInfo@8", (void **)&real_info, on_info },
        { SLOT_REGISTER, "_BinkRegisterFrameBuffers@8", (void **)&real_register, on_register },
        { SLOT_CLOSE, "_BinkClose@4", (void **)&real_close, on_close },
        { SLOT_DOFRAME, "_BinkDoFrame@4", (void **)&real_doframe, on_doframe },
        { SLOT_RECTS, "_BinkGetRects@8", (void **)&real_rects, on_rects },
        { SLOT_OPEN, "_BinkOpen@8", (void **)&real_open, on_open } }; /* last, it starts the rest */
    HMODULE bink = GetModuleHandleA("binkw32.dll");
    DWORD old, unused;
    int i;
    for (i = 0; i < 6; i++)
    {
        *hook[i].real = bink ? (void *)GetProcAddress(bink, hook[i].name) : 0;
        if (!*hook[i].real || *hook[i].slot != *hook[i].real)
        {
            say("The movie library is not where it should be (%s). Movies are unchanged.", hook[i].name);
            return FALSE;
        }
    }
    for (i = 0; i < 6; i++)
    {
        if (!VirtualProtect(hook[i].slot, 4, PAGE_READWRITE, &old)) { say("The import table is locked."); return FALSE; }
        *hook[i].slot = hook[i].ours;
        VirtualProtect(hook[i].slot, 4, old, &unused);
    }
    say("Movies are watched. Ratio x 1000 = %d", (int)(RATIO * 1000));
    return TRUE;
}
