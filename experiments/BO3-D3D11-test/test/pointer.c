// Checks pointer.h with a made-up mouse. The real pointer of this computer is not touched.
#include <stdio.h>
#include <stdlib.h>
#include "../pointer.h"
#define W 5120.
#define H 1440.
static Pointer p; static long X, Y; static int bad;
static void frame(void) { pointer_step(&p, X, Y, W, H, .5); X = p.rx; Y = p.ry; }
static void move(double dx, double dy) { X = (long)fmin(fmax(X + dx, 0), W - 1); Y = (long)fmin(fmax(Y + dy, 0), H - 1); frame(); }
static void is(const char *what, int ok) { printf("%s %s (arrow %.0f, %.0f, real %ld, %ld, beside %d)\n", ok ? "ok  " : "FAIL", what, p.x, p.y, X, Y, p.beside); bad += !ok; }
int main(void) {
    X = 2560; Y = 720; frame(); is("starts where the menu has it", p.x == 2560 && X == 2560);
    for (int i = 0; i < 100; i++) move(5, 0); is("moves at Windows' own speed, the game reads the menu's spot", p.x == 3060 && X == 3560);
    int wrong = 0; srand(1); for (int i = 0; i < 200000; i++) { move(rand() % 61 - 30, rand() % 41 - 20); if (!p.beside && fabs(1280 + X * .5 - p.x) > .51) wrong++; if (p.beside && !(p.x >= 3840 && p.y > H * .6) && X != 48 && X != 5071) wrong++; } is("200,000 random moves, always on the right spot", !wrong);
    for (int i = 0; i < 400; i++) move(-40, 0); is("reaches the left edge", p.x == 0 && X == 48); for (int i = 0; i < 400; i++) move(-40, -40); is("and the upper left corner", p.x == 0 && p.y == 0);
    for (int i = 0; i < 400; i++) move(40, 0); is("reaches the right edge", p.x == 5119 && X == 5071); for (int i = 0; i < 60; i++) move(0, 40); is("lower right corner: the real pointer is at the arrow", p.x == 5119 && p.y == 1439 && X == 5119);
    move(-300, -80); is("moves on inside the corner", p.x == 4819 && X == 4819 && p.beside); for (int i = 0; i < 40; i++) move(-40, 0); is("back over the menu", !p.beside && X == (long)((p.x - 1280) * 2));
    X = 2560; Y = 720; frame(); is("follows when the game puts it in the middle", p.x == 2560 && p.y == 720 && X == 2560);
    Pointer q = { 0 }; pointer_step(&q, 100, 50, 1920, 1080, 1); printf("%s no change on a 16:9 screen\n", q.rx == 100 && q.ry == 50 && !q.beside ? "ok  " : "FAIL"); bad += q.rx != 100;
    return bad != 0; }
