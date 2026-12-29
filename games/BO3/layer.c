// Black Ops III graphics-layer trial. A d3d11.dll that passes everything to Windows' own d3d11.dll.
// The fix is always on. The released build has no keys and records nothing. Only the private recorder build does: F9 the fix on and off,
// F8 its 3D camera part, F10 record one frame to files. It also makes a few recordings by itself.
// It changes only Direct3D's own objects. It never reads or writes the game's code, values or files.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <stdio.h>
#include <stddef.h>
#include <math.h>
#include "shaders.h"
#include "exports.h"
#include "hud.h"

#ifdef CLIPS // the private recording build, see clips.h. Never release it
#define TEST_NAME " PRIVATE TEST 4"
#define CLIP(...) __VA_ARGS__
#else
#define TEST_NAME ""
#define CLIP(...)
#endif
#define SLOT(type, name) (offsetof(type, name) / sizeof(void *))
__attribute__((used)) static const char tag[] = "COD-ULTRAWIDE-B3-LAYER 1.4.0" TEST_NAME; // the installer only replaces or removes a file with this text
static HMODULE self, real;
#ifdef RECORDER // a build for finding problems: it records frames by itself, writes a trace file and has the keys F8, F9 and F10. Never release it
#define AUTO 1
#else
#define AUTO 0
#endif
static CRITICAL_SECTION lock;
static wchar_t folder[MAX_PATH];
static FILE *logfile;
static int test_off, test_capture, test_pointer, test_icons, quick = 1;

static void say(const char *f, ...) {
    EnterCriticalSection(&lock);
    if (!logfile) { wchar_t p[MAX_PATH + 40]; _snwprintf(p, MAX_PATH + 40, L"%lsCOD-Ultrawide-BO3-layer.log", folder); logfile = _wfopen(p, L"w"); }
    if (logfile) { va_list a; va_start(a, f); fprintf(logfile, "%lu ms  ", GetTickCount()); vfprintf(logfile, f, a); fputc('\n', logfile); fflush(logfile); va_end(a); }
    LeaveCriticalSection(&lock);
}

// ---- pass-through exports
void *targets[EXPORT_COUNT];
static HMODULE load_real(void) {
    if (!real) { wchar_t p[MAX_PATH]; UINT n = GetSystemDirectoryW(p, MAX_PATH - 12); wcscpy(p + n, L"\\d3d11.dll"); real = LoadLibraryW(p); }
    return real;
}
void *resolve(int i) { void *f = (void *)GetProcAddress(load_real(), export_names[i]); if (f) targets[i] = f; return f; }

// ---- in-place method-table hooks
typedef struct { void **table; int slot; void *old, *mine; } Hook;
static Hook hooks[512]; static int hook_count;
static void write_slot(void **p, void *v) { DWORD o; if (VirtualProtect(p, 8, PAGE_READWRITE, &o)) { InterlockedExchangePointer(p, v); VirtualProtect(p, 8, o, &o); } }
static void hook(void *object, int slot, void *mine) {
    void **t = *(void ***)object;
    EnterCriticalSection(&lock);
    int known = 0;
    for (int i = 0; i < hook_count; i++) if (hooks[i].table == t && hooks[i].slot == slot) { known = 1; if (t[slot] != mine) { hooks[i].old = t[slot]; write_slot(t + slot, mine); } }
    if (!known && hook_count < 512) { hooks[hook_count] = (Hook){ t, slot, t[slot], mine }; MemoryBarrier(); hook_count++; write_slot(t + slot, mine); }
    LeaveCriticalSection(&lock);
}
static void *old(void *object, int slot) { void **t = *(void ***)object; for (int i = 0; i < hook_count; i++) if (hooks[i].table == t && hooks[i].slot == slot) return hooks[i].old; return NULL; }

