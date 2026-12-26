// Black Ops III graphics-layer trial. A d3d11.dll that passes everything to Windows' own d3d11.dll.
// The fix starts on. F9: the fix on and off. F8: its 3D camera part on and off. F10: record one frame to files. A few recordings are also made by themselves.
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

#define SLOT(type, name) (offsetof(type, name) / sizeof(void *))
__attribute__((used)) static const char tag[] = "COD-ULTRAWIDE-B3-LAYER 4"; // the installer only replaces or removes a file with this text
static HMODULE self, real;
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
static int fix = 1, wide = 1;      // F9, F8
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
typedef struct { UINT slot, w, h, format; } Tex; static int textures(ID3D11DeviceContext *c, Tex *t);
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
        if (q && SUCCEEDED(ID3D11Resource_QueryInterface(q, &IID_ID3D11Texture2D, (void **)&x))) { D3D11_TEXTURE2D_DESC d; ID3D11Texture2D_GetDesc(x, &d); t[n++] = (Tex){ i, d.Width, d.Height, d.Format }; ID3D11Texture2D_Release(x); }
        if (q) ID3D11Resource_Release(q); ID3D11ShaderResourceView_Release(v[i]); }
    return n;
}
static int is_video(ID3D11DeviceContext *c) {
    Tex t[8]; int n = textures(c, t); for (int i = 0; i < n; i++) if ((t[i].format == DXGI_FORMAT_R8_UNORM || t[i].format == DXGI_FORMAT_R8_TYPELESS) && t[i].w >= 480 && fabs((double)t[i].w / t[i].h - 16.0 / 9) < 0.2) {
        int half = 0; for (int k = 0; k < n; k++) half += t[k].format == t[i].format && abs((int)t[k].w * 2 - (int)t[i].w) < 32 && abs((int)t[k].h * 2 - (int)t[i].h) < 32; if (half >= 2) return 1; }
    return 0;
}
static __thread int placed_as; // how the current HUD step was placed, for recordings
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
#define HIP (2.1835 * narrow * 9 / 16)
static double turn_x = 1, turn_y = 1; // what the camera fix does to places on the screen, for world icons
static float seen_x, seen_shape, given_x; // the first camera of the frame, for the log
static int widen(float *m, UINT size) {
    int n = size / 4, changed = 0; double aspect = 16.0 / 9 / narrow;
    for (int i = 0; i + 16 <= n; i += 4) {
        int t, what; double la, shape = 16.0 / 9; what = camera_at(m + i, shape, 0.004, &t, &la); if (!what) { shape = aspect; what = camera_at(m + i, shape, 0.008, &t, &la); } if (!what) continue;
        double x = what == 1 ? la : 1 / la, y = x * shape; if (x < 0.15 || x > 60) continue; // blur steps hold small numbers in the same pattern
        double g = y * 9 / 16, nx = max(g * narrow, min(g, HIP)), kx = nx / x, ky = nx * aspect / y;
        if (!seen_shape) { seen_x = (float)x; given_x = (float)nx; seen_shape = (float)shape; turn_x = kx; turn_y = ky; }
        i += 12; if (fabs(kx - 1) < 1e-4 && fabs(ky - 1) < 1e-4) continue;
        if (what == 2) { kx = 1 / kx; ky = 1 / ky; } for (int j = 0; j < 4; j++) { m[i - 12 + (t ? j : j * 4)] *= (float)kx; m[i - 12 + (t ? 4 + j : j * 4 + 1)] *= (float)ky; }
        changed++;
    }
    return changed;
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
static void corners_pass_on(Corners *k) {
    static void *pages[16384]; ULONG_PTR n = 16384; DWORD g; double t = ms(); if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, k->copy, k->size, pages, &n, &g)) n = 0;
    for (ULONG_PTR i = 0; i < n; i++) { size_t at = (BYTE *)pages[i] - k->copy, z = min((size_t)4096, k->size - at); memcpy((BYTE *)k->real + at, pages[i], z); }
    k->real = NULL; corners_ms += ms() - t; corners_maps++;
}
static volatile LONG in_pixels; // the game's second 2D setup counts real screen pixels, and has the right shape already
static Hud hud; static int icons_allowed; static LONG count_cover, count_marker, count_pixel, count_video, count_unread;
static HudPlace place(ID3D11DeviceContext *c, UINT count, unsigned long long look) {
    HudPlace r = { HUD_NARROW }; ID3D11Buffer *b = NULL; UINT stride = 0, from = 0; if (corners_off) return r;
    ID3D11DeviceContext_IAGetVertexBuffers(c, 0, 1, &b, &stride, &from); if (!b) return r;
    Corners *k = corners_of(b); if (!k && stride == 32) k = corners_watch(c, b);
    UINT n = count / 6 * 4; size_t at = from + (size_t)max(at_base, 0) * 32;
    if (k && stride == 32 && !k->real && n && n < 4000 && at + n * 32 <= k->size) r = hud_place(&hud, (float *)(k->copy + at), n, look); else count_unread++;
    ID3D11Buffer_Release(b); return r;
}
// The game finishes the 3D picture with one opaque full-screen step onto the final picture. Everything drawn onto it after that is HUD or menu.
typedef struct { UINT nv, ns; D3D11_VIEWPORT v[16]; D3D11_RECT s[16]; } Saved;
static int ui_begin(ID3D11DeviceContext *c, Saved *o, UINT count) {
    placed_as = 0; if (!fix || narrow >= 0.99 || !back_id) return 0;
    ID3D11RenderTargetView *rt = NULL; ID3D11Resource *res = NULL; ID3D11DeviceContext_OMGetRenderTargets(c, 1, &rt, NULL); if (!rt) return 0;
    ID3D11RenderTargetView_GetResource(rt, &res); int is_back = res == back_id; if (res) ID3D11Resource_Release(res); if (!is_back) { ID3D11RenderTargetView_Release(rt); return 0; }
    o->nv = 16; ID3D11DeviceContext_RSGetViewports(c, &o->nv, o->v); int full = o->nv && o->v[0].Width >= screen_w - 1 && o->v[0].Height >= screen_h - 1, video = 0; HudPlace at = { HUD_NARROW };
    if (!o->nv) { ID3D11RenderTargetView_Release(rt); return 0; }
    if (!ui_phase) {
        ID3D11BlendState *bs = NULL; float f[4]; UINT m; int on = 0; ID3D11DeviceContext_OMGetBlendState(c, &bs, f, &m);
        if (bs) { D3D11_BLEND_DESC d; ID3D11BlendState_GetDesc(bs, &d); on = d.RenderTarget[0].BlendEnable; ID3D11BlendState_Release(bs); }
        if (!on && full) InterlockedExchange(&ui_phase, 1);
        if (on || !full || !(video = is_video(c))) { ID3D11RenderTargetView_Release(rt); return 0; } // the 3D picture itself stays as it is, a video drawn this way does not
    } else {
        InterlockedIncrement(&ui_steps); if (in_pixels) { count_pixel++; placed_as = 4; ID3D11RenderTargetView_Release(rt); return 0; }
        ID3D11PixelShader *ps = NULL; if (full) { ID3D11DeviceContext_PSGetShader(c, &ps, NULL, NULL); at = place(c, count, shader_name(ps)); if (ps) ID3D11PixelShader_Release(ps); }
        if (at.kind == HUD_MARKER && !icons_allowed) at.kind = HUD_NARROW;
        if (at.kind == HUD_COVER && !(video = is_video(c))) { count_cover++; placed_as = 1; ID3D11RenderTargetView_Release(rt); return 0; }
    }
    o->ns = 16; ID3D11DeviceContext_RSGetScissorRects(c, &o->ns, o->s);
    D3D11_VIEWPORT v[16]; D3D11_RECT s[16]; float k = (float)narrow, x = (float)(screen_w * (1 - narrow) / 2), y = 0;
    if (video) { // keeps its shape, with black at the sides
        ID3D11DeviceContext1 *c1 = NULL; count_video++; placed_as = 3;
        if (SUCCEEDED(ID3D11DeviceContext_QueryInterface(c, &IID_ID3D11DeviceContext1, (void **)&c1))) { D3D11_RECT side[2] = { { 0, 0, (LONG)x, (LONG)screen_h }, { (LONG)(screen_w - x), 0, (LONG)screen_w, (LONG)screen_h } }; float black[4] = { 0, 0, 0, 1 }; ID3D11DeviceContext1_ClearView(c1, (ID3D11View *)rt, black, side, 2); ID3D11DeviceContext1_Release(c1); }
    } else if (at.kind == HUD_MARKER) { // normal shape, on its target. Where the target is outside our view but inside the game's, it waits at the edge.
        double gx = at.ax / 960 - 1, gy = at.ay / 540 - 1, tx = gx * turn_x, ty = gy * turn_y, e = 0.92, ex = 1 - (1 - e) * narrow; count_marker++; placed_as = 2;
        if (fabs(gx) <= 1 && fabs(gy) <= 1) { tx = max(-ex, min(ex, tx)); ty = max(-e, min(e, ty)); }
        x = (float)max(-16000.0, min(16000.0, screen_w * (tx + 1) / 2 - at.ax / 1920 * screen_w * narrow)); y = (float)max(-16000.0, min(16000.0, screen_h * (ty + 1) / 2 - at.ay / 1080 * screen_h));
    }
    ID3D11RenderTargetView_Release(rt);
    for (UINT i = 0; i < o->nv; i++) { v[i] = o->v[i]; v[i].TopLeftX = x + v[i].TopLeftX * k; v[i].Width *= k; v[i].TopLeftY += y; }
    for (UINT i = 0; i < o->ns; i++) { s[i] = o->s[i]; int all = s[i].left <= 0 && s[i].top <= 0 && s[i].right >= (LONG)screen_w && s[i].bottom >= (LONG)screen_h;
        if (all && at.kind == HUD_MARKER) continue; s[i].left = (LONG)floorf(x + s[i].left * k); s[i].right = (LONG)ceilf(x + s[i].right * k); s[i].top += (LONG)y; s[i].bottom += (LONG)y; }
    ID3D11DeviceContext_RSSetViewports(c, o->nv, v); if (o->ns) ID3D11DeviceContext_RSSetScissorRects(c, o->ns, s);
    return 1;
}
static void ui_end(ID3D11DeviceContext *c, Saved *o) { ID3D11DeviceContext_RSSetViewports(c, o->nv, o->v); if (o->ns) ID3D11DeviceContext_RSSetScissorRects(c, o->ns, o->s); }
#define DRAWN(kind, n, inst, index, base, first, call) Saved o; at_index = index; at_base = base; at_first = first; draw_row(c, kind, n, inst); int u = ui_begin(c, &o, n); if (capturing && placed_as) row("%ld,%p,placed,%d,,,,,,,,,,,,,,,,,\n", (long)sequence, c, placed_as); call; if (u) ui_end(c, &o)
static void STDMETHODCALLTYPE my_DrawIndexed(ID3D11DeviceContext *c, UINT n, UINT s, INT b) { DRAWN("indexed", n, 1, s, b, 0, OLD(DrawIndexed, c)(c, n, s, b)); }
static void STDMETHODCALLTYPE my_Draw(ID3D11DeviceContext *c, UINT n, UINT s) { DRAWN("draw", n, 1, 0, s, 0, OLD(Draw, c)(c, n, s)); }
static void STDMETHODCALLTYPE my_DrawIndexedInstanced(ID3D11DeviceContext *c, UINT n, UINT i, UINT s, INT b, UINT f) { DRAWN("indexed-inst", n, i, s, b, f, OLD(DrawIndexedInstanced, c)(c, n, i, s, b, f)); }
static void STDMETHODCALLTYPE my_DrawInstanced(ID3D11DeviceContext *c, UINT n, UINT i, UINT s, UINT f) { DRAWN("inst", n, i, 0, s, f, OLD(DrawInstanced, c)(c, n, i, s, f)); }
static void STDMETHODCALLTYPE my_ExecuteCommandList(ID3D11DeviceContext *c, ID3D11CommandList *l, BOOL r) { if (capturing) row("%ld,%p,execute,,,,,,,,,,,,,,,,,,\n", InterlockedIncrement(&sequence), c); OLD(ExecuteCommandList, c)(c, l, r); }
static void STDMETHODCALLTYPE my_CopyResource(ID3D11DeviceContext *c, ID3D11Resource *d, ID3D11Resource *s) { if (capturing) row("%ld,%p,copy,,,%p,,,,,,,,,,,,,,,\n", InterlockedIncrement(&sequence), c, d); OLD(CopyResource, c)(c, d, s); }
// Looks at a constant buffer on its way to the graphics card. Returns new contents if they must change, else NULL.
static float *constants(void *c, void *r, const void *p, UINT n) {
    static __thread float m[16384]; if (n > sizeof m || !(capturing || (fix && narrow < 0.99 && IS_CAMERA_SIZE(n)))) return NULL;
    memcpy(m, p, n); if (capturing) { find_cameras(c, r, m, n); keep(r, m, n); }
    if (n == 3024) in_pixels = fabsf(m[32] * screen_w - 2) < 0.01f && fabsf(m[37] * screen_h + 2) < 0.01f;
    if (!WIDENING || !IS_CAMERA_SIZE(n) || !widen(m, n)) return NULL;
    InterlockedIncrement(&cameras_changed); return m; }
