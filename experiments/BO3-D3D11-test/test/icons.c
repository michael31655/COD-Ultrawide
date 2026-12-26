// Moves the safehouse's icons like a turning camera does, in the shapes and order found in the recordings, and counts parts that are not drawn where they belong.
// Rooms near the middle of the view show a box, a label, text and a symbol. The others show only the symbol, and the game draws neighbouring symbols in one step.
#include <stdio.h>
#include <stdlib.h>
#include HUD
static double rnd(void) { return rand() / (RAND_MAX + 1.0); }
static float v[64 * 32]; static int n; static double want[16][2];
static void quad(double x, double y, double w, double h, double ax, double ay) { float *p = v + n * 32; memset(p, 0, 128); double c[4][2] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } }; for (int i = 0; i < 4; i++) { p[i * 8] = (float)c[i][0]; p[i * 8 + 1] = (float)c[i][1]; } want[n][0] = ax; want[n++][1] = ay; }
static Hud s; static long parts, wrong; static int bad; static double worst;
static void at(double ax, double ay, double *x, double *y) { *x = ((ax / 960 - 1) * 1.0101 + 1) * 960 - ax * .5; *y = ((ay / 540 - 1) * 2.02 + 1) * 540 - ay; } // where the sheet goes for a target
static void draw(unsigned long long look, int text) {
    HudPlace r = hud_place(&s, v, n * 4, look);
    for (int i = 0; i < (text ? 1 : n); i++) { HudPlace q = r;
#ifndef OLD
        if (s.batch) q = s.each[i];
#endif
        double x = 480, y = 0, wx, wy; if (q.kind == HUD_MARKER) at(q.ax, q.ay, &x, &y); else if (q.kind == HUD_COVER) x = 1e4; at(want[i][0], want[i][1], &wx, &wy); double d = hypot(x - wx, y - wy); parts++; if (d > 2) { wrong++; bad = 1; if (d > worst) worst = d; } }
    n = 0; }
int main(int argc, char **argv) {
    double speed[] = { 0, .05, .5, 5, 40, 150 }; static const int label[] = { 319, 292, 280, 292, 301, 280, 310 }; long total = 0;
    for (int run = 0; run < 6; run++) {
        double X[8], Y[8], vx = 0, vy = 0; srand(7 + run); memset(&s, 0, sizeof s); parts = wrong = 0; worst = 0; long frames = 30000, glitch = 0; for (int i = 0; i < 8; i++) { X[i] = rnd() * 1900; Y[i] = 450 + rnd() * 300; }
        for (long t = 0; t < frames; t++) {
            hud_frame(&s); bad = 0; if (t % 40 == 0) { vx = speed[run] * (rnd() * 2 - 1); vy = vx * .2 * (rnd() * 2 - 1); }
            for (int i = 0; i < 8; i++) { X[i] += vx * (1 + i * .07); Y[i] += vy; if (X[i] > 2300) X[i] -= 2600; if (X[i] < -300) X[i] += 2600; if (Y[i] < 350) Y[i] = 350 + rnd(); if (Y[i] > 800) Y[i] = 800 - rnd(); }
            for (int i = 0; i < 7; i++) { double x = X[i] - 50.145, y = Y[i] - 15.75, ax = X[i] + 29.25, ay = Y[i] + 29.25; // a room
                if (fabs(X[i] - 960) < 420) { if (n) draw(3, 0); quad(x, y, label[i], 109.5, ax, ay); draw(1, 0); quad(x + 76.395, y + 25.5, label[i] - 145.5, 39, ax, ay); draw(2, 0);
                    for (int k = 0; k < 6; k++) quad(floor(x + 114.5) + k * 13.3, floor(y + 34.5), k == 5 ? 12.5 : 11, 22, ax, ay); draw(4, 1); }
                quad(X[i], Y[i], 58.5, 58.5, ax, ay); }
            if (n) draw(3, 0);
            { double x = X[7], y = Y[7], ax = x + 29.25, ay = y + 29.25; quad(x, y, 58.5, 58.5, ax, ay); draw(5, 0); quad(x - .75, y - 26.25, 60, 21, ax, ay); draw(6, 0); quad(x + 14.25, y - 5.25, 30, 9, ax, ay); draw(5, 0); for (int k = 0; k < 3; k++) quad(floor(x + 6) + k * 15, floor(y - 27.6), 15, 23, ax, ay); draw(4, 1); } // an objective
            glitch += bad;
        }
        printf("speed %6.2f: %7.4f%% of parts wrong, %7.3f%% of frames, worst %.0f\n", speed[run], 100. * wrong / parts, 100. * glitch / frames, worst); total += glitch;
    }
    printf("%ld frames with a part out of place\n", total); return total > (argc > 1 ? atol(argv[1]) : 0); }