// ---- one-frame capture
// Windows keeps a context's method table inside the object and rewrites entries as it goes, so changing entries there does not last.
// For the recorded frame each context gets a table of ours. It calls whatever entry is current in the original one.
#define TABLE 256
extern void *const ctx_thunks[TABLE];
static struct { ID3D11DeviceContext *c; void **original, **ours; } contexts[64]; static volatile LONG context_count;
static void *context_old(void *c, int slot) { for (int i = 0; i < context_count; i++) if (contexts[i].c == c) return contexts[i].original[slot]; return (*(void ***)c)[slot]; }
static volatile LONG capturing; static int frame_no;
static int fix = 1, wide = 1;      // F9, F8 in the recorder build only
static UINT screen_w, screen_h;    // size of the final picture
static double narrow = 1;          // 16:9 width as a part of the real width, .5 at 32:9
static void *back_id;              // the final picture, only compared, never used
static volatile LONG ui_phase, ui_steps, cameras_changed; // since the last frame
static BYTE *blob; static size_t blob_len; // every constant buffer written during a recording
static char *rows; static size_t row_len; static LONG sequence;
#define ROW_CAP (48u << 20)
static void row(const char *f, ...) {
    EnterCriticalSection(&lock);
    if (rows && row_len + 1024 < ROW_CAP) { va_list a; va_start(a, f); int n = _vsnprintf(rows + row_len, 1000, f, a); va_end(a); if (n > 0) row_len += n; }
    LeaveCriticalSection(&lock);
}
static void keep(void *res, const void *data, UINT n) {
    EnterCriticalSection(&lock);
    if (blob && blob_len + n + 16 < ROW_CAP) { UINT h[4] = { (UINT)sequence, n, (UINT)(ULONG_PTR)res, 0x42435755 }; memcpy(blob + blob_len, h, 16); memcpy(blob + blob_len + 16, data, n); blob_len += 16 + n; }
    LeaveCriticalSection(&lock);
}
// For telling mission markers from the rest of the HUD: what each HUD step was drawn with.
typedef struct { UINT magic, step, kind, slot, bytes, stride, at; } Part;
static Part parts[8192]; static UINT part_tex[8192][32]; static int part_count; static UINT part_at; static ID3D11Buffer *parts_buffer; static __thread UINT at_index, at_first; static __thread INT at_base;
#define PARTS_SIZE (16u << 20)
typedef struct { UINT slot, w, h, format; void *id; } Tex; static int textures(ID3D11DeviceContext *c, Tex *t);
static void copy_part(ID3D11DeviceContext *c, ID3D11Buffer *b, UINT kind, UINT slot, UINT from, UINT bytes, UINT stride) {
    D3D11_BUFFER_DESC d; ID3D11Buffer_GetDesc(b, &d); if (from >= d.ByteWidth) return; bytes = min(min(bytes, d.ByteWidth - from), 16384u);
    if (part_count >= 8192 || part_at + bytes > PARTS_SIZE || !bytes) return;
    D3D11_BOX x = { from, 0, 0, from + bytes, 1, 1 }; ID3D11DeviceContext_CopySubresourceRegion(c, (ID3D11Resource *)parts_buffer, 0, part_at, 0, 0, (ID3D11Resource *)b, 0, &x);
    parts[part_count++] = (Part){ 0x54524150, (UINT)sequence, kind, slot, bytes, stride, part_at }; part_at = (part_at + bytes + 15) & ~15u;
}
static void ui_details(ID3D11DeviceContext *c, UINT count, UINT instances) {
    if (!parts_buffer || ID3D11DeviceContext_GetType(c) != D3D11_DEVICE_CONTEXT_IMMEDIATE) return;
    ID3D11Buffer *b[4] = {0}; UINT st[4] = {0}, of[4] = {0}; ID3D11DeviceContext_IAGetVertexBuffers(c, 0, 4, b, st, of);
    for (UINT i = 0; i < 4; i++) if (b[i]) { copy_part(c, b[i], 1, i, of[i] + max(at_base, 0) * st[i], count * max(st[i], 4u), st[i]); copy_part(c, b[i], 2, i, of[i] + at_first * st[i], instances * max(st[i], 4u), st[i]); ID3D11Buffer_Release(b[i]); }
    ID3D11Buffer *ib = NULL; DXGI_FORMAT f; UINT o; ID3D11DeviceContext_IAGetIndexBuffer(c, &ib, &f, &o); if (ib) { UINT z = f == DXGI_FORMAT_R32_UINT ? 4 : 2; copy_part(c, ib, 3, 0, o + at_index * z, count * z, z); ID3D11Buffer_Release(ib); }
    ID3D11Buffer *k[8] = {0}; ID3D11DeviceContext_VSGetConstantBuffers(c, 0, 8, k); for (UINT i = 0; i < 8; i++) if (k[i]) { copy_part(c, k[i], 4, i, 0, 4096, 0); ID3D11Buffer_Release(k[i]); }
    ID3D11ShaderResourceView *v = NULL; ID3D11DeviceContext_VSGetShaderResources(c, 0, 1, &v);
    if (v) { ID3D11Resource *q = NULL; ID3D11Buffer *w = NULL; ID3D11ShaderResourceView_GetResource(v, &q); D3D11_SHADER_RESOURCE_VIEW_DESC d; ID3D11ShaderResourceView_GetDesc(v, &d);
        if (q && SUCCEEDED(ID3D11Resource_QueryInterface(q, &IID_ID3D11Buffer, (void **)&w))) { D3D11_BUFFER_DESC e; ID3D11Buffer_GetDesc(w, &e); UINT z = e.StructureByteStride; if (!z) z = 16; UINT base = d.ViewDimension == D3D11_SRV_DIMENSION_BUFFER ? d.Buffer.FirstElement * z : 0; copy_part(c, w, 5, 0, base + at_first * z, max(instances, 16u) * z, z); ID3D11Buffer_Release(w); }
        if (q) ID3D11Resource_Release(q); ID3D11ShaderResourceView_Release(v); }
    Tex t[8]; int n = textures(c, t); if (n && part_count < 8192 && part_at + sizeof t <= PARTS_SIZE) { Part *p = &parts[part_count++]; *p = (Part){ 0x54524150, (UINT)sequence, 6, 0, n * sizeof(Tex), sizeof(Tex), ~0u }; memcpy(part_tex[part_count - 1], t, n * sizeof(Tex)); }
}
// Which textures a HUD step reads. Videos are three single-colour planes, one full size and two half size.
static int textures(ID3D11DeviceContext *c, Tex *t) {
    ID3D11ShaderResourceView *v[8] = {0}; int n = 0; ID3D11DeviceContext_PSGetShaderResources(c, 0, 8, v);
    for (UINT i = 0; i < 8; i++) if (v[i]) { ID3D11Resource *q = NULL; ID3D11Texture2D *x = NULL; ID3D11ShaderResourceView_GetResource(v[i], &q);
        if (q && SUCCEEDED(ID3D11Resource_QueryInterface(q, &IID_ID3D11Texture2D, (void **)&x))) { D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(x, &d); t[n++] = (Tex){ i, d.Width, d.Height, d.Format, q }; ID3D11Texture2D_Release(x); }
        if (q) ID3D11Resource_Release(q); ID3D11ShaderResourceView_Release(v[i]); }
    return n;
}
static int last_steps, last_covers, on_black; static float last_shape; static LONG frame_count, count_kept; // last_...: of the frame before
static int is_video(ID3D11DeviceContext *c) {
    Tex t[8]; int n = textures(c, t); for (int i = 0; i < n; i++) if ((t[i].format == DXGI_FORMAT_R8_UNORM || t[i].format == DXGI_FORMAT_R8_TYPELESS) && t[i].w >= 480 && fabs((double)t[i].w / t[i].h - 16.0 / 9) < 0.2) {
        int half = 0; for (int k = 0; k < n; k++) half += t[k].format == t[i].format && abs((int)t[k].w * 2 - (int)t[i].w) < 32 && abs((int)t[k].h * 2 - (int)t[i].h) < 32; if (half >= 2) return 1; }
    // Or one uncompressed 16:9 picture. The HUD's own pictures are all compressed, and copies of the screen have the screen's shape.
    int big = -1; for (int i = 0; i < n; i++) if (big < 0 || t[i].w > t[big].w) big = i;
    return big >= 0 && last_steps < 60 && t[big].w >= 480 && fabs((double)t[big].w / t[big].h - 16.0 / 9) < 0.03 && !(t[big].format >= 70 && t[big].format <= 84) && !(t[big].format >= 94 && t[big].format <= 99);
}
static int making_own; static __thread int placed_as; // how the current HUD step was placed, for recordings
typedef struct { void *shader; unsigned long long hash; } Named;
static Named names[1 << 16];
static void name_shader(void *s, const void *code, SIZE_T n) {
    unsigned long long h = 1469598103934665603ull; for (SIZE_T i = 0; i < n; i++) h = (h ^ ((const BYTE *)code)[i]) * 1099511628211ull;
    unsigned k = (unsigned)(((ULONG_PTR)s >> 4) * 2654435761u) >> 16;
    EnterCriticalSection(&lock);
    for (int i = 0; i < 65535; i++, k = (k + 1) & 65535) if (!names[k].shader || names[k].shader == s) { names[k].hash = h; names[k].shader = s; break; }
    LeaveCriticalSection(&lock);
}
static unsigned long long shader_name(void *s) {
    if (!s) return 0; unsigned k = (unsigned)(((ULONG_PTR)s >> 4) * 2654435761u) >> 16;
    for (int i = 0; i < 65535 && names[k].shader; i++, k = (k + 1) & 65535) if (names[k].shader == s) return names[k].hash;
    return 1;
}
static void draw_row(ID3D11DeviceContext *c, const char *kind, UINT count, UINT instances) {
    if (!capturing) return;
    ID3D11RenderTargetView *rt = NULL; ID3D11DepthStencilView *ds = NULL; ID3D11VertexShader *vs = NULL; ID3D11PixelShader *ps = NULL; ID3D11BlendState *bs = NULL;
    D3D11_VIEWPORT v[16] = {{0}}; UINT nv = 16, mask; float bf[4]; int w = 0, h = 0, fmt = 0, blend = 0; void *res = NULL;
    ID3D11DeviceContext_OMGetRenderTargets(c, 1, &rt, &ds); ID3D11DeviceContext_RSGetViewports(c, &nv, v);
    ID3D11DeviceContext_VSGetShader(c, &vs, NULL, NULL); ID3D11DeviceContext_PSGetShader(c, &ps, NULL, NULL); ID3D11DeviceContext_OMGetBlendState(c, &bs, bf, &mask);
    if (bs) { D3D11_BLEND_DESC d; ID3D11BlendState_GetDesc(bs, &d); blend = d.RenderTarget[0].BlendEnable; }
    if (rt) {
        ID3D11Resource *r = NULL; ID3D11Texture2D *t = NULL; ID3D11RenderTargetView_GetResource(rt, &r); res = r;
        if (r && SUCCEEDED(ID3D11Resource_QueryInterface(r, &IID_ID3D11Texture2D, (void **)&t))) { D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(t, &d); w = d.Width; h = d.Height; fmt = d.Format; ID3D11Texture2D_Release(t); }
        if (r) ID3D11Resource_Release(r);
    }
    row("%ld,%p,%s,%u,%u,%p,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%016llx,%016llx,,,,\n", InterlockedIncrement(&sequence), c, kind, count, instances, res, w, h, fmt, ds != NULL, blend,
        nv ? v[0].TopLeftX : 0, nv ? v[0].TopLeftY : 0, nv ? v[0].Width : 0, nv ? v[0].Height : 0, shader_name(vs), shader_name(ps));
    if (ui_phase && res == back_id) ui_details(c, count, instances);
    if (rt) ID3D11RenderTargetView_Release(rt); if (ds) ID3D11DepthStencilView_Release(ds); if (vs) ID3D11VertexShader_Release(vs); if (ps) ID3D11PixelShader_Release(ps); if (bs) ID3D11BlendState_Release(bs);
}
// Camera matrices are 4x4 blocks whose first two axes are at right angles and differ in length by the picture shape.
// Returns 1 for a camera, 2 for its inverse. *across is the sideways axis: every 4th number (0) or 4 in a row (1).
static int camera_at(const float *p, double shape, double slack, int *across, double *scale) {
    for (int t = 0; t < 2; t++) {
        double a[3], b[3], la = 0, lb = 0, dot = 0;
        for (int k = 0; k < 3; k++) { a[k] = t ? p[k] : p[k * 4]; b[k] = t ? p[4 + k] : p[k * 4 + 1]; la += a[k] * a[k]; lb += b[k] * b[k]; dot += a[k] * b[k]; }
        la = sqrt(la); lb = sqrt(lb); if (!(la > 0.01 && la < 100 && lb > 0.01 && lb < 100) || fabs(dot) > 0.002 * la * lb) continue;
        *across = t; *scale = la; if (fabs(lb / la - shape) < slack) return 1; if (fabs(la / lb - shape) < slack) return 2;
    }
    return 0;
}
static void find_cameras(void *c, void *res, const float *m, UINT size) {
    static const double shapes[] = { 16.0 / 9, 32.0 / 9, 64.0 / 27 }; int n = size / 4, found = 0;
    for (int i = 0; i + 16 <= n && found < 16; i += 4) for (int k = 0; k < 3; k++) {
        int t, what; double la; if (!(what = camera_at(m + i, shapes[k], shapes[k] * 0.002, &t, &la))) continue;
        row("%ld,%p,%s,,,%p,,,,,,,,,,,,%u,%d,%.4f,%.4f\n", InterlockedIncrement(&sequence), c, what == 1 ? "camera" : "inverse", res, size, i * 4, shapes[k], la); found++; break;
    }
}
// The camera fix. The game leaves out what its own view cannot see, so a view that is only widened has gaps at the sides.
// With the game's Field of View at 120, its 16:9 view is about as wide as a normal 32:9 view: keep that width and take a normal height out of it.
// x is the sideways scale the game's camera has at 16:9; a bigger number is a narrower view. HIP is where Field of View 80 lands on this screen.
//   x up to HIP:        keep the width, nothing is missing at the sides
//   above 2 x HIP:      widen to the real shape, as in test 2 (menus, aiming, scenes with a view of their own)
//   between:            hold the view at HIP, so nothing jumps while the game zooms
// Cameras that already have the screen's shape go through the same rule, so a high Field of View does not make them too wide.
#define IS_CAMERA_SIZE(n) ((n) == 3024 || (n) == 240)
#define IS_VIEW_SIZE(n) (IS_CAMERA_SIZE(n) || (n) == 2016) // blocks that hold the view's scale as plain numbers
// At setting 120 the game's own view is 113.7 wide, which is x = 0.653. Tests 3 to 5 showed 6% more than that, so things flickered at the very edges
// while turning. Now the view stays 1% inside of what the game prepares.
#define HIP max(2.1835 * narrow * 9 / 16, 0.6596)
#define INSIDE 1.01
static double turn_x = 1, turn_y = 1; // what the camera fix does to places on the screen, for world icons
// Scenes with a 16:9 camera of their own, as when leaving the safehouse. The game prepares only what its own view shows, so a widened view is half empty.
// They keep their 16:9 picture, with black at the sides. A zoom with a gun changes the view step by step, a scene cuts to it: that tells them apart.
static int boxed, normal_frames, no_camera; static double last_g;
static void box_or_not(double g) { // g: the camera's sideways scale at 16:9, once a frame
    static int zooming, boxed_for; int menu = last_steps >= 60, cut = !last_g || fabs(g / last_g - 1) > 0.3, main_menu = normal_frames < 100 && g > 3.4 && g < 4;
    if (g < 1.33) { if (g < 0.72) { normal_frames++; zooming = 0; } else if (!cut) zooming = 1; boxed = 0; }
    else { if (cut || menu) zooming = 0; if (boxed) { if (menu && ++boxed_for < 100) boxed = 0; } else if (!menu && !zooming && !main_menu) { boxed = 1; boxed_for = 0; say("A 16:9 scene, Field of View %.1f: black at the sides", 114.59156 * atan(1 / g)); } if (!menu) boxed_for++; }
    last_g = g;
}
CLIP(static void clip_camera(const float *m, UINT offset, UINT size, int what); static void clip_before(const float *m, UINT n); static void clip_after(void *r, UINT n);)
static float seen_x, seen_shape, given_x; // the first camera of the frame, for the log
static int widen(float *m, UINT size) {
    int n = size / 4, changed = 0; double aspect = 16.0 / 9 / narrow;
    for (int i = 0; i + 16 <= n; i += 4) {
        int t, what; double la, shape = 16.0 / 9; what = camera_at(m + i, shape, 0.004, &t, &la); if (!what) { shape = aspect; what = camera_at(m + i, shape, 0.008, &t, &la); } if (!what) continue;
        double x = what == 1 ? la : 1 / la, y = x * shape; if (x < 0.15 || x > 60) continue; // blur steps hold small numbers in the same pattern
        CLIP(clip_camera(m + i, i * 4, size, what);) double g = y * 9 / 16; if (!seen_shape) { if (shape < 1.8) box_or_not(g); else { boxed = 0; last_g = g; } }
        if (boxed) { if (!seen_shape) { seen_x = given_x = (float)x; seen_shape = (float)shape; turn_x = narrow; turn_y = 1; } i += 12; continue; }
        double nx = max(g * narrow, min(g * INSIDE, HIP)), kx = nx / x, ky = nx * aspect / y;
        if (!seen_shape) { seen_x = (float)x; given_x = (float)nx; seen_shape = (float)shape; turn_x = kx; turn_y = ky; }
        i += 12; if (fabs(kx - 1) < 1e-4 && fabs(ky - 1) < 1e-4) continue;
        if (what == 2) { kx = 1 / kx; ky = 1 / ky; } for (int j = 0; j < 4; j++) { m[i - 12 + (t ? j : j * 4)] *= (float)kx; m[i - 12 + (t ? 4 + j : j * 4 + 1)] *= (float)ky; }
        changed++;
    }
    return changed;
}
// The view's scale also stands beside the matrices as plain numbers. Flat smoke, light beams and the like are placed with them, and are off if they keep the old view.
// All recordings have them in these places only, always after the first camera of the frame and with its height scale y. Anything else in these places stays as it is.
static LONG count_numbers; CLIP(static LONG frames_all;)
static int view_numbers(float *m, UINT size) { // call after widen
    static const struct { UINT size; int at, times; } places[] = { { 3024, 292, 2 }, { 3024, 294, 1 }, { 240, 56, 1 }, { 2016, 16, 1 }, { 2016, 62, 2 }, { 2016, 0, 0 } }; // times: they hold times / x and times / y, or x and y themselves for 0
    int changed = 0; double aspect = 16.0 / 9 / narrow, y = seen_x * seen_shape, ny = y * turn_y; if (!seen_shape || boxed || (fabs(turn_x - 1) < 1e-4 && fabs(turn_y - 1) < 1e-4)) return 0;
    for (int i = 0; i < (int)(sizeof places / sizeof *places); i++) { if (places[i].size != size) continue; float *a = m + places[i].at, *b = a + 1; int k = places[i].times;
        double u = fabs(*a), v = fabs(*b); if (!(u > 1e-4 && v > 1e-4 && u < 1e4 && v < 1e4) || fabs((k ? k / v : v) / y - 1) > 1e-3) continue; double shape = k ? u / v : v / u; if (fabs(shape * 9 / 16 - 1) > 0.004 && fabs(shape / aspect - 1) > 0.004) continue;
        *a = (float)copysign(k ? k * aspect / ny : ny / aspect, *a); *b = (float)copysign(k ? k / ny : ny, *b); changed++; }
    if (changed) InterlockedIncrement(&count_numbers); return changed;
}
#define WIDENING (fix && wide && narrow < 0.99)
static UINT cb_size(ID3D11Resource *r) {
    D3D11_RESOURCE_DIMENSION d; ID3D11Resource_GetType(r, &d); if (d != D3D11_RESOURCE_DIMENSION_BUFFER) return 0;
    D3D11_BUFFER_DESC b; ID3D11Buffer_GetDesc((ID3D11Buffer *)r, &b); return b.BindFlags & D3D11_BIND_CONSTANT_BUFFER ? b.ByteWidth : 0;
}
#define CV(m) SLOT(ID3D11DeviceContextVtbl, m)
#define OLD(m, c) ((__typeof__(((ID3D11DeviceContextVtbl *)0)->m))context_old(c, CV(m)))
// ---- the HUD's corner positions. The game writes them into a vertex buffer. For that buffer the game writes into a copy of ours first,
// Windows tells which pages changed, and those go on to the real buffer. The copy can then be read before each HUD step.
typedef struct { ID3D11Buffer *b; UINT size; BYTE *copy; void *real; } Corners;
static Corners corners[4]; static int corners_off; static double corners_ms; static LONG corners_maps;
static double ms(void) { static double f; LARGE_INTEGER t; if (!f) { QueryPerformanceFrequency(&t); f = 1000.0 / t.QuadPart; } QueryPerformanceCounter(&t); return t.QuadPart * f; }
static Corners *corners_of(void *b) { for (int i = 0; i < 4; i++) if (corners[i].b && (void *)corners[i].b == b) return &corners[i]; return NULL; }
static void corners_forget(void) { for (int i = 0; i < 4; i++) if (corners[i].b && !corners[i].real) { ID3D11Buffer_Release(corners[i].b); VirtualFree(corners[i].copy, 0, MEM_RELEASE); corners[i] = (Corners){0}; } }
static Corners *corners_watch(ID3D11DeviceContext *c, ID3D11Buffer *b) { // reads the whole buffer once, then keeps up
    D3D11_BUFFER_DESC d; ID3D11Buffer_GetDesc(b, &d); Corners *k = NULL; for (int i = 0; i < 4 && !k; i++) if (!corners[i].b) k = &corners[i];
    if (!k || d.ByteWidth > 64u << 20 || ID3D11DeviceContext_GetType(c) != D3D11_DEVICE_CONTEXT_IMMEDIATE) return NULL;
    ID3D11Device *v; ID3D11Buffer *s = NULL; D3D11_MAPPED_SUBRESOURCE m; ID3D11DeviceContext_GetDevice(c, &v); D3D11_BUFFER_DESC sd = { d.ByteWidth, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0 };
    BYTE *copy = VirtualAlloc(NULL, d.ByteWidth, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH, PAGE_READWRITE);
    if (copy && SUCCEEDED(ID3D11Device_CreateBuffer(v, &sd, NULL, &s))) { ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)s, (ID3D11Resource *)b);
        if (SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)s, 0, D3D11_MAP_READ, 0, &m))) { memcpy(copy, m.pData, d.ByteWidth); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)s, 0); ResetWriteWatch(copy, d.ByteWidth); ID3D11Buffer_AddRef(b); *k = (Corners){ b, d.ByteWidth, copy, NULL }; } else k->b = NULL;
        ID3D11Buffer_Release(s); }
    ID3D11Device_Release(v); if (!k->b) { if (copy) VirtualFree(copy, 0, MEM_RELEASE); return NULL; }
    say("Reading HUD positions, buffer of %u KB, usage %d", d.ByteWidth >> 10, d.Usage); return k;
}
// Asking Windows about the whole buffer costs about 10 microseconds, and the game writes to it hundreds of times a frame. So only the part around
// the last write is asked about. A write somewhere else shows up as an empty answer, and then the whole buffer is asked about.
// Once a frame everything is checked. If something was missed, it goes on then, and from there on the whole buffer is always checked.
#define NEAR_BACK (64u << 10)
#define NEAR_SIZE (512u << 10)
static size_t corners_last; static int corners_whole, corners_checked; static LONG corners_scans;
static size_t corners_send(Corners *k, size_t from, size_t size, void *real) { // returns where the last changed page ends, 0 if none changed
    static void *pages[16384]; size_t end = 0; if (from >= k->size) return 0; size = min(size, k->size - from);
    for (;;) { ULONG_PTR n = 16384; DWORD g; if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, k->copy + from, size, pages, &n, &g)) n = 0; corners_scans++;
        for (ULONG_PTR i = 0; i < n; i++) { size_t at = (BYTE *)pages[i] - k->copy, z = min((size_t)4096, k->size - at); if (real) memcpy((BYTE *)real + at, pages[i], z); end = at + 4096; }
        if (n < 16384) return end; }
}
static void corners_pass_on(Corners *k) {
    double t = ms(); size_t from = corners_last > NEAR_BACK ? (corners_last - NEAR_BACK) & ~(size_t)4095 : 0, end = corners_whole ? 0 : corners_send(k, from, NEAR_SIZE, k->real);
    if (!end || end >= from + NEAR_SIZE) { size_t e = corners_send(k, 0, k->size, k->real); if (e > end) end = e; } // nothing here, or the write may go on past this part. Not with max(), which would run the check twice
    if (end) corners_last = end; k->real = NULL; corners_ms += ms() - t; corners_maps++;
}
static void corners_check(Corners *k, void *real) { // the first write of a frame
    double t = ms(); corners_checked = 1; if (!corners_whole && corners_send(k, 0, k->size, real)) { corners_whole = 1; say("HUD positions: a write was found late, checking the whole buffer from now on"); } corners_ms += ms() - t;
}
static volatile LONG in_pixels; // the game's second 2D setup counts real screen pixels, and has the right shape already
static Hud hud; static int icons_allowed; static LONG count_cover, count_marker, count_pixel, count_video, count_unread;
static const float *placed_v; static UINT placed_n; // the corners of the step that was just placed
static void read_corners(ID3D11DeviceContext *c, UINT count) {
    placed_v = NULL; ID3D11Buffer *b = NULL; UINT stride = 0, from = 0; if (corners_off) return;
    ID3D11DeviceContext_IAGetVertexBuffers(c, 0, 1, &b, &stride, &from); if (!b) return;
    Corners *k = corners_of(b); if (!k && stride == 32) k = corners_watch(c, b);
    UINT n = count / 6 * 4; size_t at = from + (size_t)max(at_base, 0) * 32;
    if (k && stride == 32 && !k->real && n && n < 4000 && at + n * 32 <= k->size) { placed_v = (float *)(k->copy + at); placed_n = n; } else count_unread++;
    ID3D11Buffer_Release(b);
}
static HudPlace place(ID3D11DeviceContext *c, UINT count, unsigned long long look) {
    HudPlace r = { HUD_NARROW }; read_corners(c, count); return placed_v ? hud_place(&hud, placed_v, placed_n, look) : r;
}
// The game finishes the 3D picture with one opaque full-screen step onto the final picture. Everything drawn onto it after that is HUD or menu.
typedef struct { UINT nv, ns; D3D11_VIEWPORT v[16]; D3D11_RECT s[16]; ID3D11Buffer *vb; UINT stride, from; int names; } Saved;
// The names of allies. The game works out their place in screen pixels for its own camera, so they must follow what the camera fix does, like the icons.
// They are the only text in this colour. Everything else in screen pixels, such as the crosshair, stays where it is.
static int is_name(const float *v) { const BYTE *k = (const BYTE *)(v + 4); return k[0] == 0x94 && k[1] == 0xd6 && k[2] == 0xde; }
static int has_names(void) { if (placed_v && placed_n >= 8) for (UINT i = 0; i < placed_n; i += 4) if (is_name(placed_v + i * 8)) return 1; return 0; }
static void move_names(float *t, UINT n) {
    if (n >= 4 && !t[0] && !t[1] && t[8] > 0) { t[0] = t[24]; t[1] = t[9]; } // the first corner of the first letter arrives as 0, 0
    for (UINT a = 0, e; a < n; a = e) { // letters that stand close together on one line are one name
        float x0 = t[a * 8], x1 = t[a * 8 + 8], y0 = t[a * 8 + 1], y1 = t[a * 8 + 17]; int name = is_name(t + a * 8);
        for (e = a + 4; e + 3 < n; e += 4) { const float *q = t + e * 8; float gap = 1.5f * (y1 - y0); if (q[0] > x1 + gap || q[8] < x0 - gap || q[1] > y1 || q[17] < y0) break; x0 = fminf(x0, q[0]); x1 = fmaxf(x1, q[8]); y0 = fminf(y0, q[1]); y1 = fmaxf(y1, q[17]); name |= is_name(q); }
        if (e + 3 >= n) e = n; if (!name) continue;
        float dx = (float)(((x0 + x1) / 2 - screen_w / 2) * (turn_x - 1)), dy = (float)(((y0 + y1) / 2 - screen_h / 2) * (turn_y - 1)); for (UINT i = a; i < e; i++) { t[i * 8] += dx; t[i * 8 + 1] += dy; }
    }
}
// Where the sheet's corner goes, in pixels, so that an icon keeps its normal shape on its target. Where the target is outside our view but inside the game's, it waits at the edge.
// Outside the game's view too, it moves on from the edge without a hop.
static double icon_edge(double g, double t, double e) { double a = fabs(g), k = a <= 1 ? min(fabs(t), e) : min(fabs(t), min(e, a > 0 ? fabs(t) / a : e) + fabs(t) * (1 - 1 / a)); return t < 0 ? -k : k; }
static int icon_waits = 1; // set for each icon part before it is placed
static void icon_place(HudPlace at, double *x, double *y) {
    if (at.kind != HUD_MARKER) { *x = screen_w * (1 - narrow) / 2; *y = 0; return; }
    double gx = at.ax / 960 - 1, gy = at.ay / 540 - 1, tx = gx * turn_x, ty = gy * turn_y, e = 0.92, ex = 1 - (1 - e) * narrow;
    if (icon_waits) { tx = icon_edge(gx, tx, ex); ty = icon_edge(gy, ty, e); } // the icon of a room or a thing leaves the view, as it does in the game
    *x = max(-16000.0, min(16000.0, screen_w * (tx + 1) / 2 - at.ax / 1920 * screen_w * narrow)); *y = max(-16000.0, min(16000.0, screen_h * (ty + 1) / 2 - at.ay / 1080 * screen_h));
}
static unsigned long long placed_look; static void *placed_picture; // of the current HUD step
static int part_waits(HudPlace at, const float *v, UINT n) {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (UINT i = 0; i < n; i++) { x0 = fminf(x0, v[i * 8]); x1 = fmaxf(x1, v[i * 8]); y0 = fminf(y0, v[i * 8 + 1]); y1 = fmaxf(y1, v[i * 8 + 1]); }
    return hud_waits(&hud, at.ax, at.ay, x1 - x0, y1 - y0, placed_look, n == 4 && hud_symbol(placed_look, x1 - x0, y1 - y0) ? placed_picture : NULL); }
