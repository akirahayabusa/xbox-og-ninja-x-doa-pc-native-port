#pragma once
// The device state of the port's own 2D quads (the full-screen passes, d3d/device.cpp; the performance panel,
// d3d/perfhud.cpp): D3DFVF_XYZRHW | D3DFVF_TEX1 vertices through a pixel shader that reads TEXCOORD0, opaque, on every
// pixel they cover. All of it is set here, so nothing of the game's last draw reaches them. They used to set what had
// mattered so far and inherited the rest: Dead or Alive 2 Ultimate's burning opera ends a frame with projected,
// generated texture coordinates, and a UHD Graphics 770 applied them to the pass that puts the picture in the window
// (docs/04 section 15). A state the port starts sending to the host belongs here too, and in tests/quad_states_test.cpp.
#include <d3d9.h>

namespace host3d {

// samplers: the stages the pixel shader reads (0 .. samplers-1), each point-sampled at the top level and clamped. The
// caller restores the state afterwards, and sets after this what it wants otherwise (blending, depth, filters).
inline void set_quad_states(IDirect3DDevice9 *d, DWORD samplers)
{
    d->SetVertexShader(nullptr);
    d->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    static const struct {
        D3DRENDERSTATETYPE state;
        DWORD value;
    } kStates[] = {
        // the vertex pipeline: these vertices are already transformed, but a driver need not ignore what it is told
        {D3DRS_LIGHTING, FALSE},
        {D3DRS_SPECULARENABLE, FALSE},
        {D3DRS_VERTEXBLEND, D3DVBF_DISABLE},
        {D3DRS_CLIPPLANEENABLE, 0},
        {D3DRS_POINTSPRITEENABLE, FALSE},
        // the rasterizer
        {D3DRS_FILLMODE, D3DFILL_SOLID},
        {D3DRS_SHADEMODE, D3DSHADE_GOURAUD},
        {D3DRS_CULLMODE, D3DCULL_NONE},
        {D3DRS_SCISSORTESTENABLE, FALSE},
        {D3DRS_MULTISAMPLEANTIALIAS, TRUE},
        {D3DRS_DEPTHBIAS, 0},
        {D3DRS_SLOPESCALEDEPTHBIAS, 0},
        // the output
        {D3DRS_ZENABLE, FALSE},
        {D3DRS_ZWRITEENABLE, FALSE},
        {D3DRS_ZFUNC, D3DCMP_ALWAYS},
        {D3DRS_STENCILENABLE, FALSE},
        {D3DRS_ALPHATESTENABLE, FALSE},
        {D3DRS_ALPHABLENDENABLE, FALSE},
        {D3DRS_SEPARATEALPHABLENDENABLE, FALSE},
        {D3DRS_FOGENABLE, FALSE},
        {D3DRS_DITHERENABLE, FALSE},
        {D3DRS_SRGBWRITEENABLE, FALSE},
        {D3DRS_COLORWRITEENABLE, 0xF},
    };
    for (const auto &s : kStates) d->SetRenderState(s.state, s.value);
    for (DWORD i = 0; i < 4; i++) { // the vertices' one set of coordinates, as it is
        d->SetTextureStageState(i, D3DTSS_TEXCOORDINDEX, 0);
        d->SetTextureStageState(i, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    }
    for (DWORD i = 0; i < samplers; i++) {
        d->SetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        d->SetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        d->SetSamplerState(i, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        d->SetSamplerState(i, D3DSAMP_MIPMAPLODBIAS, 0);
        d->SetSamplerState(i, D3DSAMP_MAXMIPLEVEL, 0);
        d->SetSamplerState(i, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        d->SetSamplerState(i, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        d->SetSamplerState(i, D3DSAMP_SRGBTEXTURE, FALSE);
    }
}

} // namespace host3d
