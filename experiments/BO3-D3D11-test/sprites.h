// Flat fire, smoke, dust and sparks. The game's processor works out where each one lands on the screen, with its own view, and sends only the finished places in a buffer called spritePos.
// A calculation step on the graphics card then paints them, without any camera. So the corrected cameras do not reach them, and they move and grow with the old view.
// Before such a step runs, this makes a corrected copy of the places and lets the step read that. Nothing of the game's own buffers is changed.
//  - Each entry is 32 bytes: a, b, c, d, then x, y, depth and one number we leave alone. A pixel p is at (a p.x + b p.y + x, c p.x + d p.y + y) in the sprite, which reaches from 0 to 1.
//  - Our camera change moves a pixel k times as far from the middle m. So in the new view, pixel p shows what stood at m + (p - m) / k.
//  - The shader is known by the name of that buffer, which stands in the shader itself, not by a fixed number.
static const GUID sprite_id = { 0x5b1f7c52, 0x3a0e, 0x4d8e, { 0x9a, 0x11, 0x42, 0x4f, 0x33, 0x55, 0x57, 0x02 } };
static ID3D11Device *sprite_device; static ID3D11ComputeShader *sprite_cs; static ID3D11Buffer *sprite_k, *sprite_out; static ID3D11UnorderedAccessView *sprite_uav; static ID3D11ShaderResourceView *sprite_srv; static UINT sprite_size; static volatile LONG count_sprites;
// The place where a shader reads spritePos, or -1. Reads the list of names that Microsoft's compiler leaves in the shader.
static int sprite_slot(const BYTE *b, SIZE_T n) {
    UINT parts; if (n < 32 || memcmp(b, "DXBC", 4)) return -1; memcpy(&parts, b + 28, 4); if (parts > 32 || 32 + parts * 4 > n) return -1;
    for (UINT i = 0; i < parts; i++) { UINT at, size, count, list; memcpy(&at, b + 32 + i * 4, 4); if (at > n - 8 || memcmp(b + at, "RDEF", 4)) continue; memcpy(&size, b + at + 4, 4); const BYTE *r = b + at + 8; if (size < 16 || size > n - at - 8) return -1;
        memcpy(&count, r + 8, 4); memcpy(&list, r + 12, 4); if (count > 256 || list > size || count * 32 > size - list) return -1;
        for (UINT k = 0; k < count; k++) { UINT e[8]; memcpy(e, r + list + k * 32, 32); if (e[0] <= size - 10 && !memcmp(r + e[0], "spritePos", 10) && e[1] == 5 && e[5] < 128) return (int)e[5]; } } // 5: a structured buffer that is only read
    return -1; }
