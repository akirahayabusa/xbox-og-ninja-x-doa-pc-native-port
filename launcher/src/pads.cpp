#include "pads.h"

#include "common.h" // pad_shim
#include "input/ports.h"
#include "input/sdlpad.h"

#include <algorithm>

PadReaderConfig g_cfg;
void logf(const char *, ...) {}
namespace game_cpu {
void leave() {} // the launcher has no game CPU to keep off
} // namespace game_cpu

namespace pads {
namespace {

std::wstring wide(const std::string &s)
{
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
    if (!w.empty()) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
    return w;
}

struct XGamepad { // XINPUT_GAMEPAD, XINPUT_STATE
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
struct XState {
    DWORD packet;
    XGamepad pad;
};
typedef DWORD(WINAPI *GetState)(DWORD, XState *);
GetState g_get;
uint32_t g_xinput;       // slots with a pad
ULONGLONG g_probed;

uint32_t held_of(uint16_t buttons, uint8_t lt, uint8_t rt, int lx, int ly, int rx, int ry)
{
    // the Controls page's inputs (shared/padlayout.h): A B X Y Black White LT RT Start Back LThumb RThumb, the D-pad up down left right
    static const uint16_t kBits[16] = {0x1000, 0x2000, 0x4000, 0x8000, 0x0200, 0x0100, 0, 0, 0x10, 0x20, 0x40, 0x80, 0x1, 0x2, 0x4, 0x8};
    uint32_t h = 0;
    for (int i = 0; i < 16; i++)
        if (buttons & kBits[i]) h |= 1u << i;
    if (lt > 30) h |= 1u << 6;
    if (rt > 30) h |= 1u << 7;
    const int pushed = 16000; // half way
    if (std::max({abs(lx), abs(ly), abs(rx), abs(ry)}) > pushed) h |= kStick;
    return h;
}

} // namespace

void start(int virtual_pads, int virtual_unknown)
{
    static bool started;
    if (started) return;
    started = true;
    HMODULE m = LoadLibraryW(L"xinput1_4.dll");
    if (!m) m = LoadLibraryW(L"xinput9_1_0.dll");
    if (m) g_get = (GetState)GetProcAddress(m, "XInputGetState");
    sdlpad::start(virtual_pads, virtual_unknown);
}

std::vector<Pad> poll(bool each, bool swap)
{
    XState x[ports::kXInput] = {};
    const ULONGLONG now = GetTickCount64();
    const bool probe = !g_probed || now - g_probed > 1000; // empty slots are slow to ask: once a second
    if (probe) g_probed = now;
    for (DWORD i = 0; g_get && i < (DWORD)ports::kXInput; i++) {
        if (!(g_xinput >> i & 1) && !probe) continue;
        if (g_get(i, &x[i]) == ERROR_SUCCESS) g_xinput |= 1u << i;
        else g_xinput &= ~(1u << i);
    }
    const uint32_t present = g_xinput | sdlpad::present() << ports::kXInput;
    ports::update(0); // from nothing, as a game started now would: not in the order they were plugged in while this is open
    ports::update(present, each, swap);
    std::vector<Pad> v;
    for (int s = 0; s < ports::kSources; s++) {
        if (!(present >> s & 1)) continue;
        Pad p = {ports::port_of(s) + 1, s < ports::kXInput, s + 1, L"", true, 0};
        if (p.xbox) {
            const XGamepad &g = x[s].pad;
            p.held = held_of(g.buttons, g.lt, g.rt, g.lx, g.ly, g.rx, g.ry);
        } else {
            const int slot = s - ports::kXInput;
            sdlpad::State st = {};
            sdlpad::read_slot(slot, st);
            p.held = held_of(st.buttons, st.lt, st.rt, st.lx, st.ly, st.rx, st.ry);
            p.name = wide(sdlpad::name_slot(slot));
            p.number = slot + 1;
        }
        v.push_back(p);
    }
    std::stable_sort(v.begin(), v.end(), [](const Pad &a, const Pad &b) { return (a.player ? a.player : 99) < (b.player ? b.player : 99); });
    for (const std::string &n : sdlpad::unknown()) v.push_back({0, false, 0, wide(n), false, 0});
    return v;
}

void hold_virtual(int pad, uint16_t buttons) { sdlpad::virtual_hold(pad, buttons); }

} // namespace pads