static void corners_update(void *r, const D3D11_BOX *b, const void *p) { Corners *k = corners[0].b && p ? corners_of(r) : NULL; if (k) { UINT a = b ? b->left : 0, e = b ? b->right : k->size; if (a < e && e <= k->size) memcpy(k->copy + a, p, e - a); } }
static void STDMETHODCALLTYPE my_UpdateSubresource(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s, const D3D11_BOX *b, const void *p, UINT rp, UINT dp) {
    corners_update(r, b, p); UINT n = !b && p ? cb_size(r) : 0; float *m = n ? constants(c, r, p, n) : NULL; OLD(UpdateSubresource, c)(c, r, s, b, m ? m : p, rp, dp); }
static void STDMETHODCALLTYPE my_UpdateSubresource1(ID3D11DeviceContext1 *c, ID3D11Resource *r, UINT s, const D3D11_BOX *b, const void *p, UINT rp, UINT dp, UINT f) {
    corners_update(r, b, p); UINT n = p ? cb_size(r) : 0; if (n && b) n = b->right > b->left && b->right - b->left < n ? b->right - b->left : n; float *m = n ? constants(c, r, p, n) : NULL;
    ((__typeof__(((ID3D11DeviceContext1Vtbl *)0)->UpdateSubresource1))context_old(c, SLOT(ID3D11DeviceContext1Vtbl, UpdateSubresource1)))(c, r, s, b, m ? m : p, rp, dp, f); }
