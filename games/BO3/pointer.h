#include <math.h>
typedef struct { int on; double x, y; long rx, ry; int beside; } Pointer;
#define POINTER_ROOM 48
static void pointer_real(Pointer *p, double w, double h, double narrow) {
    double left = w * (1 - narrow) / 2, right = w - left; p->beside = p->x < left || p->x >= right; double x = (p->x - left) / narrow, y = p->y;
    if (p->beside) { if (p->x >= right && p->y > h * .6) x = p->x; else x = p->x < left ? POINTER_ROOM : w - 1 - POINTER_ROOM; }
    p->rx = (long)floor(fmin(fmax(x, 0), w - 1) + .5); p->ry = (long)floor(fmin(fmax(y, 0), h - 1) + .5); }
static void pointer_step(Pointer *p, long rx, long ry, double w, double h, double narrow) {
    if (!p->on) { p->on = 1; p->x = w * (1 - narrow) / 2 + rx * narrow; p->y = ry; }
    else { long dx = rx - p->rx, dy = ry - p->ry; int middle = labs(rx - lround(w / 2)) <= 1 && labs(ry - lround(h / 2)) <= 1;
        if (middle && labs(dx) + labs(dy) > 60) { p->x = w / 2; p->y = h / 2; }
        else { p->x = fmin(fmax(p->x + dx, 0), w - 1); p->y = fmin(fmax(p->y + dy, 0), h - 1); } }
    pointer_real(p, w, h, narrow); }
