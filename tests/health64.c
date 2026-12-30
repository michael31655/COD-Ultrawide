#define COBJMACROS
#include <initguid.h>
#include <windows.h>
#include <d3d11.h>
#include <psapi.h>
#include <stdio.h>
#include <string.h>
typedef struct { ID3D11Texture2D *map; ID3D11ShaderResourceView *view, *other; DWORD format, type; DWORD pad, len1, len2; WORD w, h, d, n; DWORD level; BYTE *pixels; void *streams[4]; char *name; } Image;
typedef struct { IUnknownVtbl *f; LONG count; int gone; } Mark;
static BYTE *const base = (BYTE *)0x140000000;
static const DWORD slots[6] = { 0xF7D4128, 0xF7D4120, 0xF7D4100, 0xF7D4118, 0xF7D40F0, 0xF7D4130 }, samples[5] = { 0x640000, 0x680000, 0x6B3000, 0x700000, 0x740000 };
static const char *names[6] = { "BinkGetFrameBuffersInfo", "BinkRegisterFrameBuffers", "BinkClose", "BinkDoFrame", "BinkGoto", "BinkOpen" };
static IDXGISwapChain *volatile kept; static ID3D11Device *device; static ID3D11DeviceContext *context;
static int failed; static HWND front, own; static BYTE *blank;
static void ok(int good, const char *what) { printf("%s %s\n", good ? "PASS" : "FAIL", what); if (!good) failed++; }
static HRESULT WINAPI ask(IUnknown *t, REFIID i, void **o) { *o = t; ((Mark *)t)->count++; return S_OK; }
static ULONG WINAPI add(IUnknown *t) { return InterlockedIncrement(&((Mark *)t)->count); }
static ULONG WINAPI drop(IUnknown *t) { LONG n = InterlockedDecrement(&((Mark *)t)->count); if (!n) ((Mark *)t)->gone = 1; return n; }
static IUnknownVtbl marks = { ask, add, drop };
static const GUID tag = { 0x6a1c1b3e, 0x1111, 0x4222, { 1, 2, 3, 4, 5, 6, 7, 8 } };
static HWND WINAPI fake_front(void) { return front; }
static void frames(int ms) { DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { if (kept) IDXGISwapChain_Present(kept, 0, 0); Sleep(8); } }
static SIZE_T ram(void) { PROCESS_MEMORY_COUNTERS m; GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m); return m.WorkingSetSize >> 20; }
static DWORD spent(void) { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); return (DWORD)((*(ULONGLONG *)&k + *(ULONGLONG *)&u) / 10000); }
static void watch(ID3D11ShaderResourceView *v, Mark *m) { ID3D11Resource *r; m->f = &marks; m->count = 1; ID3D11ShaderResourceView_GetResource(v, &r); ID3D11Resource_SetPrivateDataInterface(r, &tag, (IUnknown *)m); ID3D11Resource_Release(r); drop((IUnknown *)m); }
static int swap_import(HMODULE m, const char *name, void *to)
{
    BYTE *b = (BYTE *)m; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + *(DWORD *)(b + 60)); IMAGE_IMPORT_DESCRIPTOR *d = (void *)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; d++)
    {
        ULONG_PTR *n = (void *)(b + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk)), *f = (void *)(b + d->FirstThunk); DWORD old;
        for (; *n; n++, f++) if (!(*n >> 63) && !strcmp((char *)b + *n + 2, name)) { VirtualProtect(f, 8, PAGE_READWRITE, &old); *f = (ULONG_PTR)to; VirtualProtect(f, 8, old, &old); return 1; }
    }
    return 0;
}
static void image(Image *at, int places)
{
    D3D11_TEXTURE2D_DESC d = { 1920, 1080, 1, 1, 77, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SUBRESOURCE_DATA s = { blank, 480 * 16, 0 };
    ID3D11ShaderResourceView *v;
    ID3D11Device_CreateTexture2D(device, &d, &s, &at->map); ID3D11Device_CreateShaderResourceView(device, (ID3D11Resource *)at->map, 0, &v);
    if (places == 1) ID3D11ShaderResourceView_AddRef(v);
    at->format = 77; at->w = 1920; at->h = 1080; at->d = at->n = 1; at->name = "stinger_hud_full"; at->other = places ? v : 0; at->view = v; at->len1 = at->len2 = 2073600;
}
static DWORD width(Image *i) { ID3D11Resource *r; D3D11_TEXTURE2D_DESC d; ID3D11ShaderResourceView_GetResource(i->view, &r); ID3D11Texture2D_GetDesc((ID3D11Texture2D *)r, &d); ID3D11Resource_Release(r); return d.Width; }

int main(int c, char **v)
{
    DWORD old, i, began, used; HMODULE bink = LoadLibraryA(v[1]), mod; BYTE *nt = base + *(DWORD *)(base + 60), *empty; Image *images; static Mark was[14], ours[14]; int bad_old = 0, bad_new = 0, bad_width = 0; SIZE_T before, after;
    DXGI_SWAP_CHAIN_DESC d = { { 1280, 360, { 60, 1 }, DXGI_FORMAT_R8G8B8A8_UNORM }, { 1, 0 }, DXGI_USAGE_RENDER_TARGET_OUTPUT, 1, 0, TRUE }; IDXGISwapChain *chain; void *stock;
    setvbuf(stdout, 0, _IONBF, 0);
    if (sizeof(Image) != 104 || GetModuleHandleA(0) != (HMODULE)base) { puts("wrong stand-in"); return 1; }
    VirtualProtect(nt, 256, PAGE_READWRITE, &old); *(DWORD *)(nt + 8) = 0x6A7F341E; *(DWORD *)(nt + 80) = 0x0F7E6E00;
    if (!VirtualAlloc(base + 0x620000, 0xF1D0000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) { puts("no memory"); return 1; }
    *(DWORD *)(base + 0x633E48) = 0x3FE38E39; for (i = 0; i < 5; i++) memset(base + samples[i], 0x33, 16);
    for (i = 0; i < 6; i++) *(void **)(base + slots[i]) = (void *)GetProcAddress(bink, names[i]);
    strcpy((char *)base + 0x700101, "cg_fov"); strcpy((char *)base + 0x700201, "ui_cg_fov");
    own = d.OutputWindow = CreateWindowExA(WS_EX_NOACTIVATE, "STATIC", "test", WS_POPUP, 0, 0, 1280, 360, 0, 0, 0, 0); front = own;
    if (FAILED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &d, &chain, &device, 0, &context))) { puts("no device"); return 1; }
    blank = VirtualAlloc(0, 2073600, MEM_COMMIT, PAGE_READONLY); images = (Image *)((BYTE *)VirtualAlloc(0, 0x20000, MEM_COMMIT, PAGE_READWRITE) + 0x100);
    empty = VirtualAlloc(0, 1u << 30, MEM_COMMIT, PAGE_READWRITE); stock = *(void **)chain; kept = chain;
    mod = LoadLibraryA("hid.dll"); if (!mod) { puts("no mod"); return 1; }
    printf("  focus can be played: %d\n", swap_import(mod, "GetForegroundWindow", fake_front));
    before = ram(); began = GetTickCount(); used = spent(); frames(4000); after = ram();
    printf("  RAM %u MB, %u MB after the first search with 1024 MB nobody touched\n", (unsigned)before, (unsigned)after); ok(after < before + 200, "the search does not pull untouched memory into RAM");
    frames(8000); printf("  processor time in the first %lu ms: %lu ms\n", GetTickCount() - began, spent() - used);
    for (i = 0; i < 12; i++)
    {
        Image *at = images + i * 5; int how = i % 3; image(at, how); watch(at->view, was + i); frames(2600);
        if (width(at) != 3840) { bad_width++; printf("  picture %lu is %lu wide\n", i, width(at)); }
        watch(at->view, ours + i); frames(500); at->name = 0;
        { Image copy = *at; memset(at, 0, sizeof *at); ID3D11Texture2D_Release(copy.map); ID3D11ShaderResourceView_Release(copy.view); if (how == 1) ID3D11ShaderResourceView_Release(copy.other); }
        ID3D11DeviceContext_ClearState(context); ID3D11DeviceContext_Flush(context); frames(200); ID3D11DeviceContext_Flush(context);
        if (!was[i].gone) { bad_old++; printf("  way %d: old picture still alive after the level\n", how); }
        if (!ours[i].gone) { bad_new++; printf("  way %d: our picture still alive after the level\n", how); }
    }
    ok(!bad_width, "every level's picture is wider"); ok(!bad_old, "old pictures are freed"); ok(!bad_new, "our pictures are freed with the level");
    front = GetDesktopWindow(); frames(3000); front = 0; frames(600); front = own; frames(11500);
    ok(SUCCEEDED(IDXGISwapChain_ResizeBuffers(chain, 1, 1000, 300, DXGI_FORMAT_R8G8B8A8_UNORM, 0)), "resize works through the mod"); SetWindowPos(own, 0, 0, 0, 1000, 300, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); frames(1500);
    *(void **)chain = stock; frames(5500); ok(*(void **)chain != stock, "a new screen at the same address is watched again"); frames(1000);
    while (GetTickCount() - began < 125000) frames(1000);
    (void)empty; printf("failed %d\n", failed); return failed;
}