typedef struct { void *c, *r, *p; UINT n; } Mapped; static __thread Mapped mapped[32];
static HRESULT STDMETHODCALLTYPE my_Map(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s, D3D11_MAP t, UINT f, D3D11_MAPPED_SUBRESOURCE *m) {
    HRESULT hr = OLD(Map, c)(c, r, s, t, f, m);
    Corners *k = corners[0].b ? corners_of(r) : NULL; if (k && SUCCEEDED(hr) && m && m->pData && t != D3D11_MAP_READ) { k->real = m->pData; m->pData = k->copy; return hr; }
    if (SUCCEEDED(hr) && m && m->pData && t != D3D11_MAP_READ) { UINT n = cb_size(r); if (n && (capturing || IS_CAMERA_SIZE(n))) { int k = -1; for (int i = 0; i < 32; i++) { if (mapped[i].p && mapped[i].r == r && mapped[i].c == c) { k = i; break; } if (k < 0 && !mapped[i].p) k = i; } if (k >= 0) mapped[k] = (Mapped){ c, r, m->pData, n }; } }
    return hr; }
static void STDMETHODCALLTYPE my_Unmap(ID3D11DeviceContext *c, ID3D11Resource *r, UINT s) {
    Corners *k = corners[0].b ? corners_of(r) : NULL; if (k && k->real) { corners_pass_on(k); OLD(Unmap, c)(c, r, s); return; }
    for (int i = 0; i < 32; i++) if (mapped[i].p && mapped[i].c == c && mapped[i].r == r) { float *m = constants(c, r, mapped[i].p, mapped[i].n); if (m) memcpy(mapped[i].p, m, mapped[i].n); mapped[i].p = NULL; }
    OLD(Unmap, c)(c, r, s); }
