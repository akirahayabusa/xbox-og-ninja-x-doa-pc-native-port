// Replacements of the core files (d3d/device.cpp, d3d/resources.cpp, d3d/draw.cpp) that other replacements call: the xdk layers' (xdk/),
// whose calls are shaped differently but end in the same work, and games/ngb/d3d_ngb.cpp's LTCG wrappers.
#pragma once

#include "d3d/xd3d.h"

#include <cstdint>

namespace xd3d {

void __stdcall D3DDevice_SetRenderStateNotInline(uint32_t State, uint32_t Value);
void __stdcall D3DDevice_SetTextureStageStateNotInline(uint32_t Stage, uint32_t Type, uint32_t Value);
void __stdcall D3DDevice_SetVertexShaderConstantNotInlineFast(int Register, const float *pConstantData, uint32_t DwordCount);
void __stdcall D3DDevice_SetTexture(uint32_t Stage, Resource *pTexture);
void __stdcall D3DDevice_SetPixelShader(uint32_t Handle);
void __stdcall D3DDevice_SetVertexShader(uint32_t Handle);
HRESULT __stdcall Direct3D_CreateDevice(uint32_t Adapter, uint32_t DeviceType, uint32_t hFocusWindow, uint32_t BehaviorFlags,
                                        PresentParameters *pp, uint8_t **ppDevice);
HRESULT __stdcall D3DDevice_Reset(PresentParameters *pp);
Surface *__stdcall D3D_CreateSurface2(uint32_t Width, uint32_t Height, uint32_t Usage, uint32_t Format);
void __stdcall D3DDevice_DrawIndexedVertices(uint32_t PrimitiveType, uint32_t VertexCount, const uint16_t *pIndexData);
void __stdcall D3DDevice_SetStreamSource(uint32_t StreamNumber, VertexBuffer *pStreamData, uint32_t Stride);
Resource *__stdcall D3DDevice_CreateTexture2(uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t Levels, uint32_t Usage,
                                             uint32_t Format, uint32_t ResourceType);
Surface *__stdcall D3DTexture_GetSurfaceLevel2(PixelContainer *pThis, uint32_t Level);
Surface *__stdcall D3DDevice_GetBackBuffer2(int32_t index);
Surface *__stdcall D3DDevice_GetRenderTarget2();
Surface *__stdcall D3DDevice_GetDepthStencilSurface2();
uint32_t __stdcall D3DDevice_Swap(uint32_t Flags);
uint32_t *vis_report(uint32_t Index); // a visibility test's report (16 bytes: time, pixels, status; status -1: not there yet)

} // namespace xd3d
