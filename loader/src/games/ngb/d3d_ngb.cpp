// D3D entry points Ninja Gaiden Black x2.1 calls that BLACK's tables do not cover (docs/02 §2, §9; docs/04).
// The library is the same D3D8LTCG 5849 build, so most of these are thin adapters onto the HLE in d3d/*.cpp:
// LTCG kept the per-state setters as functions here (BLACK inlined them), and a few functions have a different
// register convention. New behaviour (gamma ramp, vertical blank wait, pixel shader creation, vertex shader
// slots) is kept minimal and logged on first use.
#include "common.h"
#include "d3d/device.h"
#include "d3d/perfhud.h"
#include "d3d/dispatch.h"
#include "d3d/hle_api.h"
#include "d3d/nv2a_psh.h"
#include "d3d/pushbuf.h"
#include "d3d/state.h"
#include "d3d/xd3d.h"
#include "kernel/kexports.h"
#include "net/online.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace xdsound {
void use_full_hrtf(); // audio/dsound.cpp
}

namespace xd3d {

namespace ngb {

// ---- render states the game sets through the library's per-state functions ----

#define RS_SETTER(fn, state)                                 \
    void __stdcall fn(uint32_t Value)                        \
    {                                                        \
        D3DDevice_SetRenderStateNotInline(state, Value);     \
    }
RS_SETTER(SetRenderState_EdgeAntiAlias, XRS_EDGEANTIALIAS)
RS_SETTER(SetRenderState_ShadowFunc, XRS_SHADOWFUNC)
RS_SETTER(SetRenderState_FogColor, XRS_FOGCOLOR)
RS_SETTER(SetRenderState_CullMode, XRS_CULLMODE)
RS_SETTER(SetRenderState_FrontFace, XRS_FRONTFACE)
RS_SETTER(SetRenderState_ZEnable, XRS_ZENABLE)
RS_SETTER(SetRenderState_LineWidth, XRS_LINEWIDTH)
RS_SETTER(SetRenderState_Dxt1NoiseEnable, XRS_DXT1NOISEENABLE)
RS_SETTER(SetRenderState_YuvEnable, XRS_YUVENABLE)
RS_SETTER(SetRenderState_OcclusionCullEnable, XRS_OCCLUSIONCULLENABLE)
RS_SETTER(SetRenderState_StencilCullEnable, XRS_STENCILCULLENABLE)
RS_SETTER(SetRenderState_RopZCmpAlwaysRead, XRS_ROPZCMPALWAYSREAD)
RS_SETTER(SetRenderState_RopZRead, XRS_ROPZREAD)
RS_SETTER(SetRenderState_DoNotCullUncompressed, XRS_DONOTCULLUNCOMPRESSED)
// D3DRS_ZBIAS as the library does it (D3DDevice_SetRenderState_ZBias, 0x3C5920): z becomes an NV2A polygon offset,
// slope scale -z * 0.25 (constant at 0x4149C0) and -z depth units, with the point / wireframe / solid offset
// enables set to z != 0; ZBIAS itself is only stored. The draw-time depth bias reads the polygon offset states.
void __stdcall SetRenderState_ZBias(uint32_t Value)
{
    float f = -(float)Value, slope = f * 0.25f;
    uint32_t on = Value != 0, fs, fo;
    memcpy(&fs, &slope, 4);
    memcpy(&fo, &f, 4);
    D3DDevice_SetRenderStateNotInline(XRS_POLYGONOFFSETZSLOPESCALE, fs);
    D3DDevice_SetRenderStateNotInline(XRS_POLYGONOFFSETZOFFSET, fo);
    D3DDevice_SetRenderStateNotInline(XRS_POINTOFFSETENABLE, on);
    D3DDevice_SetRenderStateNotInline(XRS_WIREFRAMEOFFSETENABLE, on);
    D3DDevice_SetRenderStateNotInline(XRS_SOLIDOFFSETENABLE, on);
    D3DDevice_SetRenderStateNotInline(XRS_ZBIAS, Value);
}
RS_SETTER(SetRenderState_MultiSampleMode, XRS_MULTISAMPLEMODE)
RS_SETTER(SetRenderState_MultiSampleRenderTargetMode, XRS_MULTISAMPLERENDERTARGETMODE)
RS_SETTER(SetRenderState_MultiSampleAntiAlias, XRS_MULTISAMPLEANTIALIAS)
RS_SETTER(SetRenderState_MultiSampleMask, XRS_MULTISAMPLEMASK)
RS_SETTER(SetRenderState_SampleAlpha, XRS_SAMPLEALPHA)
RS_SETTER(SetRenderState_LogicOp, XRS_LOGICOP)
RS_SETTER(SetRenderState_FillMode, XRS_FILLMODE)
RS_SETTER(SetRenderState_BackFillMode, XRS_BACKFILLMODE)
RS_SETTER(SetRenderState_TwoSidedLighting, XRS_TWOSIDEDLIGHTING)
RS_SETTER(SetRenderState_VertexBlend, XRS_VERTEXBLEND)
RS_SETTER(SetRenderState_PSTextureModes, XRS_PSTEXTUREMODES)

// ---- texture stage states (XDK 5849 D3DTSS_: 22-27 bump env, 28 TEXCOORDINDEX, 29 BORDERCOLOR, 30 COLORKEYCOLOR) ----

void __stdcall SetTextureState_TexCoordIndex(uint32_t Stage, uint32_t Value) { D3DDevice_SetTextureStageStateNotInline(Stage, 28, Value); }
void __stdcall SetTextureState_BumpEnv(uint32_t Stage, uint32_t Type, uint32_t Value) { D3DDevice_SetTextureStageStateNotInline(Stage, Type, Value); }
void __stdcall SetTextureState_BorderColor(uint32_t Stage, uint32_t Value) { D3DDevice_SetTextureStageStateNotInline(Stage, 29, Value); }
void __stdcall SetTextureState_ColorKeyColor(uint32_t Stage, uint32_t Value) { D3DDevice_SetTextureStageStateNotInline(Stage, 30, Value); }

// ---- device ----

// LTCG dropped Adapter, DeviceType and hFocusWindow: eax = BehaviorFlags, stack = pPresentationParameters, ecx = ppDevice.
HRESULT __stdcall CreateDevice(uint32_t BehaviorFlags, PresentParameters *pp, uint8_t **ppDevice)
{
    return Direct3D_CreateDevice(0, 0, 0, BehaviorFlags, pp, ppDevice);
}

// D3DDevice_Reset_0__LTCG_ebx1 (0x3C69D0, 170 bytes), against the plain library's D3DDevice_Reset (Dead or Alive 2
// Ultimate 0x344720, whose replacement in d3d/device.cpp this calls; docs/41 §5, difference by difference):
// - ebx = pPresentationParameters and a plain ret (DOA2: [esp+4], ret 4): the table row's "ebx".
// - on entry it waits with D3D_BlockOnTime([device+0x2C], 2) and spins until the flip slot
//   [device+0x1C28+(0x5D+3*([device+0x1DE4]&1))*4] is clear (DOA2: D3D_KickOffAndWaitForIdle, then CMiniport_IsFlipPending
//   in a loop): both wait for the GPU to finish the frame queued before; the replacement's pb_flush.
// - CDevice_FreeFrameBuffers_4 / CDevice_InitializeFrameBuffers_4__LTCG_edi1 (0x3CDE80 / 0x3CE090), the failure path
//   freeing again and returning the error, as DOA2's. InitializeFrameBuffers stores pp+0x30, the presentation interval, in
//   the library's render state (0x3CE0C5 -> 0x3D85D4; DOA2 0x34BEBA -> 0x35545C): the replacement's XRS_PRESENTATIONINTERVAL.
// - the pitch (0x3C68F0 = DOA2 0x344630, instruction for instruction) and the display mode (0x3D0571): x2.1 passes it six
//   arguments, without pp+0x30 (DOA2's 0x34D58D takes seven and never reads that one); the host's mode does not change.
// - then SetRenderTarget([device+0x1A14], [device+0x1A20]), Clear(0, 0, ZBUFFER | STENCIL, 0, 1.0, 0), 0: as DOA2's.
// Called only from 0x30CE6A after Swap when [0x977100] is set, which needs the progressive flag (0x40, set at the device's
// creation from XGetVideoFlags & 8, 480p) or 480p with an HDTV AV pack: the port reports neither (XC_VIDEO 0x10000,
// HalBootSMCVideoMode 0), so it is static-only (HLE_IMPL_STATIC_ONLY) until a 480p option first runs it.
HRESULT __stdcall Reset(PresentParameters *pp)
{
    return D3DDevice_Reset(pp);
}

// D3D_UpdateProjectionViewportTransform (0x3C67B0, 26 call sites): the library recomputes the screen-space
// transform from the device's viewport and scale fields after game code changed them inline.
void __stdcall UpdateProjectionViewportTransform()
{
    DTRACE("");
    update_viewport_constants();
}

// 0x3C6300 (93 bytes, = BLACK's unnamed 0x26ECF0): emits NV097_SET_CONTROL0 from D3DRS_YuvEnable and ZENABLE == W.
// The HLE reads both render states at draw time.
void __stdcall SetControl0(uint32_t Value) { DTRACE("0x%x", Value); }

// 0x3CA0E0 (ecx = resource): is the resource still in use by the GPU (its fence after the device's GPU time)?
// Nothing is ever busy on the host.
uint32_t __stdcall IsResourceBusy(Resource *pResource)
{
    DTRACE("%p", pResource);
    return 0;
}

// D3D_BlockOnResource (eax = resource): wait until the GPU is done with it before the CPU writes it. The host
// copies every draw's data when it is submitted, so there is nothing to wait for (BLACK's BlockUntilNotBusy).
void __stdcall BlockOnResource(Resource *pResource) { DTRACE("%p", pResource); }

// D3DResource_GetType (ecx = resource): D3DRESOURCETYPE from the header's type bits, textures split by dimension
// (Xbox: SURFACE 1, VOLUME 2, TEXTURE 3, VOLUMETEXTURE 4, CUBETEXTURE 5, VERTEXBUFFER 6, INDEXBUFFER 7, PUSHBUFFER 8,
// PALETTE 9, FIXUP 10).
uint32_t __stdcall GetType(const Resource *pResource)
{
    uint32_t type = (pResource->Common & COMMON_TYPE_MASK) >> COMMON_TYPE_SHIFT;
    uint32_t r;
    switch (type) {
    case RTYPE_VERTEXBUFFER: r = 6; break;
    case RTYPE_INDEXBUFFER: r = 7; break;
    case RTYPE_PUSHBUFFER: r = 8; break;
    case RTYPE_PALETTE: r = 9; break;
    case RTYPE_SURFACE: r = 1; break;
    case RTYPE_FIXUP: r = 10; break;
    default: {
        uint32_t fmt = ((const PixelContainer *)pResource)->Format;
        r = (fmt & FMT_CUBEMAP) ? 5 : (((fmt >> FMT_DIMENSION_SHIFT) & 0xF) == 3) ? 4 : 3;
        break;
    }
    }
    DTRACE("%p) -> %u (", pResource, r);
    return r;
}

// D3D_CreateSurface2 as LTCG linked it here (0x3CA1E0): Usage dropped, Format in edx, Width and Height on the stack.
Surface *__stdcall CreateSurface2(uint32_t Width, uint32_t Height, uint32_t Format)
{
    DTRACE("%u, %u, fmt 0x%x", Width, Height, Format);
    return D3D_CreateSurface2(Width, Height, 0, Format);
}

// 0x3CECF0 (517 bytes, = BLACK's unnamed 0x26D9A0; disassembly in docs/04): the library's texture header
// calculator. LTCG inlined D3DDevice_CreateTexture into the game, which allocates the 0x14-byte header itself and
// asks this for the Format and Size words and the data size (first caller 0x324410: four 256x512 / 512x512
// A8R8G8B8 textures). eax = Width, edx = Height; stack: Depth, Levels (0 = full chain), Format, Pitch (0 = computed),
// Cube, Volume, *pFormat, *pSize; returns the data size in bytes. Same arithmetic as black-pc's init_pixel_container.
static uint32_t log2u(uint32_t v)
{
    uint32_t r = 0;
    while ((1u << r) < v) r++;
    return r;
}

uint32_t __stdcall ComputeTextureHeader(uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t Levels, uint32_t Format,
                                        uint32_t Pitch, uint32_t Cube, uint32_t Volume, uint32_t *pFormat, uint32_t *pSize)
{
    const FormatInfo &fi = format_info(Format);
    if (!Depth) Depth = 1;
    PixelContainer t = {};
    uint32_t bytes;
    if (fi.linear) {
        if (!Pitch) Pitch = ((Width * fi.bpp / 8) + 63) & ~63u;
        t.Format = 1 | 8 | (2u << FMT_DIMENSION_SHIFT) | (Format << FMT_FORMAT_SHIFT) | (1u << FMT_MIPMAP_SHIFT);
        t.Size = (Width - 1) | ((Height - 1) << SIZE_HEIGHT_SHIFT) | ((Pitch / 64 - 1) << SIZE_PITCH_SHIFT);
        bytes = Pitch * Height;
    } else {
        uint32_t maxl = log2u(Width > Height ? Width : Height) + 1;
        if (!Levels || Levels > maxl) Levels = maxl;
        t.Format = 1 | 8 | (Cube ? FMT_CUBEMAP : 0) | ((Volume ? 3u : 2u) << FMT_DIMENSION_SHIFT) | (Format << FMT_FORMAT_SHIFT) |
                   (Levels << FMT_MIPMAP_SHIFT) | (log2u(Width) << FMT_USIZE_SHIFT) | (log2u(Height) << FMT_VSIZE_SHIFT) |
                   (log2u(Depth) << FMT_PSIZE_SHIFT);
        t.Size = 0;
        uint32_t pitch, w, h;
        uint32_t last = texture_level_offset(&t, Cube ? 5 : 0, Levels - 1, &pitch, &w, &h);
        bytes = last + pitch * (fi.compressed ? (h + 3) / 4 : h);
        if (Volume) bytes *= Depth;
    }
    *pFormat = t.Format;
    *pSize = t.Size;
    DTRACE("%ux%ux%u, levels %u, %s, pitch %u, cube %u, volume %u) -> fmt 0x%08x size 0x%08x, %u bytes (", Width, Height, Depth,
           Levels, fi.name, Pitch, Cube, Volume, t.Format, t.Size, bytes);
    return bytes;
}

// Vertex shader slots: LoadVertexShader(Handle, Address) copies a created shader's program into the microcode slot
// `Address`, SelectVertexShader(Handle, Address) runs it. The HLE keeps programs per handle, so a slot just
// remembers the handle loaded into it and selecting is SetVertexShader of that handle.
static uint32_t g_slot_handle[136];

void __stdcall LoadVertexShader(uint32_t Handle, uint32_t Address)
{
    DTRACE("0x%x, slot %u", Handle, Address);
    if (Address < 136) g_slot_handle[Address] = Handle;
}

void __stdcall SelectVertexShader(uint32_t Handle, uint32_t Address)
{
    DTRACE("0x%x, slot %u", Handle, Address);
    if (!Handle && Address < 136) Handle = g_slot_handle[Address];
    D3DDevice_SetVertexShader(Handle);
}

// Constant addressing mode (D3DSCM_96CONSTANTS = 0, 192CONSTANTS = 1, NORESERVEDCONSTANTS = 2): decides how
// SetVertexShaderConstant register numbers map to hardware slots. Logged; the HLE applies BLACK's rule until a
// run shows the game uses another mode.
void __stdcall SetShaderConstantMode(uint32_t Mode)
{
    static uint32_t last = 0xFFFFFFFF;
    if (Mode != last) {
        last = Mode;
        logf("[d3d] SetShaderConstantMode(%u)", Mode);
    }
}

// D3DDevice_CreatePixelShader(pPSDef, pHandle): the library allocates {RefCount, D3DOwned, pDef} and copies the
// definition. SetPixelShader (device.cpp) reads the definition through the handle's third word.
HRESULT __stdcall CreatePixelShader(const PixelShaderDef *pPSDef, uint32_t *pHandle)
{
    auto *def = (PixelShaderDef *)xk::ExAllocatePoolWithTag(sizeof(PixelShaderDef), 'fedP');
    auto *h = (uint32_t *)xk::ExAllocatePoolWithTag(12, 'rdhS');
    if (!def || !h) return D3DERR_OUTOFVIDEOMEMORY;
    memcpy(def, pPSDef, sizeof(PixelShaderDef));
    h[0] = 1;
    h[1] = 1;
    h[2] = (uint32_t)(uintptr_t)def;
    *pHandle = (uint32_t)(uintptr_t)h;
    DTRACE("%p, %p) -> 0x%x (", pPSDef, pHandle, *pHandle);
    return D3D_OK;
}

// D3DDevice_SetGammaRamp(Flags, pRamp): the game's Screen Adjustment (brightness, contrast, gamma). BLACK wrote
// the device's ramp fields inline; here the library function does it. Present applies the current ramp (device.cpp).
void __stdcall SetGammaRamp(uint32_t Flags, const uint8_t *pRamp)
{
    DTRACE("0x%x, %p", Flags, pRamp);
    memcpy(g_dev + DEV_GAMMA_RAMP, pRamp, 0x300);
    *(uint32_t *)(g_dev + DEV_GAMMA_INDEX) = 0;
    *(uint32_t *)(g_dev + DEV_GAMMA_DIRTY) = 1;
}

// D3DDevice_BlockUntilVerticalBlank: wait for the device's vblank event, which the vblank thread signals 60 times a
// second (device.cpp). The game calls it before Swap each frame (genma-pc's double-wait lesson: measured later
// with the perf recorder).
void __stdcall BlockUntilVerticalBlank()
{
    DTRACE("");
    wait_next_vblank(); // not the KEVENT: it is a notification event nothing resets, a wait on it returns at once
}

void __stdcall PersistDisplay() { DTRACE(""); } // keeps the front buffer across a reboot: nothing to keep here

// D3DDevice_RunPushBuffer(pPushBuffer, pFixup): the game queues a pre-recorded NV2A method stream (a D3DPushBuffer
// resource: Common, Data, Lock, Size, AllocationSize; six call sites, first one from 0x30BCA0 when chapter 1 loads).
// Every buffer seen while chapter 1 loads (35 distinct, docs/04) is what D3DDevice_DrawIndexedVertices records:
// NV097_SET_BEGIN_END(primitive), NV097_ARRAY_ELEMENT16 pairs of indices (non-incrementing), one
// NV097_ARRAY_ELEMENT32 for an odd last index, NV097_SET_BEGIN_END(0). The indices refer to the vertex streams bound
// at the time the buffer runs, so the whole thing is an indexed draw with the current state. Anything else in a
// buffer (other methods, jumps, a fixup table) is logged once and skipped.
struct PushBufferHeader {
    uint32_t Common, Data, Lock, Size, AllocationSize;
};

void __stdcall RunPushBuffer(const PushBufferHeader *pPushBuffer, const void *pFixup)
{
    enum { NV097_SET_BEGIN_END = 0x17FC, NV097_ARRAY_ELEMENT16 = 0x1800, NV097_ARRAY_ELEMENT32 = 0x1808 };
    static std::set<uint32_t> reported;
    static std::vector<uint16_t> indices;
    static uint32_t calls, draws;
    calls++;
    DTRACE("%p, %p", pPushBuffer, pFixup);
    if (pFixup && reported.insert(0xFFFFFFFFu).second) logf("[pb] RunPushBuffer: fixup table %p ignored", pFixup);
    const uint32_t *p = (const uint32_t *)phys_to_virt(pPushBuffer->Data);
    uint32_t n = pPushBuffer->Size / 4;
    if (calls == 1 && !g_cfg.screenshot_dir.empty()) { // docs/04 §6: is the stream disc data or built by the game?
        std::wstring path = g_cfg.screenshot_dir + L"\\pb_first.bin";
        if (FILE *f = _wfopen(path.c_str(), L"wb")) {
            fwrite(p, 1, pPushBuffer->Size, f);
            fclose(f);
            logf("[pb] first push buffer (%u bytes at 0x%08x) written to %s", pPushBuffer->Size, pPushBuffer->Data, narrow(path).c_str());
        }
    }
    uint32_t prim = 0;
    bool unknown = false;
    indices.clear();
    for (uint32_t i = 0; i < n;) {
        uint32_t cmd = p[i++];
        if (cmd == 0) continue;
        if ((cmd & 3) == 1 || (cmd & 3) == 2 || (cmd & 0xE0000000) == 0x20000000) { unknown = true; break; }
        uint32_t count = (cmd >> 18) & 0x7FF, m = cmd & 0x1FFC;
        bool noninc = (cmd & 0x40000000) != 0;
        if (i + count > n) { unknown = true; break; }
        if (((cmd >> 13) & 7) != 0) { unknown = true; i += count; continue; }
        for (uint32_t k = 0; k < count; k++) {
            uint32_t method = noninc ? m : m + 4 * k, v = p[i + k];
            if (method == NV097_SET_BEGIN_END) {
                if (v) {
                    prim = v;
                    indices.clear();
                } else if (!indices.empty()) {
                    D3DDevice_DrawIndexedVertices(prim, (uint32_t)indices.size(), indices.data());
                    draws++;
                    indices.clear();
                }
            } else if (method == NV097_ARRAY_ELEMENT16) {
                indices.push_back((uint16_t)v);
                indices.push_back((uint16_t)(v >> 16));
            } else if (method == NV097_ARRAY_ELEMENT32) {
                indices.push_back((uint16_t)v);
            } else {
                unknown = true;
            }
        }
        i += count;
    }
    if (unknown && reported.insert((uint32_t)(uintptr_t)pPushBuffer).second)
        logf("[pb] RunPushBuffer: buffer %p (data 0x%08x, %u bytes) holds methods other than an indexed draw; those were skipped",
             pPushBuffer, pPushBuffer->Data, pPushBuffer->Size);
    if (calls == 1 || calls == 1000 || calls == 10000) logf("[pb] RunPushBuffer: %u calls, %u draws so far", calls, draws);
}

// D3DDevice_EndVisibilityTest (0x3C7C50, eax = Index): see vis_end in d3d/device.cpp.
HRESULT __stdcall EndVisibilityTest(uint32_t Index)
{
    DTRACE("%u", Index);
    pb_flush(); // the inlined begin and the test's draws are in the inline push buffer
    return vis_end(Index);
}

// DSOUND: DirectSoundUseFullHRTF selects the head-related transfer function of the 3D sound hardware: the mixer filters
// 3D voices per ear as the console does from then on (audio/hrtf.h; BLACK's DirectSoundUseLightHRTF stays a no-op).
void __stdcall DirectSoundUseFullHRTF()
{
    DTRACE("");
    ::xdsound::use_full_hrtf();
}

// XNET: XNetStartup (0x3AFB34) brings up the network stack, and XnInit programs the NIC's registers directly
// (0xFEF00110 written by FUN_003B786C: an access violation in r116, when the Ranking menu started the online
// module). There is no network here: report it down. The caller FUN_00300BA0 checks the result and gives up
// (0x300C91), the same as with a console without a working connection. Since 2026-12-14 only with --offline-net-stub:
// offline, XNET runs on the network controller with its cable out (net/nvnet.cpp), as a console without one; a game
// that does not check this result (Tenchu 3: 0x3D210's caller 0x2BCD2) waited for its accounts for ever.
int __stdcall XNetStartup(const void *pParams)
{
    DTRACE("%p", pParams);
    static bool noted;
    if (!noted) {
        noted = true;
        logf("[net] XNetStartup: no network (WSAENETDOWN); the game's online features stay unavailable");
        if (!online_off_reason().empty()) perfhud::notice(online_off_reason(), 8000); // online = 1 but it could not start
    }
    return 10050; // WSAENETDOWN
}

// XNET's WSAStartup brings up the same stack (XnInit, the NIC's registers): Ninja Gaiden 2004's XOnlineStartup calls it
// straight (FUN_00381477 in the title update, when a save is loaded), past XNetStartup, and offline that wrote
// 0xFEF00110 and the game died (the user, chapter 3, 2026-11-02; run/r820). Not in Black's programs (found by name in
// 2004's: 0x3979EB in the update, 0x383E2B on the disc). Offline: the network subsystem is not ready, which
// XOnlineStartup takes as a console without a connection; online play keeps the game's own (d3d/dispatch.cpp).
int __stdcall XnetWsaStartup(uint16_t wVersionRequested, void *lpWSAData)
{
    DTRACE("0x%x, %p", wVersionRequested, lpWSAData);
    static bool noted;
    if (!noted) {
        noted = true;
        logf("[net] WSAStartup: no network (WSASYSNOTREADY); the game's online features stay unavailable");
    }
    return 10091; // WSASYSNOTREADY
}

#undef RS_SETTER
// The replacements this file has for the HLE tables (games/<game>/, by name: d3d/dispatch.h)
static const HleImpl kImpls[] = {
    HLE_IMPL(SetRenderState_EdgeAntiAlias),
    HLE_IMPL(SetRenderState_ShadowFunc),
    HLE_IMPL(SetRenderState_FogColor),
    HLE_IMPL(SetRenderState_CullMode),
    HLE_IMPL(SetRenderState_FrontFace),
    HLE_IMPL(SetRenderState_ZEnable),
    HLE_IMPL(SetRenderState_LineWidth),
    HLE_IMPL(SetRenderState_Dxt1NoiseEnable),
    HLE_IMPL(SetRenderState_YuvEnable),
    HLE_IMPL(SetRenderState_OcclusionCullEnable),
    HLE_IMPL(SetRenderState_StencilCullEnable),
    HLE_IMPL(SetRenderState_RopZCmpAlwaysRead),
    HLE_IMPL(SetRenderState_RopZRead),
    HLE_IMPL(SetRenderState_DoNotCullUncompressed),
    HLE_IMPL(SetRenderState_ZBias),
    HLE_IMPL(SetRenderState_MultiSampleMode),
    HLE_IMPL(SetRenderState_MultiSampleRenderTargetMode),
    HLE_IMPL(SetRenderState_MultiSampleAntiAlias),
    HLE_IMPL(SetRenderState_MultiSampleMask),
    HLE_IMPL(SetRenderState_SampleAlpha),
    HLE_IMPL(SetRenderState_LogicOp),
    HLE_IMPL(SetRenderState_FillMode),
    HLE_IMPL(SetRenderState_BackFillMode),
    HLE_IMPL(SetRenderState_TwoSidedLighting),
    HLE_IMPL(SetRenderState_VertexBlend),
    HLE_IMPL(SetRenderState_PSTextureModes),
    HLE_IMPL(SetTextureState_TexCoordIndex),
    HLE_IMPL(SetTextureState_BumpEnv),
    HLE_IMPL(SetTextureState_BorderColor),
    HLE_IMPL(SetTextureState_ColorKeyColor),
    HLE_IMPL(CreateDevice),
    HLE_IMPL_STATIC_ONLY(Reset, "docs/41 §5"),
    HLE_IMPL(UpdateProjectionViewportTransform),
    HLE_IMPL(SetControl0),
    HLE_IMPL(IsResourceBusy),
    HLE_IMPL(GetType),
    HLE_IMPL(BlockOnResource),
    HLE_IMPL(CreateSurface2),
    HLE_IMPL(ComputeTextureHeader),
    HLE_IMPL(LoadVertexShader),
    HLE_IMPL(SelectVertexShader),
    HLE_IMPL(SetShaderConstantMode),
    HLE_IMPL(CreatePixelShader),
    HLE_IMPL(SetGammaRamp),
    HLE_IMPL(BlockUntilVerticalBlank),
    HLE_IMPL(PersistDisplay),
    HLE_IMPL(DirectSoundUseFullHRTF),
    HLE_IMPL(RunPushBuffer),
    HLE_IMPL(EndVisibilityTest),
    HLE_IMPL(XNetStartup),
    HLE_IMPL(XnetWsaStartup),
};

} // namespace ngb

void hle_impls_ngb() { hle_register_impls(ngb::kImpls, sizeof ngb::kImpls / sizeof ngb::kImpls[0]); }

} // namespace xd3d
