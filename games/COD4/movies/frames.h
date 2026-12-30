#define FRAME_SIDE   1000.0f
#define FRAME_HALF   427.0f
#define FRAME_LISTS  32

typedef struct
{
    const char *name;
    Area shown, own;
    const char *group;
    int style, border, owner, owner_flags;
    float edge;
    int fixed, moving, next;
    float fore[4], back[4], line[4], outline[4];
    void *picture;
} Window;

typedef struct { Window window; void *font; int full, count; BYTE between[0x118 - 0xA8]; Window **items; } Menu;

typedef char window_size[sizeof(Window) == 0x9C ? 1 : -1];
typedef char menu_size[sizeof(Menu) == 0x11C ? 1 : -1];

static const Area frame_menu = { 0, 0, 960, 480, 2, 2 };
static const Area frame_middle = { -FRAME_HALF, -240, FRAME_HALF * 2, 480, 0, 0 };
static const Area frame_whole = { 0, 0, 640, 480, 4, 4 };
static const Area frame_options = { -120, 0, 880, 480, 0, 0 };

static BOOL frame_area(const Area *a, const Area *b)
{
    return a->x == b->x && a->y == b->y && a->wide == b->wide && a->high == b->high && a->across == b->across && a->down == b->down;
}

static BOOL frame_named(const char *name, const char *wanted)
{
    char letter;
    for (;; name++, wanted++)
    {
        if (!smoke_read(name, &letter, 1) || letter != *wanted) return FALSE;
        if (!letter) return TRUE;
    }
}

static BOOL frame_picture(const Window *w)
{
    return w->style == 3 && !w->border && frame_area(&w->own, &frame_middle);
}

static BOOL frame_mask(Window *at)
{
    Window now;
    if (!smoke_read(at, &now, sizeof now) || !frame_picture(&now) || !smoke_writable(at, sizeof now)) return FALSE;
    *(volatile Area *)&at->own = frame_whole;
    *(volatile Area *)&at->shown = frame_whole;
    say("Gas mask: the edge now follows the whole screen");
    return TRUE;
}

static BOOL frame_sight(Menu *at, const Menu *menu)
{
    Window *items[FRAME_LISTS], now;
    int i, pictures = 0;
    if (menu->window.style || menu->window.border || menu->count < 2 || menu->count > FRAME_LISTS || !smoke_writable(at, sizeof *at)
        || !smoke_read(menu->items, items, menu->count * sizeof *items)) return FALSE;
    for (i = 0; i < menu->count; i++)
    {
        if (!smoke_read(items[i], &now, sizeof now) || now.own.across != now.own.down || (now.own.across && now.own.across != 2) || now.own.x < -FRAME_HALF || now.own.x > FRAME_HALF
            || !smoke_writable(items[i], sizeof now)) return FALSE;
        pictures += frame_picture(&now);
    }
    if (pictures != 1) return FALSE;
    for (i = 0; i < menu->count; i++) *(volatile float *)&items[i]->own.x += FRAME_HALF;
    at->window.line[0] = 13 / 255.0f;
    at->window.line[1] = 19 / 255.0f;
    at->window.line[2] = 21 / 255.0f;
    at->window.line[3] = 1;
    at->window.shown.x = -FRAME_HALF - FRAME_SIDE;
    at->window.shown.y = -FRAME_SIDE;
    at->window.shown.wide = (FRAME_HALF + FRAME_SIDE) * 2;
    at->window.shown.high = FRAME_SIDE * 2;
    at->window.edge = FRAME_SIDE;
    *(volatile int *)&at->window.border = 3;
    say("Javelin sight: %d parts kept in place, the frame goes on to both sides", menu->count);
    return TRUE;
}

static BOOL frame_tint(Window *at)
{
    Window now;
    if (!smoke_read(at, &now, sizeof now) || now.style != 3 || now.border || now.fore[0] || now.fore[1] || now.fore[2]) return FALSE;
    if (!(now.fore[3] == 0.75f && frame_area(&now.own, &frame_options))
        && !(now.fore[3] == 0.275f && now.own.wide == 2000 && now.own.high == 2000)) return FALSE;
    if (!smoke_writable(at, sizeof now)) return FALSE;
    *(volatile float *)&at->own.x -= FRAME_SIDE;
    *(volatile float *)&at->own.wide += FRAME_SIDE * 2;
    *(volatile float *)&at->shown.x -= FRAME_SIDE;
    *(volatile float *)&at->shown.wide += FRAME_SIDE * 2;
    return TRUE;
}

static BOOL frame_mark(DWORD wide) { return wide == 0x44700000 || wide == 0x445C0000 || wide == 0x44FA0000; }

static int frame_check(BYTE *wide, DWORD value)
{
    Menu *at = (Menu *)(wide - 12), menu;
    Window *item;
    if (value != 0x44700000) return frame_tint((Window *)at);
    if (!smoke_read(at, &menu, sizeof menu) || !frame_area(&menu.window.shown, &frame_menu)) return 0;
    if (menu.count == 1 && frame_named(menu.window.name, "facemaskoverlay"))
    {
        if (smoke_read(menu.items, &item, sizeof item)) frame_mask(item);
    }
    else if (frame_named(menu.window.name, "weaponjavelinhud")) frame_sight(at, &menu);
    return 0;
}
