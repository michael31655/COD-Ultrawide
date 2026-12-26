// Decides where each HUD step belongs. Works on the game's own numbers: a 1920 x 1080 sheet, 4 corners per rectangle, 32 bytes per corner.
// Found in recordings of picture test 3:
//  - covers (fades, tints, backgrounds, videos) reach from the left edge to the right edge
//  - icons that follow something in the world have tidy sizes, but positions with an odd fraction; all parts of one icon share the fraction of y
//  - text is moved to whole numbers, and follows the other parts of its icon
#include <math.h>
#include <string.h>
enum { HUD_NARROW, HUD_COVER, HUD_MARKER };
typedef struct { unsigned long long look; float w, h, ox, oy, ax, ay; } HudIcon; // ox, oy: from the first part's corner to the icon's middle
typedef struct {
    HudIcon last[32], now[32]; int last_count, now_count; // icons of the last frame and this one
    int open; float fy, x0, y0, x1, y1; int square;       // the icon being put together
} Hud;
typedef struct { int kind; float ax, ay; } HudPlace;      // for a marker: the point that belongs on the target
static float hud_odd(float v) { return v - .25f * floorf(v * 4 + .5f); }  // distance from the nearest quarter
static int hud_tidy(float v) { return fabsf(hud_odd(v)) < .004f; }
static int hud_same(float a, float b) { return fabsf(hud_odd(a - b)) < .004f; }
static void hud_frame(Hud *s) { memcpy(s->last, s->now, sizeof s->now); s->last_count = s->now_count; s->now_count = 0; s->open = 0; }
static HudPlace hud_place(Hud *s, const float *v, int corners, unsigned long long look) {
    HudPlace r = { HUD_NARROW, 0, 0 }; if (corners < 4) { s->open = 0; return r; }
    float x0 = v[0], x1 = v[0], y0 = v[1], y1 = v[1], z = 0;
    for (int i = 0; i < corners; i++, v += 8) { x0 = fminf(x0, v[0]); x1 = fmaxf(x1, v[0]); y0 = fminf(y0, v[1]); y1 = fmaxf(y1, v[1]); z = fmaxf(z, fabsf(v[2])); }
    if (!(x1 - x0 < 1e5f && y1 - y0 < 1e5f)) { s->open = 0; return r; }
    float w = x1 - x0, h = y1 - y0;
    // Backgrounds move a little, and grow into place when a menu opens. They stay covers while they do, or the sides would flicker or fill in late.
    if ((x0 <= 4 && x1 >= 1916) || (corners <= 64 && ((x0 <= 60 && x1 >= 1860) || (w >= 1500 && h >= 800)))) { s->open = 0; r.kind = HUD_COVER; return r; }
    int flat = z < 1 && corners == 4 && w > 2 && h > 2 && hud_tidy(w) && hud_tidy(h), known = -1; float best = 200;
    if (flat) for (int i = 0; i < s->last_count; i++) if (s->last[i].look == look && fabsf(s->last[i].w - w) < .01f && fabsf(s->last[i].h - h) < .01f) {
        float d = fabsf(s->last[i].ax - s->last[i].ox - x0) + fabsf(s->last[i].ay - s->last[i].oy - y0); if (d < best) { best = d; known = i; } }
    int odd = !hud_tidy(x0) + !hud_tidy(y0), near_ = s->open && x0 < s->x1 + 40 && x1 > s->x0 - 40 && y0 < s->y1 + 40 && y1 > s->y0 - 40;
    HudIcon *m = s->now_count ? &s->now[s->now_count - 1] : NULL;
    int join = near_ && (flat && odd ? hud_same(y0, s->fy) : corners > 4 && hud_tidy(x0) && hud_tidy(y0) && z < 1);
    if (!join) {
        s->open = 0; if (!(flat && (odd == 2 || (odd && known >= 0))) || s->now_count >= 32) return r;
        m = &s->now[s->now_count++]; m->look = look; m->w = w; m->h = h; m->ox = w / 2; m->oy = h / 2;
        if (known >= 0) { m->ox = s->last[known].ox; m->oy = s->last[known].oy; }
        m->ax = x0 + m->ox; m->ay = y0 + m->oy; s->open = 1; s->square = 0; s->fy = y0; s->x0 = x0; s->x1 = x1; s->y0 = y0; s->y1 = y1;
    } else { s->x0 = fminf(s->x0, x0); s->x1 = fmaxf(s->x1, x1); s->y0 = fminf(s->y0, y0); s->y1 = fmaxf(s->y1, y1); }
    r.kind = HUD_MARKER; r.ax = m->ax; r.ay = m->ay;
    if (flat && !s->square && fabsf(w - h) < .01f) { float cx = m->ax - m->ox, cy = m->ay - m->oy; s->square = 1; m->ox = (x0 + x1) / 2 - cx; m->oy = (y0 + y1) / 2 - cy; m->ax = cx + m->ox; m->ay = cy + m->oy; } // the round or square part sits on the target; used from the next frame on
    return r;
}
