// The port's own 2D quads (loader/src/d3d/quad_states.h) after every state a game can leave set (d3d/draw.cpp sends
// these): one at a time and all together, the quad must come out the same to the bit, and the device must hold the
// quad's coordinate state (a driver that ignores what is left there would hide it from the picture: the Iris Xe and
// the RTX 3060 did, a UHD Graphics 770 did not; docs/04 section 15).
#include <windows.h>
#include "d3d/quad_states.h"

#include <d3dcompiler.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
constexpr int kSize = 64;
IDirect3DDevice9 *d;
IDirect3DTexture9 *g_picture;
IDirect3DPixelShader9 *g_ps;
IDirect3DSurface9 *g_target, *g_read;

DWORD f2u(float f)
{
    DWORD v;
    memcpy(&v, &f, 4);
    return v;
}

struct Left {
    enum Kind { Render, Stage, Sampler } kind;
    DWORD state, value;
    const char *name;
};
#define RS(s, v) {Left::Render, s, (DWORD)(v), #s}
#define TS(s, v) {Left::Stage, s, (DWORD)(v), #s}
#define SS(s, v) {Left::Sampler, s, (DWORD)(v), #s}
const Left kLeft[] = {
    TS(D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION),
    TS(D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_PROJECTED | D3DTTFF_COUNT3),
    RS(D3DRS_LIGHTING, TRUE), RS(D3DRS_SPECULARENABLE, TRUE), RS(D3DRS_VERTEXBLEND, D3DVBF_3WEIGHTS),
    RS(D3DRS_POINTSPRITEENABLE, TRUE), RS(D3DRS_FILLMODE, D3DFILL_WIREFRAME), RS(D3DRS_SHADEMODE, D3DSHADE_FLAT),
    RS(D3DRS_CULLMODE, D3DCULL_CW), RS(D3DRS_CULLMODE, D3DCULL_CCW), RS(D3DRS_SCISSORTESTENABLE, TRUE),
    RS(D3DRS_MULTISAMPLEANTIALIAS, FALSE), RS(D3DRS_DEPTHBIAS, f2u(0.5f)), RS(D3DRS_SLOPESCALEDEPTHBIAS, f2u(4.0f)),
    RS(D3DRS_ZENABLE, TRUE), RS(D3DRS_ZWRITEENABLE, TRUE), RS(D3DRS_ZFUNC, D3DCMP_NEVER), RS(D3DRS_STENCILENABLE, TRUE),
    RS(D3DRS_ALPHATESTENABLE, TRUE), RS(D3DRS_ALPHABLENDENABLE, TRUE), RS(D3DRS_FOGENABLE, TRUE),
    RS(D3DRS_DITHERENABLE, TRUE), RS(D3DRS_SRGBWRITEENABLE, TRUE), RS(D3DRS_COLORWRITEENABLE, 1),
    SS(D3DSAMP_MIPMAPLODBIAS, f2u(-16.0f)), SS(D3DSAMP_MAXMIPLEVEL, 2), SS(D3DSAMP_MIPFILTER, D3DTEXF_LINEAR),
    SS(D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC), SS(D3DSAMP_ADDRESSU, D3DTADDRESS_BORDER),
    SS(D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR), SS(D3DSAMP_SRGBTEXTURE, TRUE),
};

void set_left(const Left &l)
{
    if (l.kind == Left::Render) d->SetRenderState((D3DRENDERSTATETYPE)l.state, l.value);
    for (DWORD i = 0; i < 4 && l.kind != Left::Render; i++) {
        if (l.kind == Left::Stage) d->SetTextureStageState(i, (D3DTEXTURESTAGESTATETYPE)l.state, l.value | (l.state == D3DTSS_TEXCOORDINDEX ? i : 0));
        else d->SetSamplerState(i, (D3DSAMPLERSTATETYPE)l.state, l.value);
    }
}

// What the target holds after the quad; own: with set_quad_states (without: how the state left shows, or not)
std::vector<uint32_t> drawn(bool own)
{
    d->SetRenderTarget(0, g_target); // also the viewport
    RECT scissor = {8, 8, 24, 24};
    d->SetScissorRect(&scissor);
    d->ColorFill(g_target, nullptr, 0xFF123456);
    if (own) host3d::set_quad_states(d, 1);
    d->SetVertexShader(nullptr);
    d->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    d->SetPixelShader(g_ps);
    d->SetTexture(0, g_picture);
    const float e = kSize - 0.5f;
    const float q[4][6] = {{-0.5f, -0.5f, 0, 1, 0, 0}, {e, -0.5f, 0, 1, 1, 0}, {-0.5f, e, 0, 1, 0, 1}, {e, e, 0, 1, 1, 1}};
    d->BeginScene();
    d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof q[0]);
    d->EndScene();
    std::vector<uint32_t> out(kSize * kSize);
    D3DLOCKED_RECT lr;
    if (FAILED(d->GetRenderTargetData(g_target, g_read)) || FAILED(g_read->LockRect(&lr, nullptr, D3DLOCK_READONLY))) return {};
    for (int y = 0; y < kSize; y++) memcpy(&out[y * kSize], (const uint8_t *)lr.pBits + y * lr.Pitch, kSize * 4);
    g_read->UnlockRect();
    return out;
}

