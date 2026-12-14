// Dead or Alive Xtreme Beach Volleyball's D3D library (D3D8 1.0.4928, January 2003) numbers states and shapes its calls as
// 5849 does, but keeps its device object's fields in other places. The game itself never looks into the device object; these
// library functions do, and the loader has the fields at 5849's places, so they cannot run as they are.
//
// Moved from the DOA port (doa-v1.1.0-final: d3d/d3d_4928.cpp) as it was; its replacements are registered as "x4928.<name>"
// while it is installed (xdk/xdk.h).
#include "xdk/xdk.h"

#include "d3d/device.h"
#include "d3d/dispatch.h"
#include "d3d/hle_api.h"
#include "d3d/state.h"
#include "d3d/xd3d.h"

#include <cstring>

namespace xd3d {

namespace {
namespace x4928 {

void __stdcall GetViewport(Viewport *pViewport)
{
    DTRACE("%p", pViewport);
    *pViewport = g_st.viewport;
}

void __stdcall GetScreenSpaceOffset(float *pX, float *pY) // 0x1E39F0: what SetScreenSpaceOffset was given
{
    DTRACE("%p, %p", pX, pY);
    *pX = *(const float *)(g_dev + DEV_SCREENOFFSET_X) - screen_offset_base();
    *pY = *(const float *)(g_dev + DEV_SCREENOFFSET_Y) - screen_offset_base();
}

// 0x1E3890: reports of 16 bytes (time, pixels, status; -1 = not there yet) in pages of 256
HRESULT __stdcall GetVisibilityTestResult(uint32_t Index, uint32_t *pResult, uint64_t *pTimeStamp)
{
    DTRACE("%u, %p, %p", Index, pResult, pTimeStamp);
    const uint32_t *report = vis_report(Index);
    if (!report || report[3] == ~0u) return (HRESULT)0x88760828; // D3DERR_TESTINCOMPLETE
    *pResult = report[2];
    if (pTimeStamp) memcpy(pTimeStamp, report, 8);
    return D3D_OK;
}

// 0x1E4660. D3D__IndexData, which inline DrawIndexedPrimitive adds the start index to, is two dwords before the texture states.
// The index buffer is held as the library holds it (+0x38C there; d3d/resources.cpp device_hold).
Resource *g_indices;
HRESULT __stdcall SetIndices(Resource *pIndexData, uint32_t BaseVertexIndex)
{
    DTRACE("%p, %u", pIndexData, BaseVertexIndex);
    device_hold(pIndexData);
    device_let_go(g_indices);
    g_indices = pIndexData;
    ((uint32_t *)(uintptr_t)g_layout.texture_state)[-2] = pIndexData ? pIndexData->Data : 0;
    *(uint32_t *)(g_dev + DEV_BASEVERTEX) = BaseVertexIndex;
    return D3D_OK;
}

} // namespace x4928

#define X4928(fn) {"x4928." #fn, (void *)&x4928::fn}
const HleImpl kImpls[] = {X4928(GetViewport), X4928(GetScreenSpaceOffset), X4928(GetVisibilityTestResult), X4928(SetIndices)};
#undef X4928

} // namespace

void x4928_install()
{
    hle_register_impls(kImpls, sizeof kImpls / sizeof kImpls[0]);
    g_xdk.dev_textures = 0xB38; // SetTexture 0x1E43F0, SetPalette 0x1E45D0 at +0xB48
    logf("hooks: D3D8 4928: its device fields are not 5849's, the four functions reading them replaced");
}

} // namespace xd3d