// Draws an icon from corners of our own, moved to their new place on the game's sheet. Moving the drawing area instead cuts off whatever lies outside the sheet.
static int own_corners(ID3D11DeviceContext *c, Saved *o, double x, double y) { // x, y: where the sheet's corner goes, in pixels
    static ID3D11Buffer *b; static ID3D11Device *of; ID3D11Device *d; D3D11_MAPPED_SUBRESOURCE m; ID3D11DeviceContext_GetDevice(c, &d); ID3D11Device_Release(d);
    if (of != d) { D3D11_BUFFER_DESC z = { 4000 * 32, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 }; b = NULL; of = d; ID3D11Device_CreateBuffer(d, &z, NULL, &b); }
    if (!b || !placed_v || placed_n > 4000 || FAILED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return 0;
    memcpy(m.pData, placed_v, placed_n * 32); float *t = m.pData;
    if (in_pixels) move_names(t, placed_n); else { double ox = x / screen_w * 1920, oy = y / screen_h * 1080;
        for (UINT i = 0; i < placed_n; i++) { if (hud.batch && i % 4 == 0) { if (hud.each[i / 4].kind == HUD_MARKER) icon_waits = part_waits(hud.each[i / 4], placed_v + i * 8, 4); icon_place(hud.each[i / 4], &ox, &oy); ox *= 1920.0 / screen_w; oy *= 1080.0 / screen_h; } // the symbols of several icons, each on its own target
            t[i * 8] = (float)(ox + placed_v[i * 8] * narrow); t[i * 8 + 1] = (float)(oy + placed_v[i * 8 + 1]); } }
    ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)b, 0); ID3D11DeviceContext_IAGetVertexBuffers(c, 0, 1, &o->vb, &o->stride, &o->from); UINT stride = 32, zero = 0; ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &b, &stride, &zero); return 1;
}
// Squeezes the finished 3D picture of a 16:9 scene into the middle, right after the game has drawn it.
static void box_picture(ID3D11DeviceContext *c) {
    static ID3D11Device *of; static ID3D11VertexShader *v; static ID3D11PixelShader *p; static ID3D11DeviceContext *own; static ID3D11Texture2D *copy; static ID3D11ShaderResourceView *view; static UINT w, h;
    ID3D11Device *d; ID3D11RenderTargetView *rt = NULL; ID3D11CommandList *l = NULL; D3D11_TEXTURE2D_DESC t; ID3D11Texture2D_GetDesc((ID3D11Texture2D *)back_id, &t); if (t.SampleDesc.Count != 1) return; ID3D11DeviceContext_GetDevice(c, &d);
    if (of != d) { of = d; v = NULL; p = NULL; own = NULL; copy = NULL; view = NULL; making_own = 1; ID3D11Device_CreateVertexShader(d, box_vs, sizeof box_vs, NULL, &v); ID3D11Device_CreatePixelShader(d, box_ps, sizeof box_ps, NULL, &p); ID3D11Device_CreateDeferredContext(d, 0, &own); making_own = 0; }
    if (!copy || w != t.Width || h != t.Height) { if (view) ID3D11ShaderResourceView_Release(view); if (copy) ID3D11Texture2D_Release(copy); view = NULL; copy = NULL; w = t.Width; h = t.Height; t.BindFlags = D3D11_BIND_SHADER_RESOURCE; t.MiscFlags = 0; t.Usage = D3D11_USAGE_DEFAULT; t.CPUAccessFlags = 0;
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(d, &t, NULL, &copy))) ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)copy, NULL, &view); }
    if (v && p && own && view && SUCCEEDED(ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)back_id, NULL, &rt))) {
        float black[4] = { 0, 0, 0, 1 }; D3D11_VIEWPORT q = { (float)(screen_w * (1 - narrow) / 2), 0, (float)(screen_w * narrow), (float)screen_h, 0, 1 };
        ID3D11DeviceContext_CopyResource(own, (ID3D11Resource *)copy, (ID3D11Resource *)back_id); ID3D11DeviceContext_ClearRenderTargetView(own, rt, black); ID3D11DeviceContext_OMSetRenderTargets(own, 1, &rt, NULL); ID3D11DeviceContext_RSSetViewports(own, 1, &q);
        ID3D11DeviceContext_IASetPrimitiveTopology(own, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(own, v, NULL, 0); ID3D11DeviceContext_PSSetShader(own, p, NULL, 0); ID3D11DeviceContext_PSSetShaderResources(own, 0, 1, &view); ID3D11DeviceContext_Draw(own, 3, 0);
        if (SUCCEEDED(ID3D11DeviceContext_FinishCommandList(own, FALSE, &l))) { ID3D11DeviceContext_ExecuteCommandList(c, l, TRUE); ID3D11CommandList_Release(l); } ID3D11RenderTargetView_Release(rt); }
    ID3D11Device_Release(d);
}
// A trace of the wide HUD parts: the last frames before a menu opens or a scene starts, and the 60 after. Shows how things move into place.
static char trace[8][8192]; static int trace_len[8], trace_now, trace_left, traces;
static void trace_step(ID3D11DeviceContext *c) {
    if (!placed_v) return; float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (UINT i = 0; i < placed_n; i++) { const float *v = placed_v + i * 8; x0 = fminf(x0, v[0]); x1 = fmaxf(x1, v[0]); y0 = fminf(y0, v[1]); y1 = fmaxf(y1, v[1]); }
    if (!(x1 - x0 >= 600) || trace_len[trace_now] > 7900) return; Tex t[8]; int n = textures(c, t), b = 0; for (int i = 1; i < n; i++) if (t[i].w > t[b].w) b = i; if (!n) t[0] = (Tex){0};
    trace_len[trace_now] += snprintf(trace[trace_now] + trace_len[trace_now], 8192 - trace_len[trace_now], "part,%ld,%u,%.1f,%.1f,%.1f,%.1f,%08x,%ux%u,%u,%d,%016llx\n", ui_steps, placed_n, x0, x1, y0, y1, *(unsigned *)(placed_v + 4), t[b].w, t[b].h, t[b].format, placed_as, placed_look);
}
static HWND window; static WNDPROC game_proc; static HCURSOR blank; static volatile LONG hide_pointer;
#ifdef CLIPS
static volatile LONG mouse_seen[4]; // moves, raw inputs, presses, cursor questions
#include "clips.h"
#include "deep.h"
#endif
// Pictures of a story scene that keep their shape, such as the text before the first mission. Each one is remembered until it is gone, so it also keeps its shape while the black behind it fades.
typedef struct { void *id; UINT w, h; LONG first, last; } Kept; static Kept kept[16];
static int story_picture(const Tex *t, unsigned long long look, UINT corners_n) {
    if ((unsigned)(look >> 32) == 0x61870663 && corners_n == 8) return 0; // a layer of the normal HUD, always there
    Kept *k = NULL, *free_ = &kept[0]; LONG now = frame_count; float shape = seen_shape ? seen_shape : last_shape;
    for (int i = 0; i < 16; i++) { if (kept[i].last < free_->last) free_ = &kept[i]; if (!kept[i].w || now - kept[i].last > 3) continue;
        if (kept[i].id == t->id && (last_steps < 60 || kept[i].last - kept[i].first >= 10)) { k = &kept[i]; break; } // a picture that came with a menu is let go in the menu's second frame
        if (kept[i].w == t->w && kept[i].h == t->h && last_steps < 60) k = &kept[i]; }
    if (!k && !(last_steps < 60 && shape > 3 && (on_black || (last_covers >= 5 && t->w >= 1024)))) return 0; // new: only in missions, on solid black or among many wide layers
    if (!k) { k = free_; *k = (Kept){ t->id, t->w, t->h, now, now }; if (t->format != 65) { static int said; if (said++ < 40) say("A picture of a story scene, %u x %u, %s: keeps its shape", t->w, t->h, on_black ? "on black" : "among wide layers"); } }
    k->id = t->id; k->last = now; return 1;
}
static int ui_place(ID3D11DeviceContext *c, Saved *o, UINT count, int indexed);
static int ui_begin(ID3D11DeviceContext *c, Saved *o, UINT count, int indexed) { placed_v = NULL; int u = ui_place(c, o, count, indexed); if (AUTO && u != 3 && fix) trace_step(c); CLIP(clip_step(c, o, count, u);) return u; }
static int ui_place(ID3D11DeviceContext *c, Saved *o, UINT count, int indexed) {
    o->vb = NULL; o->names = 0; int own = 0; CLIP(step_seen = 0;)    placed_as = 0; if (!fix || narrow >= 0.99 || !back_id) return 0;
    ID3D11RenderTargetView *rt = NULL; ID3D11Resource *res = NULL; ID3D11DeviceContext_OMGetRenderTargets(c, 1, &rt, NULL); if (!rt) return 0;
    ID3D11RenderTargetView_GetResource(rt, &res); int is_back = res == back_id; if (res) ID3D11Resource_Release(res); if (!is_back) { ID3D11RenderTargetView_Release(rt); return 0; }
    o->nv = 16; ID3D11DeviceContext_RSGetViewports(c, &o->nv, o->v); int full = o->nv && o->v[0].Width >= screen_w - 1 && o->v[0].Height >= screen_h - 1, video = 0; HudPlace at = { HUD_NARROW };
    if (!o->nv) { ID3D11RenderTargetView_Release(rt); return 0; }
    if (!ui_phase) {
        ID3D11BlendState *bs = NULL; float f[4]; UINT m; int on = 0; ID3D11DeviceContext_OMGetBlendState(c, &bs, f, &m);
        if (bs) { D3D11_BLEND_DESC d; ID3D11BlendState_GetDesc(bs, &d); on = d.RenderTarget[0].BlendEnable; ID3D11BlendState_Release(bs); }
        if (!on && full) InterlockedExchange(&ui_phase, 1);
        if (on || !full || !(video = is_video(c))) { ID3D11RenderTargetView_Release(rt); return !on && full && boxed ? 3 : 0; } CLIP(step_seen = 1;) // the 3D picture itself stays as it is, a video drawn this way does not
    } else {
        InterlockedIncrement(&ui_steps); CLIP(step_seen = 1;) if (in_pixels) { count_pixel++; placed_as = 4; ID3D11RenderTargetView_Release(rt);
            if (indexed && count >= 12 && (fabs(turn_x - 1) > 0.002 || fabs(turn_y - 1) > 0.002)) { read_corners(c, count); if (has_names() && own_corners(c, o, 0, 0)) { placed_as = 5; o->names = 1; return 2; } } return 0; }
        ID3D11PixelShader *ps = NULL; if (full) { ID3D11DeviceContext_PSGetShader(c, &ps, NULL, NULL); at = place(c, count, placed_look = shader_name(ps)); CLIP(placed_at = at;) if (ps) ID3D11PixelShader_Release(ps); }
        if (at.kind == HUD_MARKER && !icons_allowed) at.kind = HUD_NARROW;
        if (at.kind == HUD_COVER) { // a wide part that shows only through a small window, such as a list, is not a background
            ID3D11RasterizerState *rs = NULL; D3D11_RECT w[16]; UINT nw = 16; ID3D11DeviceContext_RSGetState(c, &rs); if (rs) { D3D11_RASTERIZER_DESC rd; ID3D11RasterizerState_GetDesc(rs, &rd); ID3D11RasterizerState_Release(rs); ID3D11DeviceContext_RSGetScissorRects(c, &nw, w); if (rd.ScissorEnable && nw && w[0].right - w[0].left < screen_w * 0.9) at.kind = HUD_NARROW; } }
        if (at.kind == HUD_COVER) { // a picture in a story scene keeps its shape. The solid layers behind it stay full width
            Tex t[8]; int n = textures(c, t), big = 0; if (n && t[0].slot) for (int i = 1; i < n; i++) if (t[i].w > t[big].w) big = i; // the picture is in slot 0. The game leaves old textures in the others
            const BYTE *k = (const BYTE *)(placed_v + 4); int solid = !n || t[big].w <= 16; float y0 = 1e9f, y1 = -1e9f; for (UINT i = 0; i < placed_n; i++) { y0 = fminf(y0, placed_v[i * 8 + 1]); y1 = fmaxf(y1, placed_v[i * 8 + 1]); }
            if (solid) { if (k[0] <= 8 && k[1] <= 8 && k[2] <= 8 && k[3] >= 0xf0 && y0 <= 4 && y1 >= 1076) on_black = 1; }
            else if (story_picture(&t[big], placed_look, placed_n)) { at.kind = HUD_NARROW; count_kept++; placed_as = 6; }
        }
        if (at.kind == HUD_COVER && !(video = is_video(c))) { count_cover++; placed_as = 1; ID3D11RenderTargetView_Release(rt); return 0; }
    }
    o->ns = 16; ID3D11DeviceContext_RSGetScissorRects(c, &o->ns, o->s);
    D3D11_VIEWPORT v[16]; D3D11_RECT s[16]; float k = (float)narrow, x = (float)(screen_w * (1 - narrow) / 2), y = 0;
    if (video) { // keeps its shape, with black at the sides
        ID3D11DeviceContext1 *c1 = NULL; count_video++; placed_as = 3;
        if (SUCCEEDED(ID3D11DeviceContext_QueryInterface(c, &IID_ID3D11DeviceContext1, (void **)&c1))) { D3D11_RECT side[2] = { { 0, 0, (LONG)x, (LONG)screen_h }, { (LONG)(screen_w - x), 0, (LONG)screen_w, (LONG)screen_h } }; float black[4] = { 0, 0, 0, 1 }; ID3D11DeviceContext1_ClearView(c1, (ID3D11View *)rt, black, side, 2); ID3D11DeviceContext1_Release(c1); }
    } else if (at.kind == HUD_MARKER) { // normal shape, on its target
        double px, py; count_marker++; placed_as = 2; Tex t[8]; int n = textures(c, t); placed_picture = n && !t[0].slot ? t[0].id : NULL; icon_waits = hud.batch || !placed_v ? 1 : part_waits(at, placed_v, placed_n); icon_place(at, &px, &py); x = (float)px; y = (float)py; own = indexed && own_corners(c, o, x, y);
    }
    ID3D11RenderTargetView_Release(rt);
    for (UINT i = 0; i < o->nv; i++) { v[i] = o->v[i]; if (own) continue; v[i].TopLeftX = x + v[i].TopLeftX * k; v[i].Width *= k; v[i].TopLeftY += y; }
    for (UINT i = 0; i < o->ns; i++) { s[i] = o->s[i]; int all = s[i].left <= 0 && s[i].top <= 0 && s[i].right >= (LONG)screen_w && s[i].bottom >= (LONG)screen_h;
        if (all && at.kind == HUD_MARKER) continue; s[i].left = (LONG)floorf(x + s[i].left * k); s[i].right = (LONG)ceilf(x + s[i].right * k); s[i].top += (LONG)y; s[i].bottom += (LONG)y; }
    ID3D11DeviceContext_RSSetViewports(c, o->nv, v); if (o->ns) ID3D11DeviceContext_RSSetScissorRects(c, o->ns, s);
    return own ? 2 : 1;
}
static void ui_end(ID3D11DeviceContext *c, Saved *o, int u) { if (u == 3) { box_picture(c); return; } if (!o->names) ID3D11DeviceContext_RSSetViewports(c, o->nv, o->v); if (o->ns && !o->names) ID3D11DeviceContext_RSSetScissorRects(c, o->ns, o->s);
    if (o->vb) { ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &o->vb, &o->stride, &o->from); ID3D11Buffer_Release(o->vb); } }