static void sprite_mark(ID3D11ComputeShader *s, const void *code, SIZE_T n) { int slot = s ? sprite_slot(code, n) : -1; if (slot >= 0) { ID3D11ComputeShader_SetPrivateData(s, &sprite_id, 4, &slot); say("A shader that paints sprites, reads their places at %d", slot); } }
static int sprite_ready(ID3D11Device *d, UINT bytes) {
    if (sprite_device != d) { sprite_device = d; sprite_cs = NULL; sprite_k = NULL; sprite_out = NULL; sprite_uav = NULL; sprite_srv = NULL; sprite_size = 0; making_own = 1; D3D11_BUFFER_DESC k = { 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
        if (FAILED(ID3D11Device_CreateComputeShader(d, sprite_code, sizeof sprite_code, NULL, &sprite_cs)) || FAILED(ID3D11Device_CreateBuffer(d, &k, NULL, &sprite_k))) { sprite_cs = NULL; say("Sprites cannot be corrected here"); } making_own = 0; }
    if (!sprite_cs) return 0; if (bytes <= sprite_size) return 1;
    if (sprite_srv) ID3D11ShaderResourceView_Release(sprite_srv); if (sprite_uav) ID3D11UnorderedAccessView_Release(sprite_uav); if (sprite_out) ID3D11Buffer_Release(sprite_out); sprite_srv = NULL; sprite_uav = NULL; sprite_out = NULL; sprite_size = 0;
    D3D11_BUFFER_DESC o = { bytes, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, 32 };
    if (FAILED(ID3D11Device_CreateBuffer(d, &o, NULL, &sprite_out)) || FAILED(ID3D11Device_CreateUnorderedAccessView(d, (ID3D11Resource *)sprite_out, NULL, &sprite_uav)) || FAILED(ID3D11Device_CreateShaderResourceView(d, (ID3D11Resource *)sprite_out, NULL, &sprite_srv))) { sprite_cs = NULL; say("Sprites cannot be corrected here"); return 0; }
    sprite_size = bytes; return 1; }
// Before a calculation step. Returns the place where the corrected copy was put, and what was there before, or -1 when this step is not for us.
static int sprites_before(ID3D11DeviceContext *c, ID3D11ShaderResourceView **was) {
    *was = NULL; if (!fix || !seen_shape || boxed || (fabs(turn_x - 1) < 1e-4 && fabs(turn_y - 1) < 1e-4)) return -1;
    ID3D11ComputeShader *cs = NULL; int slot = -1; UINT n = 4; ID3D11DeviceContext_CSGetShader(c, &cs, NULL, NULL); if (!cs) return -1; if (FAILED(ID3D11ComputeShader_GetPrivateData(cs, &sprite_id, &n, &slot)) || n != 4) slot = -1; if (slot < 0) { ID3D11ComputeShader_Release(cs); return -1; }
    ID3D11ShaderResourceView *in = NULL, *t = NULL; ID3D11Resource *q = NULL; ID3D11Buffer *b = NULL; ID3D11Device *d = NULL; D3D11_BUFFER_DESC e = {0}; int good = 0; ID3D11DeviceContext_CSGetShaderResources(c, slot, 1, &in);
    if (in) { ID3D11ShaderResourceView_GetResource(in, &q); if (q && SUCCEEDED(ID3D11Resource_QueryInterface(q, &IID_ID3D11Buffer, (void **)&b))) { ID3D11Buffer_GetDesc(b, &e); ID3D11Buffer_GetDevice(b, &d); good = e.StructureByteStride == 32 && (e.MiscFlags & D3D11_RESOURCE_MISC_BUFFER_STRUCTURED) && e.ByteWidth <= 1u << 22; } }
    EnterCriticalSection(&lock);
    if (good && sprite_ready(d, e.ByteWidth)) {
        float k[4] = { (float)(1 / turn_x), (float)(1 / turn_y), 0, 0 }; ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)sprite_k, 0, NULL, k, 0, 0);
        ID3D11UnorderedAccessView *u = NULL; ID3D11Buffer *kb = NULL; UINT keep = ~0u, first = 0, count = 0; ID3D11DeviceContext1 *c1 = NULL; ID3D11DeviceContext_QueryInterface(c, &IID_ID3D11DeviceContext1, (void **)&c1);
        ID3D11DeviceContext_CSGetUnorderedAccessViews(c, 0, 1, &u); ID3D11DeviceContext_CSGetShaderResources(c, 127, 1, &t); if (c1) ID3D11DeviceContext1_CSGetConstantBuffers1(c1, 13, 1, &kb, &first, &count); else ID3D11DeviceContext_CSGetConstantBuffers(c, 13, 1, &kb);
        ID3D11DeviceContext_CSSetShader(c, sprite_cs, NULL, 0); ID3D11DeviceContext_CSSetUnorderedAccessViews(c, 0, 1, &sprite_uav, &keep); ID3D11DeviceContext_CSSetShaderResources(c, 127, 1, &in); ID3D11DeviceContext_CSSetConstantBuffers(c, 13, 1, &sprite_k);
        OLD(Dispatch, c)(c, (e.ByteWidth / 32 + 63) / 64, 1, 1);
        ID3D11DeviceContext_CSSetUnorderedAccessViews(c, 0, 1, &u, &keep); ID3D11DeviceContext_CSSetShaderResources(c, 127, 1, &t); if (c1 && kb && count) ID3D11DeviceContext1_CSSetConstantBuffers1(c1, 13, 1, &kb, &first, &count); else ID3D11DeviceContext_CSSetConstantBuffers(c, 13, 1, &kb);
        ID3D11DeviceContext_CSSetShader(c, cs, NULL, 0); ID3D11DeviceContext_CSSetShaderResources(c, slot, 1, &sprite_srv); *was = in; in = NULL; if (!count_sprites) say("Sprites are moved into the corrected view"); InterlockedIncrement(&count_sprites);
        if (u) ID3D11UnorderedAccessView_Release(u); if (t) ID3D11ShaderResourceView_Release(t); if (kb) ID3D11Buffer_Release(kb); if (c1) ID3D11DeviceContext1_Release(c1);
    } else slot = -1;
    LeaveCriticalSection(&lock); if (in) ID3D11ShaderResourceView_Release(in); if (d) ID3D11Device_Release(d); if (b) ID3D11Buffer_Release(b); if (q) ID3D11Resource_Release(q); ID3D11ComputeShader_Release(cs); return slot; }
static void sprites_after(ID3D11DeviceContext *c, int slot, ID3D11ShaderResourceView *was) { if (slot >= 0) { ID3D11DeviceContext_CSSetShaderResources(c, slot, 1, &was); if (was) ID3D11ShaderResourceView_Release(was); } }