bool make_objects()
{
    IDirect3DTexture9 *sys = nullptr;
    if (FAILED(d->CreateTexture(kSize, kSize, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &sys, nullptr)) ||
        FAILED(d->CreateTexture(kSize, kSize, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &g_picture, nullptr)))
        return false;
    for (DWORD l = 0; l < sys->GetLevelCount(); l++) { // every pixel another colour; the smaller levels none of them
        D3DLOCKED_RECT lr;
        sys->LockRect(l, &lr, nullptr, 0);
        for (int y = 0; y < kSize >> l; y++)
            for (int x = 0; x < kSize >> l; x++)
                ((uint32_t *)((uint8_t *)lr.pBits + y * lr.Pitch))[x] = l ? 0xFFFF00FF : (uint32_t)(x * 4) << 24 | x * 3 << 16 | y * 3 << 8 | (x ^ y);
        sys->UnlockRect(l);
    }
    d->UpdateTexture(sys, g_picture);
    sys->Release();
    const char kPS[] = "sampler2D s : register(s0); float4 main(float2 uv : TEXCOORD0) : COLOR0 { return tex2D(s, uv); }";
    ID3DBlob *code = nullptr;
    if (FAILED(D3DCompile(kPS, sizeof kPS - 1, nullptr, nullptr, nullptr, "main", "ps_2_0", 0, 0, &code, nullptr))) return false;
    d->CreatePixelShader((const DWORD *)code->GetBufferPointer(), &g_ps);
    code->Release();
    return g_ps && SUCCEEDED(d->CreateRenderTarget(kSize, kSize, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_target, nullptr)) &&
           SUCCEEDED(d->CreateOffscreenPlainSurface(kSize, kSize, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &g_read, nullptr));
}
} // namespace

int main()
{
    IDirect3D9 *d3d = Direct3DCreate9(D3D_SDK_VERSION);
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferWidth = pp.BackBufferHeight = kSize;
    pp.EnableAutoDepthStencil = TRUE;
    pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    HWND w = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, kSize, kSize, nullptr, nullptr, nullptr, nullptr);
    if (!d3d || FAILED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, w, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &d)) ||
        !make_objects()) {
        printf("quad states: no Direct3D 9 device here, not tested\n");
        return 0;
    }
    D3DADAPTER_IDENTIFIER9 id = {};
    d3d->GetAdapterIdentifier(0, 0, &id);
    IDirect3DStateBlock9 *clean = nullptr;
    d->CreateStateBlock(D3DSBT_ALL, &clean);
    const std::vector<uint32_t> want = drawn(true);
    int wrong = 0, checks = 0, visible = 0;
    auto check = [&](bool ok, const char *what, const char *state) {
        checks++;
        if (!ok) wrong++, printf("  WRONG: %s after %s\n", what, state);
    };
    check(want.size() == kSize * kSize && want[5 * kSize + 7] == (28u << 24 | 21 << 16 | 15 << 8 | 2), "the picture", "a new device");
    auto one = [&](const char *name, auto set) {
        clean->Apply();
        set();
        visible += drawn(false) != want;
        clean->Apply();
        set();
        check(drawn(true) == want, "another picture", name);
        for (DWORD i = 0; i < 4; i++) {
            DWORD source = 1, flags = 1;
            d->GetTextureStageState(i, D3DTSS_TEXCOORDINDEX, &source);
            d->GetTextureStageState(i, D3DTSS_TEXTURETRANSFORMFLAGS, &flags);
            check(source == 0 && flags == D3DTTFF_DISABLE, "coordinates generated or transformed", name);
        }
    };
    for (const Left &l : kLeft) one(l.name, [&] { set_left(l); });
    one("all of them", [&] { for (const Left &l : kLeft) set_left(l); });
    printf("quad states on %s: %d wrong of %d; %d of the states left show without set_quad_states\n", id.Description, wrong, checks, visible);
    return wrong != 0;
}