#define DRAWN(kind, n, inst, index, base, first, call) Saved o; at_index = index; at_base = base; at_first = first; draw_row(c, kind, n, inst); CLIP(deep_draw(c, kind, n, inst);) int u = ui_begin(c, &o, n, kind[2] == 'd'); if (capturing && placed_as) row("%ld,%p,placed,%d,,,,,,,,,,,,,,,,,\n", (long)sequence, c, placed_as); call; if (u) ui_end(c, &o, u)
static void STDMETHODCALLTYPE my_DrawIndexed(ID3D11DeviceContext *c, UINT n, UINT s, INT b) { DRAWN("indexed", n, 1, s, b, 0, OLD(DrawIndexed, c)(c, n, s, u == 2 ? 0 : b)); }
static void STDMETHODCALLTYPE my_Draw(ID3D11DeviceContext *c, UINT n, UINT s) { DRAWN("draw", n, 1, 0, s, 0, OLD(Draw, c)(c, n, s)); }
static void STDMETHODCALLTYPE my_DrawIndexedInstanced(ID3D11DeviceContext *c, UINT n, UINT i, UINT s, INT b, UINT f) { DRAWN("indexed-inst", n, i, s, b, f, OLD(DrawIndexedInstanced, c)(c, n, i, s, u == 2 ? 0 : b, f)); }
static void STDMETHODCALLTYPE my_DrawInstanced(ID3D11DeviceContext *c, UINT n, UINT i, UINT s, UINT f) { DRAWN("inst", n, i, 0, s, f, OLD(DrawInstanced, c)(c, n, i, s, f)); }
static void STDMETHODCALLTYPE my_ExecuteCommandList(ID3D11DeviceContext *c, ID3D11CommandList *l, BOOL r) { if (capturing) row("%ld,%p,execute,,,,,,,,,,,,,,,,,,\n", InterlockedIncrement(&sequence), c); OLD(ExecuteCommandList, c)(c, l, r); }
static void STDMETHODCALLTYPE my_CopyResource(ID3D11DeviceContext *c, ID3D11Resource *d, ID3D11Resource *s) { if (capturing) row("%ld,%p,copy,,,%p,,,,,,,,,,,,,,,\n", InterlockedIncrement(&sequence), c, d); OLD(CopyResource, c)(c, d, s); }
// Looks at a constant buffer on its way to the graphics card. Returns new contents if they must change, else NULL.
static float *constants(void *c, void *r, const void *p, UINT n) {
    static __thread float m[16384]; if (n > sizeof m || !(capturing || (fix && narrow < 0.99 && IS_VIEW_SIZE(n)))) return NULL;
    memcpy(m, p, n); if (capturing) { find_cameras(c, r, m, n); keep(r, m, n); }
    if (n == 3024) in_pixels = fabsf(m[32] * screen_w - 2) < 0.01f && fabsf(m[37] * screen_h + 2) < 0.01f;
    if (!WIDENING || !IS_VIEW_SIZE(n)) return NULL; CLIP(clip_before(m, n);) int changed = n == 2016 ? 0 : widen(m, n); CLIP(clip_after(r, n);) changed += view_numbers(m, n); if (!changed) return NULL;
    InterlockedIncrement(&cameras_changed); return m; }
