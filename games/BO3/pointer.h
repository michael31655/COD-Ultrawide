// The mouse pointer in menus. A narrowed menu fills only the middle of the screen, but the game still takes the whole screen for it.
// So there are two places: "at" is where the player sees the arrow, anywhere on the screen, and "real" is where Windows' own hidden pointer stands, which is what the game reads.
// Over the menu, real is the spot the game must read for the arrow's place. Beside the menu it waits just inside the menu's edge, where nothing is, and clicks are kept from the game.
// In the lower right corner, where Steam shows its messages, real is the arrow's own place, so that they can be clicked.
#include <math.h>
typedef struct { int on; double x, y; long rx, ry; int beside; } Pointer; // x, y: the arrow in pixels. rx, ry: where the real pointer was left
#define POINTER_ROOM 48 // the real pointer keeps this much room to the edge while it waits, or a move towards the edge would not be seen
static void pointer_real(Pointer *p, double w, double h, double narrow) {
    double left = w * (1 - narrow) / 2, right = w - left; p->beside = p->x < left || p->x >= right; double x = (p->x - left) / narrow, y = p->y;
    if (p->beside) { if (p->x >= right && p->y > h * .6) x = p->x; else x = p->x < left ? POINTER_ROOM : w - 1 - POINTER_ROOM; }
    p->rx = (long)floor(fmin(fmax(x, 0), w - 1) + .5); p->ry = (long)floor(fmin(fmax(y, 0), h - 1) + .5); }
// Once a frame while a menu is up. rx, ry: where the real pointer is now. Afterwards p->rx, p->ry is where it belongs.
static void pointer_step(Pointer *p, long rx, long ry, double w, double h, double narrow) {
    if (!p->on) { p->on = 1; p->x = w * (1 - narrow) / 2 + rx * narrow; p->y = ry; } // starts on the same spot of the menu
    else { long dx = rx - p->rx, dy = ry - p->ry; int middle = labs(rx - lround(w / 2)) <= 1 && labs(ry - lround(h / 2)) <= 1;
        if (middle && labs(dx) + labs(dy) > 60) { p->x = w / 2; p->y = h / 2; } // the game puts it in the middle when a menu opens
        else { p->x = fmin(fmax(p->x + dx, 0), w - 1); p->y = fmin(fmax(p->y + dy, 0), h - 1); } }
    pointer_real(p, w, h, narrow); }
