#define COBJMACROS
#include <initguid.h>
#include <d3d11_1.h>

#define SLOTS 64
static void *table[1 + SLOTS];
static DWORD screen_slot, screen;
static volatile LONG sides;
static volatile LONG painted, paint_error;
typedef HRESULT (STDMETHODCALLTYPE *Present)(IDXGISwapChain *, UINT, UINT);
static Present real_present;

static HRESULT paint(IDXGISwapChain *chain)
{
    static const FLOAT black[4] = { 0, 0, 0, 1 };
    ID3D11Texture2D *picture = 0;
    ID3D11Device *device = 0;
    ID3D11DeviceContext *context = 0;
    ID3D11DeviceContext1 *painter = 0;
    ID3D11RenderTargetView *view = 0;
    HRESULT r = IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&picture);
    if (SUCCEEDED(r)) r = IDXGISwapChain_GetDevice(chain, &IID_ID3D11Device, (void **)&device);
    if (SUCCEEDED(r)) ID3D11Device_GetImmediateContext(device, &context);
    if (SUCCEEDED(r)) r = ID3D11DeviceContext_QueryInterface(context, &IID_ID3D11DeviceContext1, (void **)&painter);
    if (SUCCEEDED(r)) r = ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)picture, 0, &view);
    if (SUCCEEDED(r))
    {
        D3D11_TEXTURE2D_DESC d;
        LONG w, h, side;
        ID3D11Texture2D_GetDesc(picture, &d);
        w = d.Width; h = d.Height; side = (w - h * 16 / 9) / 2;
        if (side > 0)
        {
            D3D11_RECT area[2] = { { 0, 0, side, h }, { w - side, 0, w, h } };
            ID3D11DeviceContext1_ClearView(painter, (ID3D11View *)view, black, area, 2);
            painted++;
        }
    }
    if (view) ID3D11RenderTargetView_Release(view);
    if (painter) ID3D11DeviceContext1_Release(painter);
    if (context) ID3D11DeviceContext_Release(context);
    if (device) ID3D11Device_Release(device);
    if (picture) ID3D11Texture2D_Release(picture);
    return r;
}

static HRESULT STDMETHODCALLTYPE on_present(IDXGISwapChain *chain, UINT interval, UINT flags)
{
    if (sides && !(flags & DXGI_PRESENT_TEST))
    {
        HRESULT r = paint(chain);
        if (FAILED(r)) paint_error = r;
    }
    return real_present(chain, interval, flags);
}

static BYTE pages[0x20000];
static struct { DWORD from, to; } graphics[4];
static int graphics_count;

static BOOL read(DWORD at, void *to, DWORD bytes)
{
    SIZE_T done = 0;
    return ReadProcessMemory(GetCurrentProcess(), (void *)at, to, bytes, &done) && done == bytes;
}
static BOOL in_graphics(DWORD at)
{
    int i;
    for (i = 0; i < graphics_count; i++) if (at >= graphics[i].from && at < graphics[i].to) return TRUE;
    return FALSE;
}
static void map_memory(void)
{
    MEMORY_BASIC_INFORMATION m;
    DWORD at = 0x10000, base = 0, i;
    char path[MAX_PATH];
    graphics_count = 0;
    for (i = 0; i < sizeof pages; i++) ((volatile BYTE *)pages)[i] = 0;
    while (VirtualQuery((void *)at, &m, sizeof m) == sizeof m)
    {
        DWORD next = (DWORD)m.BaseAddress + m.RegionSize;
        if (m.State == MEM_COMMIT && m.Type == MEM_PRIVATE && m.Protect == PAGE_READWRITE)
            for (i = (DWORD)m.BaseAddress >> 12; i < next >> 12; i++) pages[i >> 3] |= 1 << (i & 7);
        if (m.Type == MEM_IMAGE && (DWORD)m.AllocationBase != base)
        {
            DWORD n;
            base = (DWORD)m.AllocationBase;
            n = GetModuleFileNameA((HMODULE)base, path, MAX_PATH);
            if (n > 9 && n < MAX_PATH && !lstrcmpiA(path + n - 9, "\\dxgi.dll") && graphics_count < 4)
            {
                IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
                graphics[graphics_count].from = base;
                graphics[graphics_count++].to = base + nt->OptionalHeader.SizeOfImage;
            }
        }
        if (next <= at) break;
        at = next;
    }
}
static BOOL is_screen(DWORD at)
{
    DWORD functions, f[18];
    IDXGISwapChain *chain = 0;
    BOOL same;
    int i;
    if (at & 3 || !(pages[at >> 15] >> (at >> 12 & 7) & 1)) return FALSE;
    if (!read(at, &functions, 4) || !in_graphics(functions) || !read(functions, f, sizeof f)) return FALSE;
    for (i = 0; i < 18; i++) if (!in_graphics(f[i])) return FALSE;
    if (FAILED(((IUnknown *)at)->lpVtbl->QueryInterface((IUnknown *)at, &IID_IDXGISwapChain, (void **)&chain)) || !chain) return FALSE;
    same = (DWORD)chain == at;
    IDXGISwapChain_Release(chain);
    return same;
}
static BOOL take_screen(DWORD slot, DWORD at)
{
    DWORD functions;
    if (!read(at, &functions, 4) || !read(functions - 4, table, sizeof table)) return FALSE;
    real_present = (Present)table[1 + 8];
    table[1 + 8] = (void *)on_present;
    screen_slot = slot; screen = at;
    InterlockedExchange((LONG *)at, (LONG)(table + 1));
    return TRUE;
}

static void watch_screen(void)
{
    static int searches;
    DWORD p, now = screen_slot ? *(volatile DWORD *)screen_slot : 0;
    if (screen_slot && (!now || now == screen)) return;
    if (searches >= 40) return;
    map_memory();
    if (screen_slot)
    {
        screen = now;
        if (is_screen(now) && take_screen(screen_slot, now)) say("The game made a new screen.");
        return;
    }
    for (p = DATA; p < DATA + DATA_SIZE - 4 && !screen; p += 4)
        if (*(volatile DWORD *)p >= 0x10000 && is_screen(*(volatile DWORD *)p)) take_screen(p, *(volatile DWORD *)p);
    if (screen) { begin(); add("Screen found, kept at 0x%08lX, Present at 0x%08lX. Sides can be painted black.", screen_slot, (DWORD)real_present); end(); }
    else if (++searches == 40) say("The screen was not found. There are no black sides.");
}