static void corners_update(void *r, const D3D11_BOX *b, const void *p) { Corners *k = corners[0].b && p ? corners_of(r) : NULL; if (k) { UINT a = b ? b->left : 0, e = b ? b->right : k->size; if (a < e && e <= k->size) memcpy(k->copy + a, p, e - a); } }
static void STDMETHODCALLTYPE my_UpdateSubresource(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s, const D3D11_BOX *b, const void *p, UINT rp, UINT dp) {
    corners_update(r, b, p); UINT n = !b && p ? cb_size(r) : 0; float *m = n ? constants(c, r, p, n) : NULL; OLD(UpdateSubresource, c)(c, r, s, b, m ? m : p, rp, dp); }
static void STDMETHODCALLTYPE my_UpdateSubresource1(ID3D11DeviceContext1 *c, ID3D11Resource *r, UINT s, const D3D11_BOX *b, const void *p, UINT rp, UINT dp, UINT f) {
    corners_update(r, b, p); UINT n = p ? cb_size(r) : 0; if (n && b) n = b->right > b->left && b->right - b->left < n ? b->right - b->left : n; float *m = n ? constants(c, r, p, n) : NULL;
    ((__typeof__(((ID3D11DeviceContext1Vtbl *)0)->UpdateSubresource1))context_old(c, SLOT(ID3D11DeviceContext1Vtbl, UpdateSubresource1)))(c, r, s, b, m ? m : p, rp, dp, f); }
