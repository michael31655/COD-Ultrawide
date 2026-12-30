#define COBJMACROS
#include <initguid.h>
#include <windows.h>
#include <d3d11.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
typedef struct { char *name; DWORD flags, size, looping, counts[3]; float r[6]; BYTE *parts; } Effect;
typedef struct { ID3D11Texture2D *map; ID3D11ShaderResourceView *view, *other; DWORD format, type; DWORD pad, len1, len2; WORD w, h, d, n; DWORD level; BYTE *pixels; void *streams[4]; char *name; } Image;
typedef struct { char *name; int len; int kind; BYTE *text; } Layout;
static BYTE *const base = (BYTE *)0x140000000;
static const DWORD slots[6] = { 0xF7D4128, 0xF7D4120, 0xF7D4100, 0xF7D4118, 0xF7D40F0, 0xF7D4130 }, samples[5] = { 0x640000, 0x680000, 0x6B3000, 0x700000, 0x740000 };
static const char *names[6] = { "BinkGetFrameBuffersInfo", "BinkRegisterFrameBuffers", "BinkClose", "BinkDoFrame", "BinkGoto", "BinkOpen" };
static IDXGISwapChain *volatile kept; static ID3D11Device *device; static ID3D11DeviceContext *context;
static Layout layouts[40];
static int failed; static float k; static BYTE *piece[8]; static DWORD len[8];
static void ok(int good, const char *what) { printf("%s %s\n", good ? "PASS" : "FAIL", what); if (!good) failed++; }
static void *take(SIZE_T n) { return VirtualAlloc(0, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static void frames(int ms) { DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { IDXGISwapChain_Present(kept, 0, 0); Sleep(10); } }
static void image(Image *at, const char *name, BYTE *pixels, DWORD format, DWORD w, DWORD h, DWORD bytes)
{
    D3D11_TEXTURE2D_DESC d = { w, h, 1, 1, format, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SUBRESOURCE_DATA s = { pixels, w / 4 * (format == 71 ? 8 : 16), 0 };
    at->format = format; at->len1 = at->len2 = bytes; at->w = w; at->h = h; at->d = at->n = 1; at->name = strcpy(take(64), name);
    if (FAILED(ID3D11Device_CreateTexture2D(device, &d, &s, &at->map)) || FAILED(ID3D11Device_CreateShaderResourceView(device, (ID3D11Resource *)at->map, 0, &at->view))) puts("no picture");
}
static DWORD width(Image *i) { ID3D11Resource *r; D3D11_TEXTURE2D_DESC d; ID3D11ShaderResourceView_GetResource(i->view, &r); ID3D11Texture2D_GetDesc((ID3D11Texture2D *)r, &d); ID3D11Resource_Release(r); return d.Width; }
static int right_blocks(Image *i, BYTE *stock, DWORD w, DWORD side, DWORD size, const char *save)
{
    ID3D11Resource *r; ID3D11Texture2D *copy; D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE m; int bad = 0, x, y, half, n = side / 4, W = w / 4; FILE *f = fopen(save, "wb");
    ID3D11ShaderResourceView_GetResource(i->view, &r); ID3D11Texture2D_GetDesc((ID3D11Texture2D *)r, &d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; ID3D11Device_CreateTexture2D(device, &d, 0, &copy);
    ID3D11DeviceContext_CopyResource(context, (ID3D11Resource *)copy, r); ID3D11DeviceContext_Map(context, (ID3D11Resource *)copy, 0, D3D11_MAP_READ, 0, &m);
    half = (d.Width / 4 - W) / 2;
    for (y = 0; y < (int)d.Height / 4; y++)
    {
        BYTE *row = (BYTE *)m.pData + y * m.RowPitch; fwrite(row, size, d.Width / 4, f);
        for (x = 0; x < (int)d.Width / 4; x++)
        {
            int from = x - half; if (from < 0) from = n - 1 - ((-from - 1) % n); else if (from >= W) from = W - n + (from - W) % n;
            if (memcmp(row + x * size, stock + (y * W + from) * size, size)) bad++;
        }
    }
    fclose(f); printf("  %u x %u, %d wrong blocks\n", d.Width, d.Height, bad);
    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)copy, 0); ID3D11Texture2D_Release(copy); ID3D11Resource_Release(r); return !bad;
}
static float *looks[2];
static int grown(float by) { int p, s, f, bad = 0; for (p = 0; p < 2; p++) for (s = 0; s < 3; s++) for (f = 0; f < 28; f++) { float w = ((float *)piece[4 + p])[s * 28 + f]; if (f == 9 || f == 23) w *= by; if (by > 1 && s == 2 && (f == 3 || f == 17)) w = 0; if (fabsf(looks[p][s * 28 + f] - w) > 1e-4f) { bad++; printf("  part %d look %d number %d: %g, wanted %g\n", p, s, f, looks[p][s * 28 + f], w); } } return !bad; }

#pragma pack(push, 1)
typedef struct { char *name; DWORD flags; BYTE kind, modified; WORD gap; union { DWORD i[4]; float f[4]; } now, waiting, own; union { float least; DWORD count; }; float most; char **list; } Setting;
#pragma pack(pop)
static Setting *cg, *ui, *rate; static char *rates[5] = { "48.00 Hz", "60.00 Hz", "120.00 Hz", "240.00 Hz", "500.00 Hz" };
static char *named(DWORD rva, const char *t) { return strcpy((char *)base + rva, t); }
static void number(Setting *s, char *name, float v, float a, float z) { s->name = name; s->flags = 68; s->kind = 1; s->now.f[0] = s->waiting.f[0] = v; s->own.f[0] = 65; s->least = a; s->most = z; }
static void both(Setting *s, float v) { s->now.f[0] = s->waiting.f[0] = v; }
static int near_(float a, float b) { return fabsf(a - b) < 0.0005f; }
static int kept_number(void) { char t[16] = ""; FILE *f = fopen("COD-Ultrawide-FOV-2014.txt", "rb"); if (f) { fread(t, 1, 15, f); fclose(f); } return atoi(t); }
static void slow(int ms) { Sleep(ms); IDXGISwapChain_Present(kept, 0, 0); }
static DWORD at_script(Layout *l, DWORD at) { return *(DWORD *)(l->text + at); }

int main(int c, char **v)
{
    DWORD old, i; HMODULE bink = LoadLibraryA(v[1]); BYTE *nt = base + *(DWORD *)(base + 60); FILE *f = fopen(v[2], "rb"); int wide;
    DXGI_SWAP_CHAIN_DESC d = { { 1280, 360, { 60, 1 }, DXGI_FORMAT_R8G8B8A8_UNORM }, { 1, 0 }, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1, 0, TRUE }; IDXGISwapChain *chain; Image *images; Effect *e; char *n1, *n2;
    setvbuf(stdout, 0, _IONBF, 0); k = (float)atof(v[3]) / (16.f / 9); wide = k > 1.01f;
    for (i = 0; i < 8 && fread(&len[i], 4, 1, f); i++) { piece[i] = malloc(len[i]); if (fread(piece[i], 1, len[i], f) != len[i]) return 1; }
    fclose(f); if (i != 8 || sizeof(Effect) != 64 || sizeof(Image) != 104 || sizeof(Layout) != 24 || GetModuleHandleA(0) != (HMODULE)base) { puts("wrong stand-in"); return 1; }
    VirtualProtect(nt, 256, PAGE_READWRITE, &old); *(DWORD *)(nt + 8) = 0x6A7F341E; *(DWORD *)(nt + 80) = 0x0F7E6E00;
    if (!VirtualAlloc(base + 0x620000, 0x140000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) { puts("no memory"); return 1; }
    *(DWORD *)(base + 0x633E48) = 0x3FE38E39; for (i = 0; i < 5; i++) memset(base + samples[i], 0x33, 16);
    VirtualAlloc((BYTE *)((ULONG_PTR)(base + slots[4]) & ~0xFFFFull), 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    for (i = 0; i < 6; i++) *(void **)(base + slots[i]) = (void *)GetProcAddress(bink, names[i]);
    d.OutputWindow = CreateWindowExA(WS_EX_NOACTIVATE, "STATIC", "test", WS_POPUP, 0, 0, 1280, 360, 0, 0, 0, 0);
    if (FAILED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &chain, &device, 0, &context))) { puts("no device"); return 1; }
    named(0x700101, "cg_fov"); named(0x700201, "ui_cg_fov"); named(0x700301, "r_refreshRate"); named(0x700401, "in_mouse");
    cg = (Setting *)(base + 0x74B000); ui = cg + 3; rate = cg + 7; *(Setting **)(base + 0x74F000) = cg;
    number(cg, (char *)base + 0x700101, 65, 1, 160); number(ui, (char *)base + 0x700201, 65, 65, 90);
    rate->name = (char *)base + 0x700301; rate->kind = 6; rate->count = 5; rate->list = rates; remove("COD-Ultrawide-FOV-2014.txt");
    kept = chain; if (!LoadLibraryA("hid.dll")) { puts("no mod"); return 1; }
    frames(1500);
    n1 = strcpy(take(64), "ui/lui/sp_hud/stingerm7hud.lua"); n2 = strcpy(take(64), "ui/lui/sp_menus/upgrades.lua");
    layouts[5].name = n1; layouts[5].len = len[0]; layouts[5].kind = 2; layouts[5].text = memcpy(take(len[0]), piece[0], len[0]);
    layouts[9].name = n2; layouts[9].len = len[1]; layouts[9].kind = 2; layouts[9].text = memcpy(take(len[1]), piece[1], len[1]);
    layouts[12] = layouts[5]; layouts[12].text = memcpy(take(len[0]), piece[0], len[0]); layouts[12].text[700] ^= 1;
    frames(1500);
    { int j; DWORD end; for (j = 0; j < 3; j++) { BYTE *t; f = fopen(v[4 + j], "rb"); fseek(f, 0, 2); end = ftell(f); rewind(f); t = take(end); fread(t, 1, end, f); fclose(f); layouts[20 + j].len = end; layouts[20 + j].kind = 2; layouts[20 + j].text = t;
      layouts[20 + j].name = strcpy(take(64), j == 0 ? "ui/lui/cod.lua" : j == 1 ? "ui/lui/advancedvideo.lua" : "ui/lui/pcoptions.lua"); } }
    frames(2500);
    if (wide) ok(*(float *)(layouts[20].text + 0xF249) == 105 && at_script(layouts + 21, 0x41AC) == 0x38FFFF00 && at_script(layouts + 22, 0x1AD4) == 0x38FFFF00 && at_script(layouts + 22, 0x2688) == 0x38FFFF00, "the menu shows the field of view up to 105");
    else ok(at_script(layouts + 21, 0x41AC) == 0x39003C00, "16:9: menus unchanged");
    f = fopen("video.lua", "wb"); fwrite(layouts[21].text, 1, layouts[21].len, f); fclose(f); f = fopen("options.lua", "wb"); fwrite(layouts[22].text, 1, layouts[22].len, f); fclose(f);
    ok(near_(cg->now.f[0], 90.002f) && near_(cg->waiting.f[0], 90.002f) && ui->now.f[0] == 65 && ui->most == 105, "installer's 90 is set, menu maximum raised");
    { DEVMODEA m = { 0 }; int want = 0, j; m.dmSize = sizeof m; EnumDisplaySettingsA(0, ENUM_REGISTRY_SETTINGS, &m); for (j = 0; j < 5; j++) if (atoi(rates[j]) <= (int)m.dmDisplayFrequency + 1) want = j;
      printf("  desktop %lu Hz, setting %s\n", m.dmDisplayFrequency, rates[rate->now.i[0]]); ok(rate->now.i[0] == (DWORD)want && rate->waiting.i[0] == (DWORD)want, "refresh rate follows the desktop"); }
    rate->now.i[0] = rate->waiting.i[0] = 1; frames(1500); ok(rate->now.i[0] == 1, "another refresh rate stays");
    both(ui, 90.002f); frames(50); ok(ui->now.f[0] == 90 && near_(cg->now.f[0], 90.002f), "opening the menu shows a whole number");
    both(ui, 80); frames(200); ok(near_(cg->now.f[0], 90.002f) && !kept_number(), "nothing changes before Apply");
    both(cg, 80); frames(1300); ok(cg->now.f[0] == 80 && kept_number() == 80, "choice in the menu is taken and saved");
    both(cg, 65); frames(50); ok(near_(cg->now.f[0], 80.002f), "a new level keeps the choice");
    both(cg, 50); frames(1300); ok(cg->now.f[0] == 50, "a scene's own value stays"); both(ui, 50); frames(50); both(cg, 72); both(ui, 72); frames(1300); ok(cg->now.f[0] == 72 && kept_number() == 80, "a scene's value copied by the menu is no choice");
    both(cg, 80.002f); both(ui, 80.002f); frames(50); both(ui, 65); frames(100); both(cg, 65); frames(1300); ok(cg->now.f[0] == 65 && kept_number() == 65, "65 can be chosen");
    both(ui, 105); frames(50); both(cg, 105); frames(1300); ok(cg->now.f[0] == 105 && kept_number() == 105, "105 can be chosen");
    slow(120); frames(300);
    ok(layouts[12].len == (int)len[0] && !memcmp(layouts[12].text, piece[0], 700), "a layout with other contents is unchanged");
    ok(layouts[5].len == (int)len[0] && layouts[9].len == (int)len[1] + (wide ? 60 : 0), "layouts found within 1.5 seconds");
    f = fopen("stinger.lua", "wb"); fwrite(layouts[5].text, 1, layouts[5].len, f); fclose(f); f = fopen("upgrades.lua", "wb"); fwrite(layouts[9].text, 1, layouts[9].len, f); fclose(f);
    images = (Image *)take(0x20000) + 9; image(images, "bls_ui_turret_overlay_alt", piece[6], 71, 1024, 512, 349544); image(images + 3, "some_other_picture", piece[6], 71, 1024, 512, 349544);
    image(images + 40, "stinger_hud_full", piece[7], 77, 1920, 1080, 2073600);
    e = (Effect *)take(0x10000) + 30; memcpy(e, piece[2], 64); e->name = strcpy(take(64), "vfx/ui/ui_exo_health_overlay_sp"); e->parts = memcpy(take(len[3]), piece[3], len[3]);
    for (i = 0; i < 2; i++) { looks[i] = memcpy(take(4096), piece[4 + i], 336); *(void **)(e->parts + i * 0x140 + 200) = looks[i]; }
    frames(12000);
    printf("  turret %lu wide, launcher %lu, another picture %lu\n", width(images), width(images + 40), width(images + 3));
    ok(width(images) == 1024 + 8 * (DWORD)(1024 * (k - 1) / 8 + 0.5f) && width(images + 40) == 1920 + 8 * (DWORD)(1920 * (k - 1) / 8 + 0.5f), "pictures have the shape of the screen"); ok(width(images + 3) == 1024, "another picture of the same size is unchanged");
    ok(right_blocks(images, piece[6], 1024, 4, 8, "turret.bc1"), "turret: middle unchanged, edges continued"); ok(right_blocks(images + 40, piece[7], 1920, 40, 16, "launcher.bc3"), "launcher: middle unchanged, grid continued");
    ok(grown(wide ? k : 1), "green edge is wider, everything else as before"); ok(!wide || (*(int *)(e->parts + 12) == 1 && *(int *)(e->parts + 52) == 4000 && *(int *)(e->parts + 0x14C) == 1 && *(int *)(e->parts + 0x174) == 4000), "green edge plays once and fades"); frames(4000); ok(grown(wide ? k : 1), "seconds later: nothing grew twice");
    ok(layouts[9].len == (int)len[1] + (wide ? 60 : 0), "layout changed only once");
    for (i = 0; i < 2; i++) { memcpy(looks[i], piece[4 + i], 336); *(int *)(e->parts + i * 0x140 + 12) = 0x7FFFFFFF; *(int *)(e->parts + i * 0x140 + 52) = 1200; } 
    layouts[9].len = len[1]; layouts[9].text = memcpy(take(len[1]), piece[1], len[1]); frames(3500);
    ok(grown(wide ? k : 1) && layouts[9].len == (int)len[1] + (wide ? 60 : 0), "loaded again: changed again");
    e->name = (char *)1; images->name = 0; memset(e->parts, 0xCC, len[3]); { DWORD end = GetTickCount() + 62000; while (GetTickCount() < end) { IDXGISwapChain_Present(kept, 0, 0); Sleep(5); } } layouts[5].name = (char *)5; frames(2500); ok(1, "unloaded with broken data left behind");
    { static IDXGISwapChain *volatile spare; IDXGISwapChain *s2; ID3D11Device *d2; ID3D11DeviceContext *c2; void *real, *was2; DWORD end;
      D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &s2, &d2, 0, &c2); real = *(void **)s2; kept = s2; frames(3000); ok((*(void **)s2 != real) == wide, "a new screen is watched");
      D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &s2, &d2, 0, &c2); was2 = *(void **)s2; spare = s2; kept = 0; for (end = GetTickCount() + 4000; GetTickCount() < end;) Sleep(10);
      ok(*(void **)spare == was2, "the game quits: nothing else is touched"); }
    printf("failed %d\n", failed); return failed;
}
