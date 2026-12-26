// Decides where each HUD step belongs. Works on the game's own numbers: a 1920 x 1080 sheet, 4 corners per rectangle, 32 bytes per corner.
// Found in recordings of the picture tests:
//  - covers (fades, tints, backgrounds, videos) reach from the left edge to the right edge
//  - icons that follow something in the world have tidy sizes, but positions with an odd fraction; all parts of one icon share the fraction of y
//  - text is moved to whole numbers, and follows the other parts of its icon
//  - the parts of an icon keep exactly the same distances to each other, wherever it is. Once seen, that tells them apart from a neighbour's
//  - rooms in the safehouse shrink to one square symbol each, and the game then draws the symbols of several rooms in one step
//  - the symbol of a room behind the camera stands millions away, often in the same step as symbols in view
//  - some parts of an icon never have a tidy size: hands and keys that pulse, the turned arrow of an objective, a key's single letter. They follow the icon they stand in
//  - rings of the normal HUD pulse around one place. For a single frame they can look like the start of an icon. Their middle stands still while their size changes, which no icon's first part does
//  - boxes of the normal HUD are put together from small pieces, with corners of 12. No icon starts with a piece that small
//  - parts of the gun view come from three shaders that no icon uses
//  - the arrow beside an objective that is out of view is a turned square of 27. It always belongs to the symbol next to it
//  - the game lets the icons of rooms and things leave the picture. Only objectives wait at its edge, and only they have a distance under their symbol
#include <math.h>
#include <string.h>
enum { HUD_NARROW, HUD_COVER, HUD_MARKER };
typedef struct { int kind; float ax, ay; } HudPlace;      // for a marker: the point that belongs on the target
typedef struct { unsigned long long look; float w, h, dx, dy; int hits; } HudPart; // dx, dy: from the icon's first part
typedef struct { HudPart p[8]; int n, age; } HudShape;    // p[0] is the first part. Age: how often it was seen
typedef struct { unsigned long long look; float x, y, w, h, ox, oy; int icon, run, doubt, first; } HudSpot; // one rectangle: its middle, size, way to its target, what it is, for how many frames, and for how many the rules said otherwise. First: it starts its icon
typedef struct { float ax, ay, vx, vy; const void *symbol; int distance, waits; } HudGoal; // one icon of a frame: its target, the texture of its symbol, whether it has a distance, and whether it waits at the edge
typedef struct { int shape, still; float x, y; } HudSeen; // where an icon was. Still: frames in a row at a tidy position
typedef struct {
    HudShape shape[48]; int shapes, oldest;
    HudSeen last[48], now[48]; int last_count, now_count; unsigned char taken[48];
    int open, cur; float x, y, ax, ay, x0, y0, x1, y1; unsigned used; // the icon being put together: its shape, the place of its first part, its target, its size so away
    HudSpot spot[128], was[128]; int spots, was_spots, held; float moved; // moved: how away the open icon went since the last frame, -1 if not known
    HudGoal goal[48], goal_was[48]; int goals, goals_was; const void *waiting[16]; int waiting_at; // waiting: the symbols of objectives, once seen
    int batch; HudPlace each[16];                         // for a step with the symbols of several icons: one place for each
} Hud;
static float hud_odd(float v) { return v - .25f * floorf(v * 4 + .5f); }  // distance from the nearest quarter
static int hud_tidy(float v) { return fabsf(hud_odd(v)) < .004f; }
static int hud_same(float a, float b) { return fabsf(hud_odd(a - b)) < .004f; }
static int hud_like(const HudPart *p, unsigned long long look, float w, float h) { return p->look == look && fabsf(p->w - w) < .01f && fabsf(p->h - h) < .01f; }
static int hud_waiting(const Hud *s, const void *symbol) { for (int i = 0; i < 16; i++) if (symbol && s->waiting[i] == symbol) return i + 1; return 0; }
static void hud_goals(Hud *s) { // at the end of a frame
    for (int i = 0; i < s->goals; i++) { HudGoal *g = &s->goal[i]; int k = hud_waiting(s, g->symbol);
        if (k && (fabsf(g->ax / 960 - 1) > 1.02f || fabsf(g->ay / 540 - 1) > 1.02f)) { s->waiting[k - 1] = NULL; k = 0; } // it left the picture, so it is something else by now
        else if (!k && g->symbol && g->distance) { s->waiting[s->waiting_at++ & 15] = g->symbol; k = 1; }
        g->waits = k || g->distance || (!g->symbol && g->waits); }
    memcpy(s->goal_was, s->goal, sizeof s->goal); s->goals_was = s->goals; s->goals = 0; }