static const struct { int slot; void *mine; } capture_hooks[] = {
    { CV(DrawIndexed), my_DrawIndexed }, { CV(Draw), my_Draw }, { CV(DrawIndexedInstanced), my_DrawIndexedInstanced }, { CV(DrawInstanced), my_DrawInstanced },
    { CV(ExecuteCommandList), my_ExecuteCommandList }, { CV(CopyResource), my_CopyResource }, { CV(UpdateSubresource), my_UpdateSubresource }, { CV(Map), my_Map }, { CV(Unmap), my_Unmap },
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

// ---- the mouse pointer. The game's clicks are left alone. While menus are narrowed, the pointer is drawn where a click really lands.
static HWND window; static WNDPROC game_proc; static HCURSOR blank; static volatile LONG hide_pointer;
static LRESULT CALLBACK my_window(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (hide_pointer && m == WM_SETCURSOR && LOWORD(b) == HTCLIENT) { SetCursor(blank); return TRUE; }
    LRESULT r = CallWindowProcA(game_proc, w, m, a, b); if (hide_pointer && m == WM_MOUSEMOVE) SetCursor(blank); return r;
}
static int pointer_position(double *x, double *y) {
    CURSORINFO i = { sizeof i }; RECT r; POINT p; if (test_pointer) { *x = .5; *y = .25; return 1; }
    if (!window || GetForegroundWindow() != window || !GetCursorInfo(&i) || !(i.flags & CURSOR_SHOWING) || !i.hCursor || !GetClientRect(window, &r) || r.right < 1 || r.bottom < 1) return 0;
    if (!GetCursorPos(&p) || !ScreenToClient(window, &p)) return 0; static POINT rest; static DWORD moved; if (p.x != rest.x || p.y != rest.y || GetAsyncKeyState(VK_LBUTTON) < 0) { rest = p; moved = GetTickCount(); } if (GetTickCount() - moved > 3000) return 0; // rests out of sight
    *x = (double)p.x / r.right; *y = (double)p.y / r.bottom; return *x >= 0 && *x <= 1 && *y >= 0 && *y <= 1;
}
static void watch_window(IDXGISwapChain *sc) {
    DXGI_SWAP_CHAIN_DESC d; if (window || FAILED(IDXGISwapChain_GetDesc(sc, &d)) || !d.OutputWindow) return;
    BYTE and[128], xor[128]; memset(and, 0xFF, 128); memset(xor, 0, 128); // fully see-through
    blank = CreateCursor(self, 0, 0, 32, 32, and, xor); game_proc = (WNDPROC)GetWindowLongPtrA(d.OutputWindow, GWLP_WNDPROC); window = d.OutputWindow;
    if (blank && game_proc) SetWindowLongPtrA(window, GWLP_WNDPROC, (LONG_PTR)my_window); say("Watching the pointer, window %p", window);
}
static ID3D11Device *made_for; static ID3D11VertexShader *vs; static ID3D11PixelShader *ps; static ID3D11DeviceContext *own; static int making_own;
static void draw_pointer(ID3D11Device *d, ID3D11DeviceContext *c, ID3D11Texture2D *back, double x, double y) {
    if (made_for != d) {
        made_for = d; vs = NULL; ps = NULL; own = NULL; making_own = 1;
        if (FAILED(ID3D11Device_CreateVertexShader(d, vs_code, sizeof vs_code, NULL, &vs)) || FAILED(ID3D11Device_CreatePixelShader(d, ps_code, sizeof ps_code, NULL, &ps)) || FAILED(ID3D11Device_CreateDeferredContext(d, 0, &own))) say("The pointer cannot be drawn here");
        making_own = 0;
    }
    ID3D11RenderTargetView *rt = NULL; ID3D11CommandList *l = NULL; if (!own || !ps || !vs || FAILED(ID3D11Device_CreateRenderTargetView(d, (ID3D11Resource *)back, NULL, &rt))) return;
    float size = screen_h / 45.f; D3D11_VIEWPORT v = { (float)(screen_w * ((1 - narrow) / 2 + x * narrow)), (float)(screen_h * y), size, size, 0, 1 };
    ID3D11DeviceContext_OMSetRenderTargets(own, 1, &rt, NULL); ID3D11DeviceContext_RSSetViewports(own, 1, &v); ID3D11DeviceContext_IASetPrimitiveTopology(own, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(own, vs, NULL, 0); ID3D11DeviceContext_PSSetShader(own, ps, NULL, 0); ID3D11DeviceContext_Draw(own, 3, 0);
    if (SUCCEEDED(ID3D11DeviceContext_FinishCommandList(own, FALSE, &l))) { ID3D11DeviceContext_ExecuteCommandList(c, l, TRUE); ID3D11CommandList_Release(l); } // TRUE puts the game's drawing state back
    ID3D11RenderTargetView_Release(rt);
}

// ---- the end of each frame
static BOOL was8, was9, was10; static double spent;
static void frame_end(IDXGISwapChain *sc) {
    static int first; static LONG said_ui = -1, said_cam = -1; static DWORD said_at; static float said_x, said_shape; static LONG frames; frames++; ID3D11Device *d = NULL; ID3D11DeviceContext *c = NULL; ID3D11Texture2D *back = NULL; D3D11_TEXTURE2D_DESC bd;
    BOOL k8 = GetAsyncKeyState(VK_F8) < 0, k9 = GetAsyncKeyState(VK_F9) < 0, k10 = GetAsyncKeyState(VK_F10) < 0; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); if (pid != GetCurrentProcessId()) k8 = k9 = k10 = FALSE;
    int p8 = k8 && !was8, p9 = k9 && !was9, p10 = k10 && !was10; was8 = k8; was9 = k9; was10 = k10; if (test_off) { p9 = 1; test_off = 0; } if (test_capture) { p10 = 1; test_capture = 0; }
    if (p9) { fix = !fix; say("Fix %s", fix ? "on" : "off"); } if (p8) { wide = !wide; say("Wide camera %s", wide ? "on" : "off"); }
    if ((!first || fix || p9 || p10 || capturing || attached) && SUCCEEDED(IDXGISwapChain_GetDevice(sc, &IID_ID3D11Device, (void **)&d))) {
        if (SUCCEEDED(IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&back))) {
            ID3D11Device_GetImmediateContext(d, &c); ID3D11Texture2D_GetDesc(back, &bd); add_context(c); screen_w = bd.Width; screen_h = bd.Height; back_id = back;
            narrow = min(1.0, 16.0 / 9 * bd.Height / bd.Width);
            if (!first) { first = 1; say("%s", tag); say("First frame, %u x %u, format %d, samples %u", bd.Width, bd.Height, bd.Format, bd.SampleDesc.Count); }
            if (capturing) capture_stop(c);
            if (fix && GetTickCount() - said_at > 1000 && (labs(ui_steps - said_ui) > 10 || (cameras_changed > 0) != (said_cam > 0) || fabsf(seen_x - said_x) > 0.03f * said_x || seen_shape != said_shape)) {
                said_at = GetTickCount(); said_ui = ui_steps; said_cam = cameras_changed; said_x = seen_x; said_shape = seen_shape;
                static double said_when; static LONG said_frame; double when = ms(), each = said_when && frames > said_frame ? (when - said_when) / (frames - said_frame) : 0; said_when = when; said_frame = frames;
                say("%.1f ms a frame since the last line, %.2f ms of it for HUD positions. HUD steps: %ld full width, %ld on targets, %ld in screen pixels, %ld video, %ld not read", each, spent, count_cover, count_marker, count_pixel, count_video, count_unread);
                if (seen_shape) say("Camera shape %.4f, Field of View %.1f, shown like %.1f. %ld cameras changed, %ld HUD or menu steps narrowed", seen_shape, 114.59156 * atan(16.0 / 9 / (seen_x * seen_shape)), 114.59156 * atan(1 / (given_x / narrow)), cameras_changed, ui_steps);
                else say("No 3D camera, %ld HUD or menu steps narrowed", ui_steps); }
            // By itself: 12 seconds into each scene that follows a loading screen, and again 30 seconds later, up to 10 a session.
            static DWORD empty_since, scene_at; static int empty, stage = 99, own_records, pixel_seen; DWORD now = GetTickCount();
            if (seen_shape) { if (empty && now - empty_since > 1500 / quick) { scene_at = now; stage = 0; } empty = 0; } else if (!empty) { empty = 1; empty_since = now; }
            if (fix && wide && seen_shape && stage < 99 && own_records < 24 && now - scene_at > (stage ? 42000 + (stage - 1) * 60000 : 12000) / quick) { stage++; own_records++; p10 = 1; }
            if (stage < 99 && count_pixel && count_marker + count_pixel > 1 && ++pixel_seen % 1200 == 200 && own_records < 24) { own_records++; p10 = 1; } // the crosshair or other parts in screen pixels are up
            if (p10) { capture_start(d); save_picture(d, c, back, bd); }
            double x, y; int show = fix && narrow < 0.99 && ui_steps > 0; if (fix) watch_window(sc); InterlockedExchange(&hide_pointer, show); if (show && pointer_position(&x, &y)) draw_pointer(d, c, back, x, y);
            hud_frame(&hud); if (!fix) { corners_forget(); corners_off = 0; }
            { static int over; if (corners_maps) { over = corners_ms > 3 ? over + 1 : 0; if (over > 60 && !corners_off) { say("Reading HUD positions takes %.1f ms a frame, turned off", corners_ms); corners_off = 1; } } if (corners_off) corners_forget(); spent = corners_ms; corners_ms = 0; corners_maps = 0; }
            CURSORINFO ci = { sizeof ci }; icons_allowed = !(GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) || test_icons; if (seen_shape && seen_x * seen_shape * 9 / 16 > 3) icons_allowed = 0;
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
static HRESULT STDMETHODCALLTYPE my_CreateVertexShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11VertexShader **o) { HRESULT h = DOLD(CreateVertexShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o) name_shader(*o, c, n); return h; }
static HRESULT STDMETHODCALLTYPE my_CreatePixelShader(ID3D11Device *d, const void *c, SIZE_T n, ID3D11ClassLinkage *l, ID3D11PixelShader **o) { HRESULT h = DOLD(CreatePixelShader, d)(d, c, n, l, o); if (SUCCEEDED(h) && o) name_shader(*o, c, n); return h; }
static HRESULT STDMETHODCALLTYPE my_CreateDeferredContext(ID3D11Device *d, UINT f, ID3D11DeviceContext **o) { HRESULT h = DOLD(CreateDeferredContext, d)(d, f, o); if (SUCCEEDED(h) && o && *o && !making_own) add_context(*o); return h; }
static void watch_device(ID3D11Device *d) {
    IDXGIDevice *g = NULL; IDXGIAdapter *a = NULL; IDXGIFactory *f = NULL; IDXGIFactory2 *f2 = NULL;
    hook(d, DV(CreateVertexShader), my_CreateVertexShader); hook(d, DV(CreatePixelShader), my_CreatePixelShader); hook(d, DV(CreateDeferredContext), my_CreateDeferredContext);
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
