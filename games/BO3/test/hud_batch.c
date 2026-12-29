// Three hand symbols in view and the symbol of a room behind the camera, all in one step, as recorded in private test 3. The room must not decide about the hands.
#include <stdio.h>
#include "../hud.h"
static void quad(float *v, float x, float y) { for (int j = 0; j < 4; j++, v += 8) { v[0] = x + (j == 1 || j == 2 ? 58.5f : 0); v[1] = y + (j > 1 ? 58.5f : 0); v[2] = 0; v[3] = 1; } }
int main(void) { static Hud s; int bad = 0; for (int f = 0; f < 60; f++) { float v[128], g = f * .37f; int away = f >= 20 && f < 40; quad(v, 1019.13f + g, 516.31f); quad(v + 32, 928.27f + g, 576.43f); quad(v + 64, 819.61f + g, 547.17f); quad(v + 96, 2281044.f, 690594.f);
        float w[128]; if (away) { memcpy(w, v + 96, 128); memcpy(w + 32, v, 384); } else memcpy(w, v, 512);
        hud_frame(&s); int n = away ? 4 : 3; HudPlace r = hud_place(&s, w, n * 4, 0x3128267600000000ull); int ok = s.batch == n && r.kind == HUD_MARKER; for (int i = 0; i < s.batch; i++) ok &= away && !i ? s.each[i].kind == HUD_NARROW : s.each[i].kind == HUD_MARKER && fabsf(s.each[i].ax - w[i * 32] - 29.25f) < .1f; bad += !ok; }
    printf("%s symbols in one step with a room behind the camera, wrong in %d of 60 frames\n", bad ? "FAIL" : "ok  ", bad); return bad != 0; }
