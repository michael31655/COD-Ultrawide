/* Pictures made for a full 4:3 screen: menu backgrounds, loading screens, mission briefings. Shared by Call of
   Duty (2003) and United Offensive, in the menu DLL and in cgame. They keep their shape in the middle, with
   black at the sides. Plain black and colored fills still cover the whole width.
   Both DLLs ask the engine for a picture by name before they use it, so the names are looked at there. */
#include "image.h"
typedef int (*Sys)(int, ...);
extern Sys g_sys;
extern float g_w, g_k;

#define SLOTS 32
static int known[SLOTS], next;
static float color[4];
static int colored; /* 0 = the engine's own white */

static int bits(float v) { union { float f; int i; } u; u.f = v; return u.i; }

static int starts(const char *s, const char *with)
{
    for (; *with; s++, with++) {
        char c = *s == '\\' ? '/' : *s >= 'A' && *s <= 'Z' ? (char)(*s | 32) : *s;
        if (c != *with) return 0;
    }
    return 1;
}

/* In the menu DLL the fills are the exception, in cgame the pictures are: scopes and the like cover the screen. */
static int listed(const char *s, int menu)
{
    if (!menu) return starts(s, "levelshots/");
    return starts(s, "white") || starts(s, "black") || starts(s, "ui/assets/fadebox") || starts(s, "ui/assets/blackgrad");
}

/* The engine gave this number to a name. A number may be given again to another name after a video restart. */
void image_name(const char *name, int handle, int menu)
{
    int i, yes = name && handle && listed(name, menu);
    for (i = 0; i < SLOTS; i++) if (known[i] == handle) {
        if (!yes) known[i] = 0;
        return;
    }
    if (yes) { known[next] = handle; next = (next + 1) % SLOTS; }
}

void image_color(const float *c)
{
    int i;
    colored = c != 0;
    if (c) for (i = 0; i < 4; i++) color[i] = c[i];
}

/* 1 = a full width picture that keeps its 4:3 shape */
int image_fits(int handle, int white, int menu)
{
    int i, found = 0;
    if (!handle || handle == white) return 0;
    for (i = 0; i < SLOTS; i++) if (known[i] == handle) found = 1;
    return menu ? !found : found;
}

/* Black beside it, at the same height. A briefing picture fades, and so does the black beside it. */
void image_sides(int y, int h, int white, int pic, int set_color, int menu)
{
    float black[4], edge = (g_w - g_w / g_k) / 2;
    int one = bits(1);
    black[0] = black[1] = black[2] = 0;
    black[3] = !menu && colored ? color[3] : 1;
    g_sys(set_color, black);
    g_sys(pic, 0, y, bits(edge), h, 0, 0, one, one, white);
    g_sys(pic, bits(g_w - edge), y, bits(edge), h, 0, 0, one, one, white);
    g_sys(set_color, colored ? color : 0);
}
