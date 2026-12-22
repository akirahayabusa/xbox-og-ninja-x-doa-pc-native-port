// Dead or Alive 3's D3D library is of the first XDK (D3D8 1.0.3925), the others here are 5849's. The GPU and what the
// library hands it are the same; what differs is how states are numbered and the shape of some calls:
//
// - Render states: 82 "simple" ones (0-81, the pixel shader's and those that are one NV2A method) are numbered the same.
//   Later XDKs put 10 more after them and 10 more before PSTEXTUREMODES, and replaced MULTISAMPLETYPE by two others:
//   FOGENABLE is 82 here and 92 there, PSTEXTUREMODES 116 and 136. From the addresses XbSymbolDatabase finds for 20 of
//   them (docs/04 of the DOA port project) and the library's SetRenderStateNotInline (0x1B23E0: limits 0x52 and 0x74).
// - Texture stage states: the first 22 are in another order (COLOROP first, then the address modes and filters); 22 and
//   up the same (SetTextureStageStateNotInline, 0x1B2AF0: limit 0x16). The game's own calls agree with the order: the
//   values it passes are operations, address modes and filters where the table says so.
// - Four texture operations: 13 to 16 are BLENDTEXTUREALPHA, BLENDFACTORALPHA, BLENDTEXTUREALPHAPM, BLENDCURRENTALPHA, as in
//   Windows' Direct3D 8 (the library's switch, 0x1BCC57: they blend by the alpha of argument 2 TEXTURE, 3 TFACTOR, .., 1
//   CURRENT); later CURRENT comes first (0x352B17 in DOA2.xbe).
// - Functions that return an object return a result and take a pointer to fill; SetVertexShaderConstant takes the register
//   as D3D8 numbers it (-96..95); Present instead of Swap; deferred states are set by functions, not inline.
//
// The loader works on tables in 5849's order, its own memory here. The program writes only simple states into the library's
// table itself (inline, before or after it calls SetRenderState_Simple), so those are copied in before anything is drawn;
// it reads the others (to save and restore them), so what the functions set is also written to its table.
//
// Its European and Japanese discs (2002-02) are built again with D3D8 1.0.4134, between the two (docs/04 of the DOA port
// project; the addresses below are the European disc's, the Japanese one has the same library 0x940 further back):
// - Render states: still 82 simple ones, then 35 deferred (SWAPFILTER after PATCHSEGMENTS: SetRenderStateNotInline 0x1DE820,
//   limits 0x52 and 0x75), PSTEXTUREMODES at 117 and MULTISAMPLEMODE / MULTISAMPLERENDERTARGETMODE as later, SAMPLEALPHA
//   not yet: 146 in all (D3D_RecordStateBlock 0x1E9BBA: 0x92). XbSymbolDatabase's 22 state addresses agree.
// - Texture stage states and operations as 5849's (SetTextureStageStateNotInline 0x1DF130: COLOROP is 12; the combiner's
//   switch 0x1E9687 has DOA2's cases).
// - The program writes deferred render and texture states into the library's tables itself, as later programs do, so
//   those are copied in too; the calls that return objects are shaped as 3925's; Swap, not Present; the index data is
//   three dwords before the texture states (SetIndices 0x1DE1C0); DirectSound's mix bins are structures (their bit mask
//   is DSOUND 3936's: a matter of the DSOUND build, audio/dsound.cpp, not of this layer).
//
// Moved from the DOA port (doa-v1.1.0-final: d3d/d3d_oldxdk.cpp) as it was; the shared code calls it through XdkHooks
// (xdk/xdk.h), its replacements are registered as "oldxdk.<name>" while it is installed.
#include "xdk/xdk.h"

#include "d3d/device.h"
#include "d3d/dispatch.h"
#include "d3d/hle_api.h"
#include "d3d/state.h"
#include "d3d/xd3d.h"

#include <cstring>
#include <vector>