// Does the icon with this target wait at the edge of the view? symbol: the texture if this part is the icon's symbol, else NULL. Call for every part of an icon.
static int hud_waits(Hud *s, float ax, float ay, float w, float h, unsigned long long look, const void *symbol) {
    HudGoal *g = NULL; for (int i = 0; i < s->goals && !g; i++) if (fabsf(s->goal[i].ax - ax) < 2 && fabsf(s->goal[i].ay - ay) < 2) g = &s->goal[i];
    int old = -1; float best = 150; for (int i = 0; i < s->goals_was; i++) { const HudGoal *q = &s->goal_was[i]; float d = fabsf(q->ax + q->vx - ax) + fabsf(q->ay + q->vy - ay); if (d < best) { best = d; old = i; } }
    if (!g && s->goals < 48) { g = &s->goal[s->goals++]; *g = (HudGoal){ ax, ay, old < 0 ? 0 : ax - s->goal_was[old].ax, old < 0 ? 0 : ay - s->goal_was[old].ay, NULL, 0, old < 0 ? !(symbol || ((unsigned)(look >> 32) == 0x31282676 && fabsf(h - 109.5f) < .01f) || ((unsigned)(look >> 32) == 0x787385cf && fabsf(h - 39) < .01f)) : s->goal_was[old].waits }; } if (!g) return 1;
    if (symbol) { g->symbol = symbol; g->waits = hud_waiting(s, symbol) || g->distance; }
    if ((unsigned)(look >> 32) == 0x26b85ead || ((unsigned)(look >> 32) == 0x31282676 && fabsf(w - 30) < .01f && fabsf(h - 9) < .01f)) g->distance = g->waits = 1;
    return g->waits; }