#include "sprites.h"
CLIP(static void deep_compute(ID3D11DeviceContext *c, const char *kind, UINT x, UINT y, UINT z);)
static void STDMETHODCALLTYPE my_Dispatch(ID3D11DeviceContext *c, UINT x, UINT y, UINT z) { ID3D11ShaderResourceView *was; CLIP(deep_compute(c, "compute", x, y, z);) int slot = sprites_before(c, &was); CLIP(if (slot >= 0) deep_compute(c, "compute-moved", x, y, z);) OLD(Dispatch, c)(c, x, y, z); sprites_after(c, slot, was); }
static void STDMETHODCALLTYPE my_DispatchIndirect(ID3D11DeviceContext *c, ID3D11Buffer *b, UINT o) { ID3D11ShaderResourceView *was; CLIP(deep_compute(c, "compute-indirect", 0, 0, 0);) int slot = sprites_before(c, &was); CLIP(if (slot >= 0) deep_compute(c, "compute-moved", 0, 0, 0);) OLD(DispatchIndirect, c)(c, b, o); sprites_after(c, slot, was); }
CLIP(static void STDMETHODCALLTYPE my_DrawIndexedInstancedIndirect(ID3D11DeviceContext *c, ID3D11Buffer *b, UINT o) { at_index = 0; at_base = 0; at_first = 0; deep_draw(c, "draw-indirect", 6, 0); OLD(DrawIndexedInstancedIndirect, c)(c, b, o); })
typedef struct { void *c, *r, *p; UINT n; } Mapped; static __thread Mapped mapped[32];
static HRESULT STDMETHODCALLTYPE my_Map(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s, D3D11_MAP t, UINT f, D3D11_MAPPED_SUBRESOURCE *m) {
    HRESULT hr = OLD(Map, c)(c, r, s, t, f, m);
    Corners *k = corners[0].b ? corners_of(r) : NULL; if (k && SUCCEEDED(hr) && m && m->pData && t != D3D11_MAP_READ) { if (!corners_checked) corners_check(k, m->pData); if (t == D3D11_MAP_WRITE_DISCARD) corners_last = 0; k->real = m->pData; m->pData = k->copy; return hr; }
    if (SUCCEEDED(hr) && m && m->pData && t != D3D11_MAP_READ) { UINT n = cb_size(r); if (n && (capturing || IS_VIEW_SIZE(n))) { int k = -1; for (int i = 0; i < 32; i++) { if (mapped[i].p && mapped[i].r == r && mapped[i].c == c) { k = i; break; } if (k < 0 && !mapped[i].p) k = i; } if (k >= 0) mapped[k] = (Mapped){ c, r, m->pData, n }; } }
    return hr; }
static void STDMETHODCALLTYPE my_Unmap(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s) {
    Corners *k = corners[0].b ? corners_of(r) : NULL; if (k && k->real) { corners_pass_on(k); OLD(Unmap, c)(c, r, s); return; }
    for (int i = 0; i < 32; i++) if (mapped[i].p && mapped[i].c == c && mapped[i].r == r) { float *m = constants(c, r, mapped[i].p, mapped[i].n); if (m) memcpy(mapped[i].p, m, mapped[i].n); mapped[i].p = NULL; }
    OLD(Unmap, c)(c, r, s); }
static const struct { int slot; void *mine; } capture_hooks[] = {
    { CV(DrawIndexed), my_DrawIndexed }, { CV(Draw), my_Draw }, { CV(DrawIndexedInstanced), my_DrawIndexedInstanced }, { CV(DrawInstanced), my_DrawInstanced },
    { CV(ExecuteCommandList), my_ExecuteCommandList }, { CV(CopyResource), my_CopyResource }, { CV(UpdateSubresource), my_UpdateSubresource }, { CV(Map), my_Map }, { CV(Unmap), my_Unmap },
    { CV(Dispatch), my_Dispatch }, { CV(DispatchIndirect), my_DispatchIndirect },
    CLIP({ CV(DrawIndexedInstancedIndirect), my_DrawIndexedInstancedIndirect },)
    { SLOT(ID3D11DeviceContext1Vtbl, UpdateSubresource1), my_UpdateSubresource1 } };
#define CAPTURE_HOOKS (sizeof capture_hooks / sizeof *capture_hooks)
static void add_context(ID3D11DeviceContext *c) {
    EnterCriticalSection(&lock); int i = 0; while (i < context_count && contexts[i].c != c) i++;
    if (i == context_count && i < 64) {
        void **t = VirtualAlloc(NULL, (TABLE + 1) * 8, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (t) {
            t[0] = *(void ***)c; memcpy(t + 1, ctx_thunks, TABLE * 8); for (unsigned k = 0; k < CAPTURE_HOOKS; k++) t[1 + capture_hooks[k].slot] = capture_hooks[k].mine;
            ID3D11DeviceContext_AddRef(c); contexts[i].c = c; contexts[i].original = *(void ***)c; contexts[i].ours = t + 1; MemoryBarrier(); context_count++;
        }
    }
    LeaveCriticalSection(&lock); }
static int attached;
static void attach(int on) { // our tables are in place only while something needs them
    for (int i = 0; i < context_count; i++) InterlockedCompareExchangePointer((void *volatile *)contexts[i].c, on ? contexts[i].ours : contexts[i].original, on ? contexts[i].original : contexts[i].ours);
    attached = on;
}
static FILE *numbered(const wchar_t *end) { wchar_t p[MAX_PATH + 60]; _snwprintf(p, MAX_PATH + 60, L"%lsCOD-Ultrawide-BO3-frame-%d%ls", folder, frame_no, end); return _wfopen(p, L"wb"); }
// The picture that goes with a recording, at half size.
static void save_picture(ID3D11Device *d, ID3D11DeviceContext *c, ID3D11Texture2D *back, D3D11_TEXTURE2D_DESC t) {
    int bgr = t.Format == DXGI_FORMAT_B8G8R8A8_UNORM || t.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB; ID3D11Texture2D *s = NULL; D3D11_MAPPED_SUBRESOURCE m;
    if (!bgr && t.Format != DXGI_FORMAT_R8G8B8A8_UNORM && t.Format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) return; if (t.SampleDesc.Count != 1) return;
    t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ; t.MiscFlags = 0; if (FAILED(ID3D11Device_CreateTexture2D(d, &t, NULL, &s))) return;
    ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)s, (ID3D11Resource *)back);
    if (SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)s, 0, D3D11_MAP_READ, 0, &m))) {
        int w = t.Width / 2, h = t.Height / 2, line = (w * 3 + 3) & ~3; FILE *f = numbered(L".bmp"); BYTE *l = calloc(1, line);
        BITMAPFILEHEADER a = { 0x4D42, 54 + line * h, 0, 0, 54 }; BITMAPINFOHEADER b = { 40, w, h, 1, 24, BI_RGB, line * h, 0, 0, 0, 0 };
        if (f && l) { fwrite(&a, 1, 14, f); fwrite(&b, 1, 40, f); for (int y = h - 1; y >= 0; y--) { BYTE *p = (BYTE *)m.pData + (size_t)y * 2 * m.RowPitch; for (int x = 0; x < w; x++, p += 8) { l[x * 3] = p[bgr ? 0 : 2]; l[x * 3 + 1] = p[1]; l[x * 3 + 2] = p[bgr ? 2 : 0]; } fwrite(l, 1, line, f); } }
        if (f) fclose(f); free(l); ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)s, 0);
    }
    ID3D11Texture2D_Release(s);
}
static void capture_start(ID3D11Device *d) {
    if (!rows) rows = VirtualAlloc(NULL, ROW_CAP, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); if (!blob) blob = VirtualAlloc(NULL, ROW_CAP, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); if (!rows) return;
    row_len = blob_len = 0; sequence = 0; frame_no++; part_count = 0; part_at = 0;
    if (parts_buffer) { ID3D11Buffer_Release(parts_buffer); parts_buffer = NULL; } D3D11_BUFFER_DESC pd = { PARTS_SIZE, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0 }; ID3D11Device_CreateBuffer(d, &pd, NULL, &parts_buffer);
    row("step,context,kind,count,instances,target,width,height,format,depth,blend,vx,vy,vw,vh,vs,ps,cb_size,cb_offset,shape,scale\n");
    InterlockedExchange(&capturing, 1); say("Recording %d started, fix %d, wide camera %d", frame_no, fix, wide);
}
static void capture_stop(ID3D11DeviceContext *c) {
    InterlockedExchange(&capturing, 0);
    FILE *f = numbered(L".csv"); if (f) { fwrite(rows, 1, row_len, f); fclose(f); } f = numbered(L".bin"); if (f) { if (blob) fwrite(blob, 1, blob_len, f); fclose(f); }
    D3D11_MAPPED_SUBRESOURCE m; if (parts_buffer && part_count && SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)parts_buffer, 0, D3D11_MAP_READ, 0, &m))) {
        f = numbered(L".hud"); if (f) { for (int i = 0; i < part_count; i++) { fwrite(&parts[i], sizeof(Part), 1, f); fwrite(parts[i].at == ~0u ? (void *)part_tex[i] : (BYTE *)m.pData + parts[i].at, 1, parts[i].bytes, f); } fclose(f); } ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)parts_buffer, 0); }
    if (parts_buffer) { ID3D11Buffer_Release(parts_buffer); parts_buffer = NULL; }
    say("Recording %d saved, %ld steps, %ld HUD or menu steps narrowed, %ld cameras widened, final picture %p", frame_no, sequence, ui_steps, cameras_changed, back_id);
}