namespace xd3d {

namespace {

// The library's own state tables in the program, in the old order
uint32_t *g_old_render_state, *g_old_texture_state;

constexpr uint32_t NONE = ~0u, OLD_SIMPLE = 82;

// What differs between the two old builds (the comment above)
struct OldXdk {
    uint32_t build;          // D3D8's
    uint32_t complex;        // PSTEXTUREMODES: the first state set through a function of its own
    uint32_t ms_end;         // the end of the states numbered from PSTEXTUREMODES as later (.. MULTISAMPLEMASK / RENDERTARGETMODE)
    bool ms_type;            // MULTISAMPLETYPE at ms_end (3925), replaced later by the two after MULTISAMPLEMASK
    uint32_t max;            // render states in all
    bool old_textures;       // texture stage states and operations numbered the old way
    bool inline_deferred;    // the program writes deferred render and texture states into the tables itself
    int index_data;          // D3D__IndexData: dwords before the texture states
    uint32_t sb_flags, sb_size; // the state block flags (D3D_ClearStateBlockFlags): bytes after the render states, and size
    uint32_t dev_textures;   // the device's texture slots (SetTexture 0x1B1CC0 / 0x1DDFB0), its palettes' 0x10 after (0x1B1E20 / 0x1DE130)
    bool hold_parent;        // binding a surface holds its parent (0x1B4960; 4134 adds to the resource only: 0x1DE047)
};
const OldXdk k3925 = {3925, 116, 134, true, 144, true, false, -1, 0x3028, 516, 0xBA0, true};
const OldXdk k4134 = {4134, 117, 137, false, 146, false, true, -3, 0x2F28, 520, 0xA78, false}; // Europe and Japan alike
const OldXdk *g_x = &k3925;

uint32_t g_rs[XRS_MAX], g_ts[4 * 32]; // 5849's order

uint32_t rs_new(uint32_t old)
{
    if (old < OLD_SIMPLE) return old;
    if (old < g_x->complex) return old - OLD_SIMPLE + XRS_FOGENABLE;             // .. PATCHSEGMENTS (4134: SWAPFILTER)
    if (old < g_x->ms_end) return old - g_x->complex + XRS_PSTEXTUREMODES;       // .. MULTISAMPLEMASK (4134: RENDERTARGETMODE)
    if (g_x->ms_type && old == g_x->ms_end) return NONE;                          // MULTISAMPLETYPE
    const uint32_t shadow = g_x->ms_end + (g_x->ms_type ? 1 : 0);
    if (old < shadow + 2) return old - shadow + XRS_SHADOWFUNC;                   // SHADOWFUNC, LINEWIDTH
    if (old < g_x->max) return old - (shadow + 2) + XRS_DXT1NOISEENABLE;          // .. DONOTCULLUNCOMPRESSED
    return NONE;
}

uint32_t rs_old(uint32_t state) // by 5849's number
{
    static uint32_t map[XRS_MAX];
    static const OldXdk *made;
    if (made != g_x) {
        for (uint32_t &m : map) m = NONE;
        for (uint32_t i = 0; i < g_x->max; i++)
            if (rs_new(i) != NONE) map[rs_new(i)] = i;
        made = g_x;
    }
    return state < XRS_MAX ? map[state] : NONE;
}

// 3925: COLOROP, COLORARG0-2, ALPHAOP, ALPHAARG0-2, RESULTARG, TEXTURETRANSFORMFLAGS, ADDRESSU-W, MAG/MIN/MIPFILTER,
// MIPMAPLODBIAS, MAXMIPLEVEL, MAXANISOTROPY, COLORKEYOP, COLORSIGN, ALPHAKILL
uint32_t ts_new(uint32_t old) { return !g_x->old_textures ? old : old < 10 ? old + 12 : old < 22 ? old - 10 : old; }
uint32_t op_new(uint32_t op) { return !g_x->old_textures ? op : op >= 13 && op <= 15 ? op + 1 : op == 16 ? 13 : op; }
uint32_t op_old(uint32_t op) { return !g_x->old_textures ? op : op >= 14 && op <= 16 ? op - 1 : op == 13 ? 16 : op; }
bool is_op(uint32_t old_type) { return g_x->old_textures ? old_type == 0 || old_type == 4 : old_type == 12 || old_type == 16; }
uint32_t ts_old(uint32_t type) { return !g_x->old_textures ? type : type < 12 ? type + 10 : type < 22 ? type - 12 : type; }

void sync_in()
{
    memcpy(g_rs, g_old_render_state, OLD_SIMPLE * 4);
    if (!g_x->inline_deferred) return;
    for (uint32_t i = OLD_SIMPLE; i < g_x->complex; i++) g_rs[rs_new(i)] = g_old_render_state[i];
    memcpy(g_ts, g_old_texture_state, sizeof g_ts); // 5849's order there too
}

void stored(uint32_t state)
{
    const uint32_t old = rs_old(state);
    if (old != NONE) g_old_render_state[old] = g_rs[state];
}

void stored_texture(uint32_t stage, uint32_t type)
{
    if (stage >= 4 || type >= 32) return;
    const uint32_t old = ts_old(type), v = g_ts[stage * 32 + type];
    g_old_texture_state[stage * 32 + old] = is_op(old) ? op_old(v) : v;
}

void sync_out()
{
    for (uint32_t i = 0; i < XRS_MAX; i++) stored(i);
    for (uint32_t s = 0; s < 4; s++)
        for (uint32_t t = 0; t < 32; t++) stored_texture(s, t);
}

} // namespace

namespace {
namespace oldxdk {

// ---- states ----

void __stdcall SetRenderState_Deferred(uint32_t State, uint32_t Value)
{
    const uint32_t s = rs_new(State);
    if (s == NONE) {
        KNOTE_ONCE("SetRenderState_Deferred: state %u is not known", State);
        return;
    }
    D3DDevice_SetRenderStateNotInline(s, Value);
}

void __stdcall SetTextureState_Deferred(uint32_t Stage, uint32_t Type, uint32_t Value)
{
    D3DDevice_SetTextureStageStateNotInline(Stage, ts_new(Type), is_op(Type) ? op_new(Value) : Value);
}

// D3DRS_MULTISAMPLETYPE: the library sets the render target again with the buffers of that type (0x1B2330)
void __stdcall SetRenderState_MultiSampleType(uint32_t Value)
{
    DTRACE("0x%x", Value);
    if (g_old_render_state[g_x->ms_end] != Value) logf("[d3d] D3DRS_MULTISAMPLETYPE = 0x%x: only stored", Value);
    g_old_render_state[g_x->ms_end] = Value;
}

void __stdcall SetVertexShaderConstant(int Register, const float *pConstantData, uint32_t ConstantCount)
{
    D3DDevice_SetVertexShaderConstantNotInlineFast(Register + 96, pConstantData, ConstantCount * 4);
}

// ---- resources ----

HRESULT __stdcall CreateTexture(uint32_t Width, uint32_t Height, uint32_t Levels, uint32_t Usage, uint32_t Format, uint32_t Pool,
                                Resource **ppTexture)
{
    *ppTexture = D3DDevice_CreateTexture2(Width, Height, 1, Levels, Usage, Format, 3); // D3DRTYPE_TEXTURE
    return *ppTexture ? D3D_OK : E_OUTOFMEMORY;
}

HRESULT __stdcall CreateVolumeTexture(uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t Levels, uint32_t Usage,
                                      uint32_t Format, uint32_t Pool, Resource **ppVolumeTexture)
{
    *ppVolumeTexture = D3DDevice_CreateTexture2(Width, Height, Depth, Levels, Usage, Format, 4); // D3DRTYPE_VOLUMETEXTURE
    return *ppVolumeTexture ? D3D_OK : E_OUTOFMEMORY;
}

HRESULT __stdcall VertexBuffer_Lock(Resource *pThis, uint32_t OffsetToLock, uint32_t SizeToLock, uint8_t **ppbData, uint32_t Flags)
{
    DTRACE("%p, 0x%x, 0x%x, %p, 0x%x", pThis, OffsetToLock, SizeToLock, ppbData, Flags);
    *ppbData = (uint8_t *)phys_to_virt(pThis->Data) + OffsetToLock;
    return D3D_OK;
}

HRESULT __stdcall Texture_GetSurfaceLevel(PixelContainer *pThis, uint32_t Level, Surface **ppSurfaceLevel)
{
    *ppSurfaceLevel = D3DTexture_GetSurfaceLevel2(pThis, Level);
    return D3D_OK;
}

struct LockedBox { // D3DLOCKED_BOX
    int RowPitch, SlicePitch;
    void *pBits;
};

struct VolumeDesc { // D3DVOLUME_DESC
    uint32_t Format, Type, Usage, Size, Width, Height, Depth;
};

// 0x1BA150; Depth halves with the levels as the sides do. The stage code that asks (0x1269C0) does not look at the answer.
HRESULT __stdcall VolumeTexture_GetLevelDesc(PixelContainer *pThis, uint32_t Level, VolumeDesc *pDesc)
{
    DTRACE("%p, %u, %p", pThis, Level, pDesc);
    uint32_t w, h, d, levels, pitch;
    pixel_container_dims(pThis, &w, &h, &d, &levels);
    texture_level_offset(pThis, 0, Level, &pitch, &w, &h);
    d = d >> Level ? d >> Level : 1;
    const uint32_t fmt = (pThis->Format >> FMT_FORMAT_SHIFT) & 0xFF;
    const uint32_t rows = format_info(fmt).compressed ? (h + 3) / 4 : h;
    *pDesc = {fmt, 4 /* D3DRTYPE_VOLUMETEXTURE */, 0, pitch * rows * d, w, h, d};
    return D3D_OK;
}

HRESULT __stdcall VolumeTexture_LockBox(PixelContainer *pThis, uint32_t Level, LockedBox *pLockedVolume, const void *pBox, uint32_t Flags)
{
    DTRACE("%p, %u, %p, %p, 0x%x", pThis, Level, pLockedVolume, pBox, Flags);
    uint32_t pitch, w, h;
    const uint32_t off = texture_level_offset(pThis, 0, Level, &pitch, &w, &h);
    if (pBox) KNOTE_ONCE("D3DVolumeTexture_LockBox: a box is given, the whole level is locked");
    pLockedVolume->RowPitch = (int)pitch;
    pLockedVolume->SlicePitch = (int)(pitch * h);
    pLockedVolume->pBits = (uint8_t *)phys_to_virt(pThis->Data) + off;
    texture_mark_dirty(pThis);
    return D3D_OK;
}

// The indices' address is D3D__IndexData, just before the texture states (3925: the dword before; 4134: three before):
// inline DrawIndexedPrimitive adds the start index to it. The base vertex goes where later libraries keep it, for DrawIndexedVertices.
Resource *g_indices;
HRESULT __stdcall SetIndices(Resource *pIndexData, uint32_t BaseVertexIndex)
{
    DTRACE("%p, %u", pIndexData, BaseVertexIndex);
    device_hold(pIndexData); // as SetIndices 0x1B1EA0 / 0x1DE1C0 count them (d3d/resources.cpp)
    device_let_go(g_indices);
    g_indices = pIndexData;
    g_old_texture_state[g_x->index_data] = pIndexData ? pIndexData->Data : 0;
    *(uint32_t *)(g_dev + DEV_BASEVERTEX) = BaseVertexIndex;
    return D3D_OK;
}

// ---- device ----

HRESULT __stdcall GetBackBuffer(int32_t BackBuffer, uint32_t Type, Surface **ppBackBuffer)
{
    *ppBackBuffer = D3DDevice_GetBackBuffer2(BackBuffer);
    return D3D_OK;
}

HRESULT __stdcall GetRenderTarget(Surface **ppRenderTarget)
{
    *ppRenderTarget = D3DDevice_GetRenderTarget2();
    return D3D_OK;
}

HRESULT __stdcall GetDepthStencilSurface(Surface **ppZStencilSurface)
{
    *ppZStencilSurface = D3DDevice_GetDepthStencilSurface2();
    return *ppZStencilSurface ? D3D_OK : (HRESULT)0x88760866; // D3DERR_NOTFOUND, as the library
}

HRESULT __stdcall Present(const void *pSourceRect, const void *pDestRect, void *pUnused3, void *pUnused4)
{
    if (pSourceRect || pDestRect) KNOTE_ONCE("Present with rectangles: the whole picture is shown");
    D3DDevice_Swap(0);
    return D3D_OK;
}

// ---- state blocks (D3DX's sprites: the menus) ----
// Between BeginStateBlock and EndStateBlock states are set as always, and the inline part of each setter marks the state in a
// table of flags (3925: 0x1C33A8, 516 bytes: D3D_ClearStateBlockFlags 0x1BE5C0; 4134: 0x1EE7D8, 520: 0x1E9B70, the Japanese
// disc's 0x1EDE98: the same distance after the render states in each build of a library); EndStateBlock
// keeps the values of the marked ones (D3D_RecordStateBlock 0x1BE60A / 0x1E9BBA), CaptureStateBlock their values now,
// ApplyStateBlock sets them. One flag per render state, then one per texture state (stage-minor).
constexpr uint32_t FLAG_PS = 4, FLAG_VS = 5, FLAG_INDICES = 6, FLAG_STREAMS = 7, FLAG_PSC = 23, FLAG_VSC = 39, FLAG_RS = 231;
uint32_t flag_ts() { return FLAG_RS + g_x->max; }
uint8_t *sb_flags() { return (uint8_t *)g_old_render_state + g_x->sb_flags; } // the same place after them in each build
uint32_t flag_rest() { return flag_ts() + 128; }

struct StateBlock {
    struct Item {
        uint16_t flag;
        uint32_t v[2];
    };
    std::vector<Item> items;
};

void capture(StateBlock &b)
{
    sync_in();
    for (StateBlock::Item &i : b.items) {
        const uint32_t f = i.flag;
        if (f < FLAG_PS) i.v[0] = (uint32_t)(uintptr_t)g_st.textures[f];
        else if (f == FLAG_PS) i.v[0] = g_st.pixel_shader;
        else if (f == FLAG_VS) i.v[0] = g_st.vertex_shader;
        else if (f == FLAG_INDICES) i.v[0] = (uint32_t)(uintptr_t)g_indices, i.v[1] = *(uint32_t *)(g_dev + DEV_BASEVERTEX);
        else if (f < FLAG_PSC) i.v[0] = (uint32_t)(uintptr_t)g_st.streams[f - FLAG_STREAMS].vb, i.v[1] = g_st.streams[f - FLAG_STREAMS].stride;
        else if (f >= FLAG_RS && f < flag_ts()) i.v[0] = g_old_render_state[f - FLAG_RS];
        else if (f >= flag_ts() && f < flag_rest()) i.v[0] = g_old_texture_state[(f - flag_ts()) % 4 * 32 + (f - flag_ts()) / 4];
    }
}

HRESULT __stdcall BeginStateBlock()
{
    DTRACE("");
    memset(sb_flags(), 0, g_x->sb_size);
    return D3D_OK;
}

HRESULT __stdcall EndStateBlock(StateBlock **pToken)
{
    auto *b = new StateBlock();
    const uint8_t *flags = sb_flags();
    for (uint32_t f = 0; f < g_x->sb_size; f++) {
        if (!flags[f]) continue;
        if ((f >= FLAG_PSC && f < FLAG_RS) || f >= flag_rest()) {
            KNOTE_ONCE("EndStateBlock: flag %u (a shader constant, transform, viewport, material) is not kept", f);
            continue;
        }
        b->items.push_back({(uint16_t)f, {0, 0}});
    }
    capture(*b);
    *pToken = b;
    DTRACE("%p) -> %p, %zu states (", pToken, b, b->items.size()); // (Dead or Alive 3 makes about 120 a second)
    return D3D_OK;
}

HRESULT __stdcall CaptureStateBlock(StateBlock *Token)
{
    DTRACE("%p", Token);
    capture(*Token);
    return D3D_OK;
}

HRESULT __stdcall ApplyStateBlock(StateBlock *Token)
{
    DTRACE("%p", Token);
    for (const StateBlock::Item &i : Token->items) {
        const uint32_t f = i.flag;
        if (f < FLAG_PS) D3DDevice_SetTexture(f, (Resource *)(uintptr_t)i.v[0]);
        else if (f == FLAG_PS) D3DDevice_SetPixelShader(i.v[0]);
        else if (f == FLAG_VS) D3DDevice_SetVertexShader(i.v[0]);
        else if (f == FLAG_INDICES) SetIndices((Resource *)(uintptr_t)i.v[0], i.v[1]);
        else if (f < FLAG_PSC) D3DDevice_SetStreamSource(f - FLAG_STREAMS, (VertexBuffer *)(uintptr_t)i.v[0], i.v[1]);
        else if (f >= FLAG_RS && f < flag_ts()) SetRenderState_Deferred(f - FLAG_RS, i.v[0]);
        else if (f >= flag_ts() && f < flag_rest()) SetTextureState_Deferred((f - flag_ts()) % 4, (f - flag_ts()) / 4, i.v[0]);
    }
    return D3D_OK;
}

HRESULT __stdcall DeleteStateBlock(StateBlock *Token)
{
    DTRACE("%p", Token);
    delete Token;
    return D3D_OK;
}

} // namespace oldxdk

#define OLDXDK(fn) {"oldxdk." #fn, (void *)&oldxdk::fn}
const HleImpl kImpls[] = {
    OLDXDK(SetRenderState_Deferred), OLDXDK(SetTextureState_Deferred), OLDXDK(SetRenderState_MultiSampleType),
    OLDXDK(SetVertexShaderConstant), OLDXDK(CreateTexture), OLDXDK(CreateVolumeTexture), OLDXDK(VertexBuffer_Lock),
    OLDXDK(Texture_GetSurfaceLevel), OLDXDK(VolumeTexture_GetLevelDesc), OLDXDK(VolumeTexture_LockBox), OLDXDK(SetIndices),
    OLDXDK(GetBackBuffer), OLDXDK(GetRenderTarget), OLDXDK(GetDepthStencilSurface), OLDXDK(Present), OLDXDK(BeginStateBlock),
    OLDXDK(EndStateBlock), OLDXDK(CaptureStateBlock), OLDXDK(ApplyStateBlock), OLDXDK(DeleteStateBlock),
};
#undef OLDXDK

} // namespace

void oldxdk_install(uint32_t d3d8_build)
{
    g_x = d3d8_build >= 4134 ? &k4134 : &k3925;
    g_old_render_state = (uint32_t *)(uintptr_t)g_layout.render_state;
    g_old_texture_state = (uint32_t *)(uintptr_t)g_layout.texture_state;
    g_layout.render_state = (uint32_t)(uintptr_t)g_rs;
    g_layout.texture_state = (uint32_t)(uintptr_t)g_ts;
    // the program writes the simple states (and from 4134 the deferred ones) into its own tables: copied in before use
    g_xdk = {sync_in, sync_out, stored, stored_texture};
    g_xdk.dev_textures = g_x->dev_textures;
    g_xdk.hold_parent = g_x->hold_parent;
    hle_register_impls(kImpls, sizeof kImpls / sizeof kImpls[0]);
    logf("hooks: D3D8 %u (XDK %u's numbering): render and texture states are translated (the program's tables at %p and %p)",
         d3d8_build, g_x->build, g_old_render_state, g_old_texture_state);
}

} // namespace xd3d