static void hud_frame(Hud *s) { hud_goals(s); memcpy(s->last, s->now, sizeof s->now); s->last_count = s->now_count; s->now_count = 0; s->open = 0; memset(s->taken, 0, sizeof s->taken); memcpy(s->was, s->spot, sizeof s->spot); s->was_spots = s->spots; s->spots = 0; s->held = 0; }
// The symbol of every room and objective is this square. At the edge of the view the game holds it at a tidy place, so the odd fraction alone does not find it.
static int hud_symbol(unsigned long long look, float w, float h) { return (unsigned)(look >> 32) == 0x31282676 && fabsf(w - 58.5f) < .01f && fabsf(h - 58.5f) < .01f; }
static int hud_gun(unsigned long long look) { unsigned k = (unsigned)(look >> 32); return k == 0x40b47c19 || k == 0x057a6559 || k == 0x430c04e8; }
// The round or square part of an icon sits on the target.
static void hud_target(const Hud *s, const HudShape *k, float *ox, float *oy) {
    const HudPart *a = &k->p[0], *b = NULL; *ox = a->w / 2; *oy = a->h / 2; if (fabsf(a->w - a->h) < .01f) return;
    unsigned shader = (unsigned)(a->look >> 32); if (shader == 0x31282676 && fabsf(a->h - 109.5f) < .01f) { *ox = 79.395f; *oy = 45; return; } // the box and the label of a room: their symbol is drawn last, but always here
    if (shader == 0x787385cf && fabsf(a->h - 39) < .01f) { *ox = 3; *oy = 19.5f; return; }
    for (int i = 1; i < k->n; i++) if (fabsf(k->p[i].w - k->p[i].h) < .01f && (!b || k->p[i].hits > b->hits)) b = &k->p[i];
    if (!b) for (int j = 0; j < s->shapes && !b; j++) { const HudShape *q = &s->shape[j]; if (q == k || q->p[0].look != a->look || fabsf(q->p[0].h - a->h) > .01f) continue; // the same kind with a longer name
        for (int i = 1; i < q->n; i++) if (fabsf(q->p[i].w - q->p[i].h) < .01f && (!b || q->p[i].hits > b->hits)) b = &q->p[i]; }
    if (b) { *ox = b->dx + b->w / 2; *oy = b->dy + b->h / 2; }
}
static void hud_grow(Hud *s, float x0, float y0, float x1, float y1) { s->x0 = fminf(s->x0, x0); s->x1 = fmaxf(s->x1, x1); s->y0 = fminf(s->y0, y0); s->y1 = fmaxf(s->y1, y1); }
// A part that the rules for tidy parts do not take: does it belong to the open icon? It must be small and stand in or right beside it.
// Something that stood still while the icon moved is the fixed HUD.
static int hud_loose(Hud *s, float x0, float y0, float x1, float y1, unsigned long long look) {
    float x = (x0 + x1) / 2, y = (y0 + y1) / 2; int fixed = 0; for (int i = 0; i < s->was_spots; i++) if (s->was[i].look == look && fabsf(s->was[i].x - x) < .02f && fabsf(s->was[i].y - y) < .02f) fixed = 1;
    if (!s->open || (fixed && s->moved > .1f) || x1 - x0 > 150 || y1 - y0 > 90) return 0;
    return x > s->x0 - 24 && x < s->x1 + 24 && y > s->y0 - 24 && y < s->y1 + 24;
}
// What a rectangle was in the last frames counts more than one odd frame. An icon stays an icon, and a part of the fixed HUD stays there, until the rules say otherwise three times in a row.
static const HudSpot *hud_before(const Hud *s, float x, float y, float w, float h, unsigned long long look, float *away) {
    const HudSpot *o = NULL; float best = 60;
    for (int i = 0; i < s->was_spots; i++) { const HudSpot *q = &s->was[i]; float d = fabsf(q->x - x) + fabsf(q->y - y) + 4 * (fabsf(q->w - w) + fabsf(q->h - h)); if (q->look == look && fabsf(q->w - w) < 4 && fabsf(q->h - h) < 4 && d < best) { best = d; o = q; } }
    *away = best; return o;
}
static HudPlace hud_settle(Hud *s, HudPlace r, const HudSpot *o, float away, int first, float x0, float y0, float x1, float y1, unsigned long long look) {
    float x = (x0 + x1) / 2, y = (y0 + y1) / 2; int icon = r.kind == HUD_MARKER; HudSpot n = { look, x, y, x1 - x0, y1 - y0, r.ax - x, r.ay - y, icon, 1, 0, first };
    if (o && o->icon == icon) { n.run = o->run + 1;
        if (icon && first && o->run >= 2 && o->doubt < 2 && fabsf(n.ox - o->ox) + fabsf(n.oy - o->oy) > .5f) { n.doubt = o->doubt + 1; n.ox = o->ox; n.oy = o->oy; s->ax = r.ax = x + o->ox; s->ay = r.ay = y + o->oy; } } // its target does not move to another part of it at once
    else if (o && o->doubt < 2 && (o->icon ? o->run >= 2 : o->run >= 10 && away < .1f)) { n.icon = o->icon; n.run = o->run; n.doubt = o->doubt + 1; n.ox = o->ox; n.oy = o->oy; n.first = o->first;
        if (o->icon) { r.kind = HUD_MARKER; r.ax = x + o->ox; r.ay = y + o->oy; s->held = 1; s->ax = r.ax; s->ay = r.ay; s->x0 = x0; s->x1 = x1; s->y0 = y0; s->y1 = y1; } else { r.kind = HUD_NARROW; s->open = 0; } }
    if (s->spots < 128) s->spot[s->spots++] = n;
    return r;
}
// One rectangle with tidy sizes: part of the open icon, the first part of the next one, or neither.
static HudPlace hud_flat(Hud *s, float x0, float y0, float w, float h, unsigned long long look) {
    HudPlace r = { HUD_NARROW, 0, 0 }; float x1 = x0 + w, y1 = y0 + h, tol = .02f + (fabsf(x0) + fabsf(y0)) * 3e-7f; int odd = !hud_tidy(x0) + !hud_tidy(y0), start = -1, known = -1; float best = 200;
    HudShape *k = s->open ? &s->shape[s->cur] : NULL;
    if (k) for (int i = 1; i < k->n; i++) if (!(s->used >> i & 1) && hud_like(&k->p[i], look, w, h) && fabsf(x0 - s->x - k->p[i].dx) < tol && fabsf(y0 - s->y - k->p[i].dy) < tol) { // exactly where it was before
        s->used |= 1u << i; k->p[i].hits++; hud_grow(s, x0, y0, x1, y1); r.kind = HUD_MARKER; r.ax = s->ax; r.ay = s->ay; return r; }
    for (int i = 0; i < s->shapes; i++) if (hud_like(&s->shape[i].p[0], look, w, h)) start = i;
    if (start >= 0) for (int i = 0; i < s->last_count; i++) if (s->last[i].shape == start && !s->taken[i]) { float d = fabsf(s->last[i].x - x0) + fabsf(s->last[i].y - y0); if (d < best) { best = d; known = i; } }
    if (k && odd && x0 < s->x1 + 40 && x1 > s->x0 - 40 && y0 < s->y1 + 40 && y1 > s->y0 - 40 && hud_same(y0, s->y) && !(k->age > 3 && start >= 0)) { // a part not seen before
        const HudPart *a = &k->p[0]; int twice = a->look == look && fabsf(a->h - h) < .01f && (fabsf(a->w - w) < .01f || w > h); // an icon has no second first part: this is the next icon
        for (int i = 1; i < k->n; i++) if ((s->used >> i & 1) && hud_like(&k->p[i], look, w, h)) twice = 1;
        if (!twice) {
            int at = k->n < 8 ? k->n++ : 1; if (k->n == 8 && at == 1) for (int i = 2; i < 8; i++) if (k->p[i].hits < k->p[at].hits) at = i;
            k->p[at] = (HudPart){ look, w, h, x0 - s->x, y0 - s->y, 1 }; s->used |= 1u << at; hud_grow(s, x0, y0, x1, y1); r.kind = HUD_MARKER; r.ax = s->ax; r.ay = s->ay; return r; }
    }
    s->open = 0; if (w < 16 && h < 16) return r; // the corner of a box, such as the one around a conversation
    if (!(odd == 2 || (odd && (known >= 0 || (start >= 0 && s->shape[start].age > 10) || hud_symbol(look, w, h))) || (known >= 0 && (s->last[known].still < 10 || hud_symbol(look, w, h)))) || s->now_count >= 48) return r;
    if (start < 0) { if (s->shapes < 48) start = s->shapes++; else { start = s->oldest; s->oldest = (s->oldest + 1) % 48; for (int i = 0; i < s->last_count; i++) if (s->last[i].shape == start) s->last[i].shape = -1; for (int i = 0; i < s->now_count; i++) if (s->now[i].shape == start) s->now[i].shape = -1; }
        s->shape[start] = (HudShape){ .p = { { look, w, h, 0, 0, 1 } }, .n = 1 }; }
    k = &s->shape[start]; k->age++; s->moved = known >= 0 ? best : -1; if (known >= 0) s->taken[known] = 1; s->now[s->now_count++] = (HudSeen){ start, odd ? 0 : known >= 0 ? s->last[known].still + 1 : 1, x0, y0 };
    float ox, oy; hud_target(s, k, &ox, &oy); s->open = 1; s->cur = start; s->used = 1; s->x = x0; s->y = y0; s->ax = x0 + ox; s->ay = y0 + oy; s->x0 = x0; s->x1 = x1; s->y0 = y0; s->y1 = y1;
    r.kind = HUD_MARKER; r.ax = s->ax; r.ay = s->ay; return r;
}
static HudPlace hud_place(Hud *s, const float *v, int corners, unsigned long long look) {
    HudPlace r = { HUD_NARROW, 0, 0 }; s->batch = 0; if (corners < 4) { s->open = 0; return r; }
    float x0 = v[0], x1 = v[0], y0 = v[1], y1 = v[1], z = 0; const float *c = v;
    for (int i = 0; i < corners; i++, c += 8) { x0 = fminf(x0, c[0]); x1 = fmaxf(x1, c[0]); y0 = fminf(y0, c[1]); y1 = fmaxf(y1, c[1]); z = fmaxf(z, fabsf(c[2])); }
    float w = x1 - x0, h = y1 - y0; if (hud_gun(look)) { s->open = 0; return r; }
    int several = corners > 4 && corners <= 64 && corners % 4 == 0 && z < 1; // perhaps the symbols of several icons
    if (!several && !(w < 1e5f && h < 1e5f)) { s->open = 0; return r; }
    if (x0 > 9000 || x1 < -9000 || y0 > 9000 || y1 < -9000) { s->open = 0; return r; } // behind the camera. Never seen, and too away out for exact distances
    // The symbols of several icons in one step: all tidy in size, and either of a known kind or clearly apart. Parts of the ammo counter lie on top of each other instead.
    // One of them can be behind the camera, millions away. It must not decide about the others.
    if (several) {
        int n = corners / 4, known = 0, apart = 1, odd = 0, gone = 0; unsigned away = 0; float q[16][4];
        for (int i = 0; i < n; i++) { const float *p = v + i * 32; q[i][0] = q[i][2] = p[0]; q[i][1] = q[i][3] = p[1]; for (int j = 1; j < 4; j++) { q[i][0] = fminf(q[i][0], p[j * 8]); q[i][1] = fminf(q[i][1], p[j * 8 + 1]); q[i][2] = fmaxf(q[i][2], p[j * 8]); q[i][3] = fmaxf(q[i][3], p[j * 8 + 1]); }
            if (q[i][0] > 9000 || q[i][2] < -9000 || q[i][1] > 9000 || q[i][3] < -9000) { away |= 1u << i; gone++; continue; }
            float a = q[i][2] - q[i][0], b = q[i][3] - q[i][1]; if (a < 16 || fabsf(a - b) > .01f || !hud_tidy(a)) { n = 0; break; } odd += !hud_tidy(q[i][0]) || !hud_tidy(q[i][1]); int found = 0;
            for (int j = 0; j < s->shapes && !found; j++) for (int m = 0; m < s->shape[j].n; m++) if (hud_like(&s->shape[j].p[m], look, a, b)) { found = 1; break; } known += found;
            for (int j = 0; j < i; j++) if (!(away >> j & 1) && fabsf(q[i][0] - q[j][0]) < 24 && fabsf(q[i][1] - q[j][1]) < 24) apart = 0; }
        if (n > gone && odd * 2 >= n - gone && (known == n - gone || apart)) {
            for (int i = 0; i < n; i++) { if (away >> i & 1) { s->each[i] = (HudPlace){ HUD_NARROW, 0, 0 }; continue; } s->each[i] = hud_flat(s, q[i][0], q[i][1], q[i][2] - q[i][0], q[i][3] - q[i][1], look); if (s->each[i].kind == HUD_MARKER && r.kind != HUD_MARKER) r = s->each[i]; }
            if (r.kind == HUD_MARKER) s->batch = n;
            return r; }
        if (!(w < 1e5f && h < 1e5f)) { s->open = 0; return r; }
    }
    // Backgrounds move a little, and grow into place when a menu opens. They stay covers while they do, or the sides would flicker or fill in late.
    if ((x0 <= 4 && x1 >= 1916) || (corners <= 64 && ((x0 <= 60 && x1 >= 1860) || (w >= 1500 && h >= 800)))) { s->open = 0; r.kind = HUD_COVER; return r; }
    if (corners == 4 && (unsigned)(look >> 32) == 0x31282676 && w > 26 && w < 39 && fabsf(hypotf(v[8] - v[0], v[9] - v[1]) - 27) < .02f && fabsf(hypotf(v[16] - v[8], v[17] - v[9]) - 27) < .02f) // the arrow of an objective
        for (int i = 0; i < s->spots; i++) { const HudSpot *q = &s->spot[i]; if (q->icon && hud_symbol(q->look, q->w, q->h) && hypotf(q->x - (x0 + x1) / 2, q->y - (y0 + y1) / 2) < 60) { r.kind = HUD_MARKER; r.ax = q->x + q->ox; r.ay = q->y + q->oy; return r; } }
    if (z < 1 && corners == 4 && w > 2 && h > 2) {
        int pulse = 0; float x = (x0 + x1) / 2, y = (y0 + y1) / 2; for (int i = 0; i < s->was_spots; i++) { const HudSpot *q = &s->was[i]; if (q->look == look && fabsf(q->x - x) < .02f && fabsf(q->y - y) < .02f && fabsf(q->w - w) > .001f && fabsf(q->w - w) < 20) pulse = 1; }
        float away; const HudSpot *o = hud_before(s, x, y, w, h, look, &away); int open = s->open, cur = s->cur, first = 0; unsigned used = s->used; s->held = 0;
        int joins = open && o && o->icon && !o->first && hud_loose(s, x0, y0, x1, y1, look); // it belonged to an icon before, and one is open right here
        if (!joins && !pulse && hud_tidy(w) && hud_tidy(h)) { r = hud_flat(s, x0, y0, w, h, look); first = r.kind == HUD_MARKER && s->used == 1; }
        if (r.kind != HUD_MARKER && open) { s->open = open; s->cur = cur; s->used = used; if (joins || hud_loose(s, x0, y0, x1, y1, look)) { r.kind = HUD_MARKER; r.ax = s->ax; r.ay = s->ay; } else s->open = 0; }
        return hud_settle(s, r, o, away, first, x0, y0, x1, y1, look); }
    if ((s->open || s->held) && corners > 4 && z < 1 && hud_tidy(x0) && hud_tidy(y0) && x0 < s->x1 + 40 && x1 > s->x0 - 40 && y0 < s->y1 + 40 && y1 > s->y0 - 40) { hud_grow(s, x0, y0, x1, y1); r.kind = HUD_MARKER; r.ax = s->ax; r.ay = s->ay; return r; } // its text
    s->open = s->held = 0; return r;
}
