// Resource creation, locking and lifetime. Resource headers and data live in Xbox memory exactly as the
// original library lays them out, because game code builds and reads them directly.
#include "d3d/device.h"
#include "d3d/dispatch.h"
#include "d3d/state.h"
#include "kernel/kexports.h"
#include "xdk_hooks.h"

#include <algorithm>
#include <cstring>

namespace xd3d {
namespace {

uint32_t log2u(uint32_t v)
{
    uint32_t r = 0;
    while ((1u << r) < v) r++;
    return r;
}

void *alloc_data(uint32_t bytes)
{
    void *p = xk::MmAllocateContiguousMemoryEx(bytes ? bytes : 1, 0, 0xFFFFFFFF, 0x1000, PAGE_READWRITE);
    if (!p) logf("[d3d] out of contiguous memory for a 0x%x-byte resource", bytes);
    return p;
}

Surface *new_surface(uint32_t data, uint32_t format, uint32_t size, PixelContainer *parent)
{
    auto *s = (Surface *)xk::ExAllocatePoolWithTag(sizeof(Surface), 'fruS');
    s->Common = 1 | (RTYPE_SURFACE << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED;
    s->Data = data;
    s->Lock = 0;
    s->Format = format;
    s->Size = size;
    s->Parent = parent;
    if (parent) parent->Common++;
    return s;
}

// Format/Size words for a level of a texture, so a surface header describes just that level.
void level_format(const PixelContainer *pc, uint32_t level, uint32_t *format, uint32_t *size)
{
    if (pc->Size) { // linear
        *format = pc->Format;
        *size = pc->Size;
        return;
    }
    uint32_t w, h, d, levels;
    pixel_container_dims(pc, &w, &h, &d, &levels);
    w = w >> level ? w >> level : 1;
    h = h >> level ? h >> level : 1;
    *format = (pc->Format & ~(0xFFFu << FMT_MIPMAP_SHIFT) & ~FMT_CUBEMAP) | (1u << FMT_MIPMAP_SHIFT) |
              (log2u(w) << FMT_USIZE_SHIFT) | (log2u(h) << FMT_VSIZE_SHIFT);
    *size = 0;
}

void lock_rect(PixelContainer *pc, uint32_t face, uint32_t level, D3DLOCKED_RECT *lr, const RECT *rect)
{
    uint32_t pitch, w, h;
    uint32_t off = texture_level_offset(pc, face, level, &pitch, &w, &h);
    uint8_t *bits = (uint8_t *)phys_to_virt(pc->Data) + off;
    if (rect && pc->Size) {
        const FormatInfo &fi = format_info((pc->Format >> FMT_FORMAT_SHIFT) & 0xFF);
        bits += rect->top * pitch + rect->left * fi.bpp / 8;
    }
    lr->Pitch = (INT)pitch;
    lr->pBits = bits;
    texture_mark_dirty(pc);
}

void destroy(Resource *r)
{
    uint32_t type = resource_type(r);
    if (type == RTYPE_TEXTURE || type == RTYPE_SURFACE) texture_forget(r);
    if (!(r->Common & COMMON_D3DCREATED)) return; // header and data belong to the game
    if (type == RTYPE_SURFACE && ((Surface *)r)->Parent) {
        PixelContainer *parent = ((Surface *)r)->Parent;
        xk::ExFreePool(r);
        if ((parent->Common & COMMON_REFCOUNT_MASK) && (--parent->Common & COMMON_REFCOUNT_MASK) == 0) destroy(parent);
        return;
    }
    for (int i = 0; i < 4; i++)
        if (g_st.textures[i] == r) return; // still bound: keep it (released resources are rare)
    if (r->Data && type != RTYPE_INDEXBUFFER) xk::MmFreeContiguousMemory(phys_to_virt(r->Data)); // indices follow their header
    xk::ExFreePool(r);
}

} // namespace

// ---- creation ----

// Fill Format/Size for a new pixel container and allocate its data. Returns the data size, 0 when there is no memory for it:
// the creating function then returns no resource, and the library returns 0x8007000E, E_OUTOFMEMORY (Dead or Alive 3 US 0x1B4C07).
static uint32_t init_pixel_container(PixelContainer *t, uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t *Levels,
                                     uint32_t Format, bool cube, bool volume)
{
    const FormatInfo &fi = format_info(Format);
    if (!Depth) Depth = 1;
    t->Lock = 0;
    if (fi.linear) {
        uint32_t pitch = ((Width * fi.bpp / 8) + 63) & ~63u;
        t->Format = 1 | (2u << FMT_DIMENSION_SHIFT) | (Format << FMT_FORMAT_SHIFT) | (1u << FMT_MIPMAP_SHIFT);
        t->Size = (Width - 1) | ((Height - 1) << SIZE_HEIGHT_SHIFT) | ((pitch / 64 - 1) << SIZE_PITCH_SHIFT);
        *Levels = 1;
    } else {
        uint32_t maxl = log2u(Width > Height ? Width : Height) + 1;
        if (!*Levels || *Levels > maxl) *Levels = maxl;
        t->Format = 1 | (cube ? FMT_CUBEMAP : 0) | ((volume ? 3u : 2u) << FMT_DIMENSION_SHIFT) | (Format << FMT_FORMAT_SHIFT) |
                    (*Levels << FMT_MIPMAP_SHIFT) | (log2u(Width) << FMT_USIZE_SHIFT) | (log2u(Height) << FMT_VSIZE_SHIFT) |
                    (log2u(Depth) << FMT_PSIZE_SHIFT);
        t->Size = 0;
    }
    uint32_t pitch, w, h;
    uint32_t last = texture_level_offset(t, cube ? 5 : 0, *Levels - 1, &pitch, &w, &h);
    uint32_t bytes = last + pitch * (fi.compressed ? (h + 3) / 4 : h);
    if (volume) bytes = last + (bytes - last) * std::max(1u, Depth >> (*Levels - 1)); // last counts the other levels' depths
    void *data = alloc_data(bytes);
    t->Data = data ? xk::MmGetPhysicalAddress(data) : 0;
    return data ? bytes : 0;
}

Resource *__stdcall D3DDevice_CreateTexture2(uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t Levels, uint32_t Usage,
                                             uint32_t Format, uint32_t ResourceType)
{
    auto *t = (PixelContainer *)xk::ExAllocatePoolWithTag(sizeof(PixelContainer), 'xeTX');
    t->Common = 1 | (RTYPE_TEXTURE << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED;
    uint32_t levels = Levels;
    uint32_t bytes = init_pixel_container(t, Width, Height, Depth, &levels, Format, ResourceType == 5, ResourceType == 4);
    if (!bytes) {
        xk::ExFreePool(t);
        return nullptr;
    }
    DTRACE("%ux%ux%u, levels %u, usage 0x%x, %s, type %u) -> %p (data 0x%x, 0x%x bytes", Width, Height, Depth, Levels, Usage,
           format_info(Format).name, ResourceType, t, t->Data, bytes);
    return t;
}

// FUN_00269b30: create a stand-alone surface (Width, Height, Usage, Format), e.g. render targets.
Surface *__stdcall D3D_CreateSurface2(uint32_t Width, uint32_t Height, uint32_t Usage, uint32_t Format)
{
    auto *s = (Surface *)xk::ExAllocatePoolWithTag(sizeof(Surface), 'fruS');
    s->Common = 0x80000000u | 1 | (RTYPE_SURFACE << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED;
    s->Parent = nullptr;
    uint32_t levels = 1;
    uint32_t bytes = init_pixel_container(s, Width, Height, 1, &levels, Format, false, false);
    if (!bytes) {
        xk::ExFreePool(s);
        return nullptr;
    }
    DTRACE("%ux%u, usage 0x%x, %s) -> %p (data 0x%x, 0x%x bytes", Width, Height, Usage, format_info(Format).name, s, s->Data, bytes);
    return s;
}

Resource *__stdcall D3DDevice_CreateVertexBuffer2(uint32_t Length)
{
    void *data = alloc_data(Length);
    if (!data) return nullptr;
    auto *vb = (Resource *)xk::ExAllocatePoolWithTag(sizeof(Resource), 'BVX');
    vb->Common = 1 | (RTYPE_VERTEXBUFFER << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED;
    vb->Lock = 0;
    vb->Data = xk::MmGetPhysicalAddress(data);
    DTRACE("%u) -> %p (", Length, vb);
    return vb;
}

// 0x160320 in Doa1.xbe: header and indices in one block of ordinary memory, Data the indices' address as it is
Resource *__stdcall D3DDevice_CreateIndexBuffer2(uint32_t Length)
{
    auto *ib = (Resource *)xk::ExAllocatePoolWithTag(sizeof(Resource) + Length, 'BIX');
    ib->Common = 1 | (RTYPE_INDEXBUFFER << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED;
    ib->Data = (uint32_t)(uintptr_t)(ib + 1);
    ib->Lock = 0;
    DTRACE("%u) -> %p (", Length, ib);
    return ib;
}

// 0x160530: Size 0..3 = 256, 128, 64, 32 colours, kept in the header's two top bits
Resource *__stdcall D3DDevice_CreatePalette2(uint32_t Size)
{
    void *data = alloc_data(1024u >> (Size & 3));
    if (!data) return nullptr;
    auto *pal = (Resource *)xk::ExAllocatePoolWithTag(sizeof(Resource), 'laPX');
    pal->Common = 1 | (RTYPE_PALETTE << COMMON_TYPE_SHIFT) | COMMON_D3DCREATED | Size << 30;
    pal->Data = xk::MmGetPhysicalAddress(data);
    pal->Lock = 0;
    DTRACE("%u) -> %p (", Size, pal);
    return pal;
}

void *__stdcall D3DVertexBuffer_Lock2(Resource *pVB, uint32_t Flags)
{
    DTRACE("%p, 0x%x", pVB, Flags);
    return phys_to_virt(pVB->Data);
}

void *__stdcall D3DPalette_Lock2(Resource *pThis, uint32_t Flags)
{
    DTRACE("%p, 0x%x", pThis, Flags);
    return phys_to_virt(pThis->Data);
}

// ---- lifetime ----

uint32_t __stdcall D3DResource_AddRef(Resource *pThis)
{
    DTRACE("%p", pThis);
    pThis->Common++;
    return pThis->Common & COMMON_REFCOUNT_MASK;
}

// As the library's (Tenchu US 0x340FA0): the last reference destroys the resource only while the device holds none
// of its own (COMMON_INTREFCOUNT_MASK: device_hold below, and the library's SetIndices where it runs natively); otherwise
// the count goes to 0 and the device's release calls D3D_DestroyResource when it lets go.
uint32_t __stdcall D3DResource_Release(Resource *pThis)
{
    DTRACE("%p", pThis);
    uint32_t n = pThis->Common & COMMON_REFCOUNT_MASK;
    if (n == 0) return 0;
    if (n == 1 && !(pThis->Common & COMMON_INTREFCOUNT_MASK)) {
        pThis->Common--;
        destroy(pThis);
        return 0;
    }
    pThis->Common--;
    return n - 1;
}

void __stdcall D3D_DestroyResource(Resource *pResource)
{
    DTRACE("%p", pResource);
    destroy(pResource);
}

// ---- the device's hold on what is bound ----
// The library counts in Common's bits 19-22 (COMMON_INTREFCOUNT_MASK, 0x80000 a slot) how many of the device's slots hold
// a resource, in every build of it seen (3925, 4134, 4928, 5659, 5849; project/docs/04 §9): SetTexture, SetPalette,
// SetStreamSource and SetIndices add one for the resource they bind and take one from the one they replace, destroying
// that one when neither a reference nor a hold is left (Common & 0x78FFFF == 0; Tenchu US 0x33DD60, 0x33F670, 0x33DF10);
// SetRenderTarget does the same for the target and the depth buffer, with a surface's parent (0x340F20 / 0x341080).
// Release then destroys only what no slot holds, so a game may release what is still bound and the device keeps it
// until it lets it go. The library checks neither overflow nor underflow; here a let-go of what is not held is skipped
// and said once (the loader's own headers: the frame buffers it copies over). The library also stamps the fence into
// the let-go resource's Lock for BlockUntilNotBusy; the host has no such wait. --no-device-hold: nothing counted.
void device_hold(Resource *r)
{
    if (!r || !g_cfg.device_hold) return;
    // 3925 binds through one function (0x1B4960) that holds a surface's parent first while the surface is not held
    if (g_xdk.hold_parent && resource_type(r) == RTYPE_SURFACE && !(r->Common & COMMON_INTREFCOUNT_MASK))
        device_hold(((Surface *)r)->Parent);
    r->Common += 0x80000;
}

void device_let_go(Resource *r)
{
    if (!r || !g_cfg.device_hold) return;
    if (!(r->Common & COMMON_INTREFCOUNT_MASK)) {
        KNOTE_ONCE("[d3d] the device lets go of %p (Common 0x%08x), which it does not hold: left as it is", r, r->Common);
        return;
    }
    r->Common -= 0x80000;
    if (!(r->Common & (COMMON_INTREFCOUNT_MASK | COMMON_REFCOUNT_MASK))) destroy(r);
}

// 0x340F20: a surface's parent is held with the surface's first hold
void device_hold_target(Surface *s)
{
    if (!s || !g_cfg.device_hold) return;
    if (!(s->Common & COMMON_INTREFCOUNT_MASK) && resource_type(s) == RTYPE_SURFACE && s->Parent) s->Parent->Common += 0x80000;
    s->Common += 0x80000;
}

// 0x341080: with the last hold the parent is let go, and a surface no reference is left on destroyed
void device_let_go_target(Surface *s)
{
    if (!s || !g_cfg.device_hold) return;
    if (!(s->Common & COMMON_INTREFCOUNT_MASK)) {
        KNOTE_ONCE("[d3d] the device lets go of target %p (Common 0x%08x), which it does not hold: left as it is", s, s->Common);
        return;
    }
    if ((s->Common & COMMON_INTREFCOUNT_MASK) == 0x80000) {
        if (resource_type(s) == RTYPE_SURFACE && s->Parent) device_let_go(s->Parent);
        if (!(s->Common & COMMON_REFCOUNT_MASK)) {
            destroy(s);
            return;
        }
    }
    s->Common -= 0x80000;
}

void __stdcall D3DResource_BlockUntilNotBusy(Resource *pThis) { DTRACE("%p", pThis); }

// ---- surfaces ----

Surface *__stdcall D3DTexture_GetSurfaceLevel2(PixelContainer *pThis, uint32_t Level)
{
    uint32_t pitch, w, h, fmt, size;
    uint32_t off = texture_level_offset(pThis, 0, Level, &pitch, &w, &h);
    level_format(pThis, Level, &fmt, &size);
    Surface *s = new_surface(pThis->Data + off, fmt, size, pThis);
    DTRACE("%p, %u) -> %p (", pThis, Level, s);
    return s;
}

Surface *__stdcall D3DCubeTexture_GetCubeMapSurface2(PixelContainer *pThis, uint32_t Face, uint32_t Level)
{
    uint32_t pitch, w, h, fmt, size;
    uint32_t off = texture_level_offset(pThis, Face, Level, &pitch, &w, &h);
    level_format(pThis, Level, &fmt, &size);
    Surface *s = new_surface(pThis->Data + off, fmt, size, pThis);
    DTRACE("%p, %u, %u) -> %p (", pThis, Face, Level, s);
    return s;
}

// FUN_0026d6d0: describe one level of a pixel container: data address (virtual), pitch, size in bytes,
// and the Format/Size words a surface header for that level needs.
void __stdcall D3D_GetLevelInfo(PixelContainer *pc, uint32_t Face, uint32_t Level, uint32_t *pData, uint32_t *pPitch,
                                uint32_t *pBytes, uint32_t *pFormat, uint32_t *pSize)
{
    uint32_t pitch, w, h, fmt, size;
    uint32_t off = texture_level_offset(pc, Face, Level, &pitch, &w, &h);
    level_format(pc, Level, &fmt, &size);
    const FormatInfo &fi = format_info((pc->Format >> FMT_FORMAT_SHIFT) & 0xFF);
    *pData = (pc->Data | 0x80000000u) + off;
    *pPitch = pitch;
    *pBytes = pitch * (fi.compressed ? (h + 3) / 4 : h);
    *pFormat = fmt;
    *pSize = size;
    DTRACE("%p, %u, %u) -> data 0x%x pitch %u (", pc, Face, Level, *pData, pitch);
}

// FUN_00269ac0: create a surface header for (parent, data); eax = data, edi = parent.
Surface *__stdcall D3D_CreateSurfaceHeader(uint32_t data, PixelContainer *parent, uint32_t format, uint32_t size)
{
    Surface *s = new_surface(data & 0x0FFFFFFF, format, size, parent);
    DTRACE("data 0x%x, parent %p, fmt 0x%x, size 0x%x) -> %p (", data, parent, format, size, s);
    return s;
}

HRESULT __stdcall D3DTexture_LockRect(PixelContainer *pThis, uint32_t Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect,
                                      uint32_t Flags)
{
    DTRACE("%p, %u, %p, %p, 0x%x", pThis, Level, pLockedRect, pRect, Flags);
    lock_rect(pThis, 0, Level, pLockedRect, pRect);
    return D3D_OK;
}

HRESULT __stdcall D3DCubeTexture_LockRect(PixelContainer *pThis, uint32_t Face, uint32_t Level, D3DLOCKED_RECT *pLockedRect,
                                          const RECT *pRect, uint32_t Flags)
{
    DTRACE("%p, %u, %u, %p, %p, 0x%x", pThis, Face, Level, pLockedRect, pRect, Flags);
    lock_rect(pThis, Face, Level, pLockedRect, pRect);
    return D3D_OK;
}

HRESULT __stdcall D3DSurface_LockRect(Surface *pThis, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, uint32_t Flags)
{
    DTRACE("%p, %p, %p, 0x%x", pThis, pLockedRect, pRect, Flags);
    lock_rect(pThis, 0, 0, pLockedRect, pRect);
    if (pThis->Parent) texture_mark_dirty(pThis->Parent);
    if (is_backbuffer(pThis)) backbuffer_cpu_lock();
    else rt_cpu_lock(pThis);
    return D3D_OK;
}

// Xbox D3DSURFACE_DESC: Format, Type, Usage, Size, MultiSampleType, Width, Height
struct SurfaceDesc {
    uint32_t Format, Type, Usage, Size, MultiSampleType, Width, Height;
};

static void fill_desc(PixelContainer *pc, uint32_t level, SurfaceDesc *d)
{
    uint32_t pitch, w, h;
    texture_level_offset(pc, 0, level, &pitch, &w, &h);
    const FormatInfo &fi = format_info((pc->Format >> FMT_FORMAT_SHIFT) & 0xFF);
    d->Format = (pc->Format >> FMT_FORMAT_SHIFT) & 0xFF;
    d->Type = 1; // D3DRTYPE_SURFACE
    d->Usage = 0;
    d->Size = pitch * (fi.compressed ? (h + 3) / 4 : h);
    d->MultiSampleType = 0x0011; // D3DMULTISAMPLE_NONE on Xbox
    d->Width = w;
    d->Height = h;
}

// Get2DSurfaceDesc: edi = pixel container, ebx = level, esi = desc
void __stdcall D3D_Get2DSurfaceDesc(PixelContainer *pc, uint32_t Level, SurfaceDesc *pDesc)
{
    DTRACE("%p, %u, %p", pc, Level, pDesc);
    fill_desc(pc, Level, pDesc);
}

void __stdcall D3DSurface_GetDesc(Surface *pThis, SurfaceDesc *pDesc)
{
    DTRACE("%p, %p", pThis, pDesc);
    fill_desc(pThis, 0, pDesc);
}

// ---- the replacements, by name (the HLE tables: d3d/dispatch.h) ----

// The replacements this file has for the HLE tables (games/<game>/, by name: d3d/dispatch.h)
static const HleImpl kImpls[] = {
    HLE_IMPL(D3DDevice_CreateTexture2),
    HLE_IMPL(D3D_CreateSurface2),
    HLE_IMPL(D3DDevice_CreateVertexBuffer2),
    HLE_IMPL(D3DDevice_CreateIndexBuffer2),
    HLE_IMPL(D3DDevice_CreatePalette2),
    HLE_IMPL(D3DVertexBuffer_Lock2),
    HLE_IMPL(D3DPalette_Lock2),
    HLE_IMPL(D3DResource_AddRef),
    HLE_IMPL(D3DResource_Release),
    HLE_IMPL(D3D_DestroyResource),
    HLE_IMPL(D3DResource_BlockUntilNotBusy),
    HLE_IMPL(D3DTexture_GetSurfaceLevel2),
    HLE_IMPL(D3DCubeTexture_GetCubeMapSurface2),
    HLE_IMPL(D3D_CreateSurfaceHeader),
    HLE_IMPL(D3D_GetLevelInfo),
    HLE_IMPL(D3DTexture_LockRect),
    HLE_IMPL(D3DCubeTexture_LockRect),
    HLE_IMPL(D3DSurface_LockRect),
    HLE_IMPL(D3D_Get2DSurfaceDesc),
    HLE_IMPL(D3DSurface_GetDesc),
};


void hle_impls_resources() { hle_register_impls(kImpls, sizeof kImpls / sizeof kImpls[0]); }

} // namespace xd3d