// ---- the mouse pointer. While menus are narrowed, Windows' own pointer is hidden and an arrow is drawn. See pointer.h for how the two go together.
#include "pointer.h"
static Pointer free_pointer; static volatile LONG clicks_off, moves_seen; // clicks_off: the arrow is beside the menu
static LRESULT CALLBACK my_window(HWND w, UINT m, WPARAM a, LPARAM b) {
    CLIP(int seen = m == WM_MOUSEMOVE ? 0 : m == WM_INPUT ? 1 : m == WM_LBUTTONDOWN ? 2 : m == WM_SETCURSOR ? 3 : -1; if (seen >= 0) mouse_seen[seen]++;)
    if (m == WM_MOUSEMOVE) InterlockedIncrement(&moves_seen);
    if (clicks_off && (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK)) return 0; // beside the menu there is nothing to click. Letting go always reaches the game
    if (hide_pointer && m == WM_SETCURSOR && LOWORD(b) == HTCLIENT) { SetCursor(blank); return TRUE; }
    LRESULT r = CallWindowProcA(game_proc, w, m, a, b); if (hide_pointer && m == WM_MOUSEMOVE) SetCursor(blank); return r;
}
static int pointer_position(double *x, double *y) {
    CURSORINFO i = { sizeof i }; RECT r; POINT p; if (test_pointer) { *x = .5; *y = .25; return 1; }
    if (!window || GetForegroundWindow() != window || !GetCursorInfo(&i) || !(i.flags & CURSOR_SHOWING) || !i.hCursor || !GetClientRect(window, &r) || r.right < 1 || r.bottom < 1) return 0;
    if (!GetCursorPos(&p) || !ScreenToClient(window, &p)) return 0; static POINT rest; static DWORD moved; if (p.x != rest.x || p.y != rest.y || GetAsyncKeyState(VK_LBUTTON) < 0) { rest = p; moved = GetTickCount(); } if (GetTickCount() - moved > 3000) return 0; // rests out of sight
    *x = (double)p.x / r.right; *y = (double)p.y / r.bottom; return *x >= 0 && *x <= 1 && *y >= 0 && *y <= 1;
}
// In a menu the arrow goes anywhere on the screen. Returns 0 when that is not wanted now, and then the arrow follows the real pointer inside the menu as before.
// If the pointer moves and the game's window hears nothing of it, something else has the mouse, such as Steam's overlay. Then the pointer is left alone.
static int pointer_free(int menu, double *x, double *y) {
    static int on, deaf; static LONG heard; static int said; CURSORINFO i = { sizeof i }; RECT r; POINT now, o = {0}; on = menu >= 2 || (on && menu);
    if (!on || test_pointer || !window || GetForegroundWindow() != window || !GetCursorInfo(&i) || !(i.flags & CURSOR_SHOWING) || !i.hCursor || !GetClientRect(window, &r) || r.right < 1 || r.bottom < 1 || !GetCursorPos(&now) || !ScreenToClient(window, &now)
        || now.x < 0 || now.y < 0 || now.x >= r.right || now.y >= r.bottom) { free_pointer.on = 0; InterlockedExchange(&clicks_off, 0); return 0; }
    LONG h = moves_seen; if (h != heard) deaf = 0; else if (free_pointer.on && (now.x != free_pointer.rx || now.y != free_pointer.ry)) deaf++; heard = h;
    if (deaf > 15) { if (deaf == 16) say("Something else has the mouse, the pointer is left alone"); free_pointer.on = 0; InterlockedExchange(&clicks_off, 0); deaf = 17; return 0; }
    static DWORD moved; if (!free_pointer.on || now.x != free_pointer.rx || now.y != free_pointer.ry || GetAsyncKeyState(VK_LBUTTON) < 0) moved = GetTickCount();
    pointer_step(&free_pointer, now.x, now.y, r.right, r.bottom, narrow); InterlockedExchange(&clicks_off, free_pointer.beside);
    if (free_pointer.rx != now.x || free_pointer.ry != now.y) { ClientToScreen(window, &o); SetCursorPos(o.x + free_pointer.rx, o.y + free_pointer.ry); }
    if (!said) { said = 1; say("The pointer moves over the whole screen in menus"); }
    if (GetTickCount() - moved > 3000) return -1; *x = free_pointer.x / r.right; *y = free_pointer.y / r.bottom; return 1; // -1: rests out of sight
}
static void watch_window(IDXGISwapChain *sc) {
    DXGI_SWAP_CHAIN_DESC d; if (window || FAILED(IDXGISwapChain_GetDesc(sc, &d)) || !d.OutputWindow) return;
    BYTE and[128], xor[128]; memset(and, 0xFF, 128); memset(xor, 0, 128); // fully see-through
    blank = CreateCursor(self, 0, 0, 32, 32, and, xor); game_proc = (WNDPROC)GetWindowLongPtrA(d.OutputWindow, GWLP_WNDPROC); window = d.OutputWindow;
    if (blank && game_proc) SetWindowLongPtrA(window, GWLP_WNDPROC, (LONG_PTR)my_window); say("Watching the pointer, window %p", window);
}
static ID3D11Device *made_for; static ID3D11VertexShader *vs; static ID3D11PixelShader *ps; static ID3D11DeviceContext *own;
static void draw_pointer(ID3D11Device *d, ID3D11DeviceContext *c, ID3D11Texture2D *back, double x, double y) {
    if (made_for != d) {
        made_for = d; vs = NULL; ps = NULL; own = NULL; making_own = 1;
        if (FAILED(ID3D11Device_CreateVertexShader(d, vs_code, sizeof vs_code, NULL, &vs)) || FAILED(ID3D11Device_CreatePixelShader(d, ps_code, sizeof ps_code, NULL, &ps)) || FAILED(ID3D11Device_CreateDeferredContext(d, 0, &own))) say("The pointer cannot be drawn here");
        making_own = 0;
    }
    ID3D11RenderTargetView *rt = NULL; ID3D11CommandList *l = NULL; if (!own || !ps || !vs || FAILED(ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)back, NULL, &rt))) return;
    float size = screen_h / 45.f; D3D11_VIEWPORT v = { (float)(screen_w * x), (float)(screen_h * y), size, size, 0, 1 };
    ID3D11DeviceContext_OMSetRenderTargets(own, 1, &rt, NULL); ID3D11DeviceContext_RSSetViewports(own, 1, &v); ID3D11DeviceContext_IASetPrimitiveTopology(own, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(own, vs, NULL, 0); ID3D11DeviceContext_PSSetShader(own, ps, NULL, 0); ID3D11DeviceContext_Draw(own, 3, 0);
    if (SUCCEEDED(ID3D11DeviceContext_FinishCommandList(own, FALSE, &l))) { ID3D11DeviceContext_ExecuteCommandList(c, l, TRUE); ID3D11CommandList_Release(l); } // TRUE puts the game's drawing state back
    ID3D11RenderTargetView_Release(rt);
}

// ---- the end of each frame
static int p10_next; static double spent; static LONG spent_maps;
static void frame_end(IDXGISwapChain *sc) {
    CLIP(static LONG numbers_said; if (count_numbers && frames_all % 6000 == 5999 && count_numbers != numbers_said) { say("View numbers corrected %ld times so far", numbers_said = count_numbers); } frames_all++;)
    static int first; static LONG said_ui = -1, said_cam = -1; static DWORD said_at; static float said_x, said_shape; static LONG frames; frames++; ID3D11Device *d = NULL; ID3D11DeviceContext *c = NULL; ID3D11Texture2D *back = NULL; D3D11_TEXTURE2D_DESC bd;
    int p8 = 0, p9 = 0, p10 = 0;
#ifdef RECORDER
    static BOOL was8, was9, was10; BOOL k8 = GetAsyncKeyState(VK_F8) < 0, k9 = GetAsyncKeyState(VK_F9) < 0, k10 = GetAsyncKeyState(VK_F10) < 0; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); if (pid != GetCurrentProcessId()) k8 = k9 = k10 = FALSE;
    p8 = k8 && !was8; p9 = k9 && !was9; p10 = k10 && !was10; was8 = k8; was9 = k9; was10 = k10; if (test_capture) { p10 = 1; test_capture = 0; }
#endif
    if (test_off) { p9 = 1; test_off = 0; } // set by the stand-in program, to compare with the plain picture
    if (p9) { fix = !fix; say("Fix %s", fix ? "on" : "off"); } if (p8) { wide = !wide; say("Wide camera %s", wide ? "on" : "off"); }
    if ((!first || fix || p9 || p10 || capturing || attached) && SUCCEEDED(IDXGISwapChain_GetDevice(sc, &IID_ID3D11Device, (void **)&d))) {
        if (SUCCEEDED(IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&back))) {
            ID3D11Device_GetImmediateContext(d, &c); ID3D11Texture2D_GetDesc(back, &bd); add_context(c); screen_w = bd.Width; screen_h = bd.Height; back_id = back;
            narrow = min(1.0, 16.0 / 9 * bd.Height / bd.Width);
            if (!first) { first = 1; say("%s", tag); say("First frame, %u x %u, format %d, samples %u", bd.Width, bd.Height, bd.Format, bd.SampleDesc.Count); }
            if (capturing) capture_stop(c);
            if (fix && GetTickCount() - said_at > (AUTO CLIP(|| 1) ? 1000 : 10000) && (labs(ui_steps - said_ui) > 10 || (cameras_changed > 0) != (said_cam > 0) || fabsf(seen_x - said_x) > 0.03f * said_x || seen_shape != said_shape)) {
                said_at = GetTickCount(); said_ui = ui_steps; said_cam = cameras_changed; said_x = seen_x; said_shape = seen_shape;
                static double said_when; static LONG said_frame; double when = ms(), each = said_when && frames > said_frame ? (when - said_when) / (frames - said_frame) : 0; said_when = when; said_frame = frames;
                say("%.1f ms a frame since the last line, %.2f ms of it for %ld HUD writes. HUD steps: %ld full width, %ld on targets, %ld in screen pixels, %ld video, %ld not read", each, spent, spent_maps, count_cover, count_marker, count_pixel, count_video, count_unread);
                if (seen_shape) say("Camera shape %.4f, Field of View %.1f, shown like %.1f. %ld cameras changed, %ld HUD or menu steps narrowed", seen_shape, 114.59156 * atan(16.0 / 9 / (seen_x * seen_shape)), 114.59156 * atan(1 / (given_x / narrow)), cameras_changed, ui_steps);
                else say("No 3D camera, %ld HUD or menu steps narrowed", ui_steps); }
            // By itself: 12 seconds into each scene that follows a loading screen, and again 30 seconds later, up to 10 a session.
            static DWORD empty_since, scene_at; static int empty, stage = 99, own_records, pixel_seen; DWORD now = GetTickCount();
            if (seen_shape) { if (empty && now - empty_since > 1500 / quick) { scene_at = now; stage = 0; } empty = 0; } else if (!empty) { empty = 1; empty_since = now; }
            if (AUTO && fix && wide && seen_shape && stage < 99 && own_records < 24 && now - scene_at > (stage ? 42000 + (stage - 1) * 60000 : 12000) / quick) { stage++; own_records++; p10 = 1; }
            if (AUTO && stage < 99 && count_pixel && count_marker + count_pixel > 1 && ++pixel_seen % 1200 == 200 && own_records < 24) { own_records++; p10 = 1; } // the crosshair or other parts in screen pixels are up
            if (AUTO && p10_next && !--p10_next) p10 = 1; if (p10) { capture_start(d); save_picture(d, c, back, bd); }
            CLIP(mouse_log(ui_steps >= 60);) CLIP(clip_frame(d, c, back, bd); if (deep_frame(d, c)) { int keep_no = frame_no; frame_no = 100 + deep_no; save_picture(d, c, back, bd); frame_no = keep_no; }) // before our pointer is drawn and the counters start again
            double x, y; int show = fix && narrow < 0.99 && ui_steps > 0; if (fix) watch_window(sc); InterlockedExchange(&hide_pointer, show); int menu = !show ? 0 : ui_steps >= 60 && (count_cover >= 6 || !seen_shape || seen_x * seen_shape * 9 / 16 > 3) ? 2 : ui_steps >= 30;
            int moved = pointer_free(menu, &x, &y); if (!moved && show && pointer_position(&x, &y)) { x = (1 - narrow) / 2 + x * narrow; moved = 1; } if (moved > 0) draw_pointer(d, c, back, x, y);
            hud_frame(&hud); if (!fix) { corners_forget(); corners_off = 0; }
            { static int over; static DWORD rest_at; if (corners_maps) { over = corners_ms > 4 ? over + 1 : 0; if (over > 200 && !corners_off) { say("Reading HUD positions takes %.1f ms a frame for %ld writes and %ld checks, resting for 20 seconds", corners_ms, corners_maps, corners_scans); corners_off = 1; over = 0; rest_at = GetTickCount(); } }
              if (corners_off) { corners_forget(); if (GetTickCount() - rest_at > 20000) corners_off = 0; } spent = corners_ms; spent_maps = corners_maps; corners_ms = 0; corners_maps = corners_scans = 0; corners_checked = 0; }
            // Menus have buttons that look like icons to the rules. A menu lays 10 or more parts over the full width, normal play 2.
            icons_allowed = count_cover < 6 || test_icons; if (seen_shape && seen_x * seen_shape * 9 / 16 > 3) icons_allowed = 0;
            { static int past[10], at; int low = 1 << 30; for (int i = 0; i < 10; i++) low = min(low, past[i]); past[at++ % 10] = ui_steps; static int was_boxed; static DWORD scene_seen; static int past_covers; int covers = count_cover + count_kept, scene = count_video || (seen_shape > 3 && covers >= 4 && ui_steps < 60); if (seen_shape > 3 && ui_steps < 60 && covers >= 4 && past_covers < 4) { scene_seen = 0; p10_next = 60; } past_covers = covers;
              trace_len[trace_now] = min(trace_len[trace_now], 8000); trace_len[trace_now] += snprintf(trace[trace_now] + trace_len[trace_now], 8192 - trace_len[trace_now], "frame,%ld,%lu,steps %ld,shape %.4f,x %.4f,boxed %d,covers %ld,video %ld,kept %ld\n", frames, GetTickCount(), ui_steps, seen_shape, seen_x, boxed, count_cover, count_video, count_kept);
              if (AUTO && !trace_left && traces < 40 && frames > 60 && (ui_steps - low > 25 || boxed != was_boxed || (scene && GetTickCount() - scene_seen > 5000))) { traces++; trace_left = 68; } was_boxed = boxed; if (scene) scene_seen = GetTickCount();
              if (trace_left) { static FILE *f; wchar_t p[MAX_PATH + 60]; if (!f) { _snwprintf(p, MAX_PATH + 60, L"%lsCOD-Ultrawide-BO3-trace.csv", folder); f = _wfopen(p, L"wb"); } int from = trace_left == 68 ? 1 : 8; if (from == 1 && f) fprintf(f, "trace,%d\n", traces); for (int i = from; i <= 8; i++) { int k = (trace_now + i) % 8; if (f) fwrite(trace[k], 1, trace_len[k], f); } if (from == 1) trace_left = 61; if (!--trace_left && f) fflush(f); }
              trace_now = (trace_now + 1) % 8; trace_len[trace_now] = 0; }
            last_steps = ui_steps; last_covers = count_cover + count_kept; last_shape = seen_shape; on_black = 0; count_kept = 0; frame_count++; if (seen_shape) no_camera = 0; else if (++no_camera == 30) { normal_frames = 0; boxed = 0; last_g = 0; }
            count_cover = count_marker = count_pixel = count_video = count_unread = 0; turn_x = turn_y = 1; in_pixels = 0;
            InterlockedExchange(&ui_phase, 0); InterlockedExchange(&ui_steps, 0); InterlockedExchange(&cameras_changed, 0); seen_shape = 0; seen_x = 0;
            attach(fix || capturing); ID3D11DeviceContext_Release(c); ID3D11Texture2D_Release(back);
        }
        ID3D11Device_Release(d);
    }
}
static __thread int inside;
static HRESULT STDMETHODCALLTYPE my_Present(IDXGISwapChain *s, UINT i, UINT f) {
    if (!inside++ && !(f & DXGI_PRESENT_TEST)) frame_end(s);
    HRESULT h = ((HRESULT(STDMETHODCALLTYPE *)(IDXGISwapChain *, UINT, UINT))old(s, SLOT(IDXGISwapChainVtbl, Present)))(s, i, f); inside--; return h; }
