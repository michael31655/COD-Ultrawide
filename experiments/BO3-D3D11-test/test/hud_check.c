// Runs the HUD rules over recorded .hud files, each twice, as if two frames followed each other.
#include <stdio.h>
#include <stdlib.h>
#include "../hud.h"
int main(int n, char **a) {
    for (int k = 1; k < n; k++) {
        FILE *f = fopen(a[k], "rb"); if (!f) continue; fseek(f, 0, SEEK_END); long z = ftell(f); rewind(f); char *b = malloc(z); fread(b, 1, z, f); fclose(f); Hud s = {0}; int c[3] = {0};
        for (int pass = 0; pass < 2; pass++) { hud_frame(&s); for (long p = 0; p < z;) { unsigned *h = (unsigned *)(b + p); float *v = (float *)(b + p + 28); p += 28 + h[4]; if (h[2] != 1 || h[3]) continue;
            int corners = h[4] / h[5] * 4 / 6; HudPlace q = hud_place(&s, v, corners, h[4]); if (pass) { c[q.kind]++; if (q.kind) printf("  step %u  %-6s corners %d  x %.0f..%.0f  y %.0f..%.0f  target %.1f, %.1f\n", h[1], q.kind == 1 ? "cover" : "marker", corners, v[0], v[16], v[1], v[17], q.ax, q.ay); } } }
        printf("%s: %d narrowed, %d covers, %d marker parts\n", a[k] + (strlen(a[k]) > 22 ? strlen(a[k]) - 22 : 0), c[0], c[1], c[2]);
    } }
