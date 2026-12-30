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
typedef struct { char *name; BYTE head[8]; BYTE a[72]; float *mat; BYTE b[504]; } Model;
static BYTE *const base = (BYTE *)0x140000000;
static const DWORD slots[6] = { 0x788115C, 0x78810FC, 0x7881124, 0x78810E4, 0x78810DC, 0x788110C }, samples[5] = { 0x080000, 0x100000, 0x250000, 0x400000, 0x600000 };
static const char *names[6] = { "BinkGetFrameBuffersInfo", "BinkRegisterFrameBuffers", "BinkClose", "BinkDoFrame", "BinkGoto", "BinkOpen" };
static IDXGISwapChain *volatile kept;
static ID3D11Device *device; static ID3D11DeviceContext *context;
static int failed; static float k, nearer = 1;
#pragma pack(push, 1)
typedef struct { char *name; DWORD flags; BYTE kind, modified; WORD gap; float now[4], waiting[4], own[4], least, most; } Setting;
#pragma pack(pop)
static Setting *cg;
static void ok(int good, const char *what) { printf("%s %s\n", good ? "PASS" : "FAIL", what); if (!good) failed++; }
static void *take(SIZE_T n) { return VirtualAlloc(0, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static void frames(int ms) { DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { IDXGISwapChain_Present(kept, 0, 0); Sleep(10); } }

typedef struct { Effect *e; int part, count, pick, grow; float *now, *stock; } Part;
static Part parts[200]; static int part_count; static BYTE *pool; static int effects;
static void load(BYTE *b, long n)
{
    BYTE *end = b + n; pool = (BYTE *)take(0x20000); pool += 0x8000;
    while (b < end)
    {
        Effect *e = (Effect *)pool + effects * 7; char *name = (char *)take(4096); DWORD count = *(DWORD *)(b + 160), i;
        strcpy(name, (char *)b); memcpy(e, b + 96, 64); b += 164; e->name = name; e->parts = (BYTE *)take(count * 0x138);
        for (i = 0; i < count; i++)
        {
            BYTE *p = e->parts + i * 0x138; DWORD c, pick; Part *q = &parts[part_count++];
            memcpy(p, b, 0x138); b += 0x138; c = *(DWORD *)b; pick = *(DWORD *)(b + 4); b += 8;
            q->e = e; q->part = i; q->count = c; q->pick = pick; q->stock = (float *)b; q->now = (float *)take(c * 80 + 16);
            q->grow = strstr(name, "/flood/") || strstr(name, "submerge") ? 2 : strstr(name, "tocam") ? 0 : 1;
            memcpy(q->now, b, c * 80); *(void **)(p + 200) = c ? q->now : 0; b += c * 80;
        }
        effects++;
    }
}
static void check(const char *when, int changed)
{
    int i, s, f, bad = 0, wide = 0;
    for (i = 0; i < part_count; i++) for (s = 0; s < parts[i].count; s++) for (f = 0; f < 20; f++)
    {
        Part *p = &parts[i]; float want = p->stock[s * 20 + f], x;
        int across = f == 7 || f == 17, down = f == 8 || f == 18;
        if (changed && p->pick && p->grow && (across || down)) { want *= (across || p->grow == 2 ? k : 1) * nearer; wide++; }
        x = p->now[s * 20 + f];
        if (fabsf(x - want) > fabsf(want) * 3e-5f) { if (!bad++) printf("  %s part %d sample %d value %d: %g, wanted %g\n", p->e->name, p->part, s, f, x, want); }
    }
    printf("  %d numbers should be larger, %d numbers wrong\n", wide, bad); ok(!bad, when);
}
static Image *image(Image *at, const char *name, BYTE *pixels, DWORD w, DWORD h)
{
    D3D11_TEXTURE2D_DESC d = { w, h, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SUBRESOURCE_DATA s = { pixels, w * 4, 0 };
    at->format = 28; at->len1 = at->len2 = w * h * 4; at->w = w; at->h = h; at->d = at->n = 1; at->name = strcpy(take(64), name);
    if (FAILED(ID3D11Device_CreateTexture2D(device, &d, &s, &at->map)) || FAILED(ID3D11Device_CreateShaderResourceView(device, (ID3D11Resource *)at->map, 0, &at->view))) puts("no picture");
    return at;
}
static DWORD width(Image *i) { ID3D11Resource *r; D3D11_TEXTURE2D_DESC d; ID3D11ShaderResourceView_GetResource(i->view, &r); ID3D11Texture2D_GetDesc((ID3D11Texture2D *)r, &d); ID3D11Resource_Release(r); return d.Width; }
static int right_pixels(Image *i, BYTE *stock, const char *save)
{
    ID3D11Resource *r; ID3D11Texture2D *copy; D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE m; DWORD x, y; int bad = 0;
    ID3D11ShaderResourceView_GetResource(i->view, &r); ID3D11Texture2D_GetDesc((ID3D11Texture2D *)r, &d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; ID3D11Device_CreateTexture2D(device, &d, 0, &copy);
    ID3D11DeviceContext_CopyResource(context, (ID3D11Resource *)copy, r); ID3D11DeviceContext_Map(context, (ID3D11Resource *)copy, 0, D3D11_MAP_READ, 0, &m);
    for (y = 0; y < d.Height; y++) for (x = 0; x < d.Width; x++)
    {
        DWORD extra = d.Width - 1280, from = x >= extra ? x - extra : (extra - 1 - x) / 5;
        if (((DWORD *)((BYTE *)m.pData + y * m.RowPitch))[x] != ((DWORD *)stock)[y * 1280 + from]) bad++;
    }
    { FILE *f = fopen(save, "wb"); for (y = 0; y < d.Height; y++) fwrite((BYTE *)m.pData + y * m.RowPitch, 4, d.Width, f); fclose(f); }
    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)copy, 0); ID3D11Texture2D_Release(copy); ID3D11Resource_Release(r);
    return !bad;
}
static BYTE *whole(const char *n, long *size) { FILE *f = fopen(n, "rb"); BYTE *b; fseek(f, 0, 2); *size = ftell(f); rewind(f); b = malloc(*size); *size = (long)fread(b, 1, *size, f); fclose(f); return b; }

int main(int c, char **v)
{
    DWORD old, i; long n, m; HMODULE bink = LoadLibraryA(v[1]); BYTE *nt = base + *(DWORD *)(base + 60), *bin = whole(v[3], &n), *paint = whole(v[4], &m);
    DXGI_SWAP_CHAIN_DESC d = { { 1280, 360, { 60, 1 }, DXGI_FORMAT_R8G8B8A8_UNORM }, { 1, 0 }, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1, 0, TRUE }; IDXGISwapChain *chain;
    Image *images; Model *model, *decoy; float *mat, *mat2, back; ID3D11ShaderResourceView *was; void *movie; HMODULE mod; DWORD want;
    setvbuf(stdout, 0, _IONBF, 0); k = (float)atof(v[5]) / (16.f / 9);
    if (GetModuleHandleA(0) != (HMODULE)base || sizeof(Effect) != 64 || sizeof(Image) != 104 || sizeof(Model) != 600) { puts("wrong stand-in"); return 1; }
    VirtualProtect(nt, 256, PAGE_READWRITE, &old); *(DWORD *)(nt + 8) = 0x6A7DBBD5; *(DWORD *)(nt + 80) = 0x07943600;
    for (i = 0; i < 5; i++) { VirtualAlloc(base + samples[i], 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); memset(base + samples[i], 0x33, 16); }
    VirtualAlloc((BYTE *)((ULONG_PTR)(base + slots[4]) & ~0xFFFFull), 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    for (i = 0; i < 6; i++) *(void **)(base + slots[i]) = (void *)GetProcAddress(bink, names[i]);
    d.OutputWindow = CreateWindowExA(WS_EX_NOACTIVATE, "STATIC", "test", WS_POPUP, 0, 0, 1280, 360, 0, 0, 0, 0);
    if (FAILED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &chain, &device, 0, &context))) { puts("no device"); return 1; }
    kept = chain;
    VirtualAlloc(base + 0x700000, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); VirtualAlloc(base + 0x8F0000, 0x60000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); remove("COD-Ultrawide-FOV-2013.txt");
    cg = (Setting *)(base + 0x8F5000); *(Setting **)(base + 0x8F7000) = cg; cg->name = strcpy((char *)base + 0x700101, "cg_fov"); cg->kind = 1; cg->now[0] = cg->waiting[0] = cg->own[0] = 65; cg->least = 1; cg->most = 80;
    cg[5].name = strcpy((char *)base + 0x700201, "ui_cg_fov"); cg[5].kind = 7; *(char **)cg[5].now = strcpy(take(64), "65");
    images = (Image *)take(0x10000) + 9; image(images, "background_start", paint, 1280, 720); image(images + 5, "bkgd_lobby", paint, 1280, 720); image(images + 7, "frontend_cam_art_3", paint, 1280, 720);
    was = images->view; ID3D11ShaderResourceView_AddRef(was);
    mod = LoadLibraryA("hid.dll"); if (!mod) { puts("no mod"); return 1; }
    want = (DWORD)(1280 * k) & ~1u; frames(7000);
    printf("  painting %lu wide, second %lu, another picture %lu\n", width(images), width(images + 7), width(images + 5));
    ok(width(images) == want && width(images + 7) == want, "menu paintings have the shape of the screen"); ok(width(images + 5) == 1280, "another picture of the same size is unchanged");
    ok(right_pixels(images, paint, "wide.rgba"), "painting at the right, mirrored fog at the left");
    { ULONG left = ID3D11ShaderResourceView_Release(was); printf("  views left of the game's own: %lu\n", left); ok(k > 1.01f ? !left : left == 1, "the game's own view was given back once"); }

    movie = ((void *(*)(const char *, DWORD))*(void **)(base + slots[5]))(v[2], 0); ok(movie != 0, "loading movie opened");
    frames(1500); load(bin, n); printf("  %d effects, %d parts\n", effects, part_count);
    { Effect *x = (Effect *)pool + 6; *x = *(Effect *)(pool + 7 * 64); x->name = strcpy(take(64), "vfx/something/else"); }
    model = (Model *)take(0x80000) + 40; decoy = model + 3; mat = take(4096); mat2 = take(4096); mat[3] = mat2[3] = 1; mat[7] = mat2[7] = 2;
    { static const BYTE head[8] = { 1, 1, 2, 0, 0, 0, 0x80, 0x3F }; memcpy(model->head, head, 8); memcpy(decoy->head, head, 8); }
    model->mat = mat; decoy->mat = mat2; decoy->name = strcpy(take(64), "some_other_model"); model->name = strcpy(take(64), "viewmodel_us_space_helmet");
    frames(15000);
    check("first level: only the chosen numbers grew", k > 1.01f);
    back = 2.35f - 2.74f / (0.849f * k); if (back < 0) back = 0; if (back > 1) back = 1;
    printf("  helmet at %g, wanted %g\n", mat[5], -back); ok(fabsf(mat[5] + back) < 1e-5f && mat[4] == 0 && mat[6] == 0 && mat[3] == 1 && mat[7] == 2, "helmet moved back"); ok(mat2[5] == 0, "another model is unchanged");
    frames(4000); check("a few seconds later: nothing grew twice", k > 1.01f);
    for (i = 66; i <= 90; i++) { char *t = take(64); sprintf(t, "%lu", i); *(char **)cg[5].now = t; frames(40); } frames(1500); nearer = tanf(45 * 3.14159265f / 180) / tanf(32.5f * 3.14159265f / 180);
    check("field of view chosen during play: the pictures follow", k > 1.01f);
    for (i = 0; i < (DWORD)part_count; i++) memcpy(parts[i].now, parts[i].stock, parts[i].count * 80);
    mat[5] = 0; frames(3500); check("the same level loaded again: changed again", k > 1.01f); ok(fabsf(mat[5] + back) < 1e-5f, "helmet moved again");
    images->name = 0; memset(pool - 0x8000, 0xCC, 0x20000); model->name = (char *)1; frames(2500); ok(1, "level unloaded with broken data left behind");
    { static IDXGISwapChain *volatile spare; IDXGISwapChain *s2; ID3D11Device *d2; ID3D11DeviceContext *c2; void *real, *was2; DWORD end;
      D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &s2, &d2, 0, &c2); real = *(void **)s2; kept = s2; frames(3000); ok((*(void **)s2 != real) == (k > 1.01f), "a new screen is watched");
      D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &s2, &d2, 0, &c2); was2 = *(void **)s2; spare = s2; kept = 0; for (end = GetTickCount() + 4000; GetTickCount() < end;) Sleep(10);
      ok(*(void **)spare == was2, "the game quits: nothing else is touched"); }
    printf("failed %d\n", failed); return failed;
}