static HRESULT STDMETHODCALLTYPE my_Present1(IDXGISwapChain1 *s, UINT i, UINT f, const DXGI_PRESENT_PARAMETERS *p) {
    if (!inside++ && !(f & DXGI_PRESENT_TEST)) frame_end((IDXGISwapChain *)s);
    HRESULT h = ((HRESULT(STDMETHODCALLTYPE *)(IDXGISwapChain1 *, UINT, UINT, const DXGI_PRESENT_PARAMETERS *))old(s, SLOT(IDXGISwapChain1Vtbl, Present1)))(s, i, f, p); inside--; return h; }
static void watch_chain(IUnknown *s) {
    IDXGISwapChain1 *one = NULL; if (!s) return; hook(s, SLOT(IDXGISwapChainVtbl, Present), my_Present);
    if (SUCCEEDED(IUnknown_QueryInterface(s, &IID_IDXGISwapChain1, (void **)&one))) { hook(one, SLOT(IDXGISwapChain1Vtbl, Present), my_Present); hook(one, SLOT(IDXGISwapChain1Vtbl, Present1), my_Present1); IDXGISwapChain1_Release(one); }
    say("Watching the game's picture"); }
static HRESULT STDMETHODCALLTYPE my_CreateSwapChain(IDXGIFactory *f, IUnknown *d, DXGI_SWAP_CHAIN_DESC *s, IDXGISwapChain **o) {
    HRESULT h = ((HRESULT(STDMETHODCALLTYPE *)(IDXGIFactory *, IUnknown *, DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **))old(f, SLOT(IDXGIFactoryVtbl, CreateSwapChain)))(f, d, s, o); if (SUCCEEDED(h) && o) watch_chain((IUnknown *)*o); return h; }
static HRESULT STDMETHODCALLTYPE my_CreateSwapChainForHwnd(IDXGIFactory2 *f, IUnknown *d, HWND w, const DXGI_SWAP_CHAIN_DESC1 *s, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *fs, IDXGIOutput *r, IDXGISwapChain1 **o) {
    HRESULT h = ((HRESULT(STDMETHODCALLTYPE *)(IDXGIFactory2 *, IUnknown *, HWND, const DXGI_SWAP_CHAIN_DESC1 *, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *, IDXGIOutput *, IDXGISwapChain1 **))old(f, SLOT(IDXGIFactory2Vtbl, CreateSwapChainForHwnd)))(f, d, w, s, fs, r, o); if (SUCCEEDED(h) && o) watch_chain((IUnknown *)*o); return h; }
#define DV(m) SLOT(ID3D11DeviceVtbl, m)
#define DOLD(m, c) ((__typeof__(((ID3D11DeviceVtbl *)0)->m))old(c, DV(m)))
static HRESULT STDMETHODCALLTYPE my_CreateVertexShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11VertexShader **o) { HRESULT h = DOLD(CreateVertexShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o) { name_shader(*o, c, n); CLIP(deep_keep(*o, c, n);) } return h; }
static HRESULT STDMETHODCALLTYPE my_CreatePixelShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11PixelShader **o) { HRESULT h = DOLD(CreatePixelShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o) { name_shader(*o, c, n); CLIP(deep_keep(*o, c, n);) } return h; }
static HRESULT STDMETHODCALLTYPE my_CreateComputeShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11ComputeShader **o) { HRESULT h = DOLD(CreateComputeShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o && !making_own) { name_shader(*o, c, n); sprite_mark(*o, c, n); CLIP(deep_keep(*o, c, n);) } return h; }
CLIP(static HRESULT STDMETHODCALLTYPE my_CreateGeometryShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11GeometryShader **o) { HRESULT h = DOLD(CreateGeometryShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o) { name_shader(*o, c, n); deep_keep(*o, c, n); } return h; })
static HRESULT STDMETHODCALLTYPE my_CreateDeferredContext(ID3D11Device *d, UINT f, ID3D11DeviceContext **o) { HRESULT h = DOLD(CreateDeferredContext, d)(d, f, o); if (SUCCEEDED(h) && o && *o && !making_own) add_context(*o); return h; }
static void watch_device(ID3D11Device *d) {
    IDXGIDevice *g = NULL; IDXGIAdapter *a = NULL; IDXGIFactory *f = NULL; IDXGIFactory2 *f2 = NULL;
    hook(d, DV(CreateVertexShader), my_CreateVertexShader); hook(d, DV(CreatePixelShader), my_CreatePixelShader); hook(d, DV(CreateDeferredContext), my_CreateDeferredContext); hook(d, DV(CreateComputeShader), my_CreateComputeShader); CLIP(hook(d, DV(CreateGeometryShader), my_CreateGeometryShader);)
    if (SUCCEEDED(ID3D11Device_QueryInterface(d, &IID_IDXGIDevice, (void **)&g)) && SUCCEEDED(IDXGIDevice_GetAdapter(g, &a)) && SUCCEEDED(IDXGIAdapter_GetParent(a, &IID_IDXGIFactory, (void **)&f))) {
        hook(f, SLOT(IDXGIFactoryVtbl, CreateSwapChain), my_CreateSwapChain);
        if (SUCCEEDED(IDXGIFactory_QueryInterface(f, &IID_IDXGIFactory2, (void **)&f2))) { hook(f2, SLOT(IDXGIFactory2Vtbl, CreateSwapChain), my_CreateSwapChain); hook(f2, SLOT(IDXGIFactory2Vtbl, CreateSwapChainForHwnd), my_CreateSwapChainForHwnd); IDXGIFactory2_Release(f2); }
    }
    if (f) IDXGIFactory_Release(f); if (a) IDXGIAdapter_Release(a); if (g) IDXGIDevice_Release(g); say("Graphics device ready");
}
HRESULT WINAPI layer_D3D11CreateDevice(IDXGIAdapter *a, D3D_DRIVER_TYPE t, HMODULE m, UINT f, const D3D_FEATURE_LEVEL *l, UINT n, UINT v, ID3D11Device **d, D3D_FEATURE_LEVEL *o, ID3D11DeviceContext **c) {
    PFN_D3D11_CREATE_DEVICE p = (PFN_D3D11_CREATE_DEVICE)GetProcAddress(load_real(), "D3D11CreateDevice"); if (!p) return E_FAIL;
    HRESULT h = p(a, t, m, f, l, n, v, d, o, c); if (SUCCEEDED(h) && d && *d) watch_device(*d); return h; }
HRESULT WINAPI layer_D3D11CreateDeviceAndSwapChain(IDXGIAdapter *a, D3D_DRIVER_TYPE t, HMODULE m, UINT f, const D3D_FEATURE_LEVEL *l, UINT n, UINT v, const DXGI_SWAP_CHAIN_DESC *s, IDXGISwapChain **sc, ID3D11Device **d, D3D_FEATURE_LEVEL *o, ID3D11DeviceContext **c) {
    PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN p = (PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN)GetProcAddress(load_real(), "D3D11CreateDeviceAndSwapChain"); if (!p) return E_FAIL;
    HRESULT h = p(a, t, m, f, l, n, v, s, sc, d, o, c); if (SUCCEEDED(h) && d && *d) watch_device(*d); if (SUCCEEDED(h) && sc && *sc) watch_chain((IUnknown *)*sc); return h; }

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, void *x) {
    if (why == DLL_PROCESS_ATTACH) {
        self = h; InitializeCriticalSection(&lock); DisableThreadLibraryCalls(h); DWORD n = GetModuleFileNameW(h, folder, MAX_PATH); while (n && folder[n - 1] != L'\\') n--; folder[n] = 0;
        test_off = GetEnvironmentVariableW(L"COD_UW_TEST_OFF", NULL, 0) > 0; test_pointer = GetEnvironmentVariableW(L"COD_UW_TEST_POINTER", NULL, 0) > 0; test_icons = GetEnvironmentVariableW(L"COD_UW_TEST_ICONS", NULL, 0) > 0; if (GetEnvironmentVariableW(L"COD_UW_TEST_SOON", NULL, 0)) quick = 40; test_capture = GetEnvironmentVariableW(L"COD_UW_TEST_CAPTURE", NULL, 0) > 0;
    }
    return TRUE;
}
