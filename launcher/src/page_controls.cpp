#include "painter.h"

namespace launcher {

// Controls: keys pressed into the Xbox pad, and the PC pads' buttons remapped (hayabusa.ini kb_*, padmap_*, or with two
// keyboard players kp1_* / kp2_*, pad1_* .. pad4_*); with a port for each pad, whose each is (pad_ports, pad_swap). The
// game program's input/padkeys.cpp, ports.cpp. Saved like the other settings pages. Each pad page lists the controllers connected now, live.
void Painter::controls_page()
{
    D2D1_RECT_F c;
    const int pad = pad_tab(), kbs = kb_tabs();
    const bool ports = game().pad_ports, two = game().two_boards;
    settings_page(Str::NavControls, pad >= 0 ? Str::PadCard : Str::KeyboardCard, pad >= 0 ? 8 : 10, &c);
    std::vector<std::wstring> tabs;
    if (two) {
        tabs = {S(Str::TabPlayer1), S(Str::TabPlayer2)};
        for (int p = 1; p <= kPadPlayers; p++) {
            wchar_t b[64];
            swprintf(b, 64, S(Str::TabPad), p);
            tabs.push_back(b);
        }
    } else {
        tabs = {S(Str::KeyboardCard), S(Str::PadCard)};
    }
    const float tw = two ? 88.0f : 110.0f;
    segmented(kHitCtlTab, c.right - 26 - (int)tabs.size() * tw - 18, c.top + 12, tabs, g.ctl_tab, [](int i) { g.ctl_tab = i; }, tw);
    const float top = c.top + 52, rh = 32;
    if (pad < 0) {
        const int player = g.ctl_tab;
        for (int i = 0; i < padlayout::kInputs; i++) {
            int col = i < 12 ? 0 : 1, row = i % 12;
            float x = c.left + 26 + col * 390, y = top + row * rh;
            text(S((Str)((int)Str::InA + i)), {x, y, x + 150, y + 28}, 13, kAsh, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                 DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
            for (int s = 0; s < 2; s++) {
                D2D1_RECT_F r = {x + 160 + s * 92, y + 1, x + 160 + s * 92 + 84, y + 27};
                int id = kHitKey + i * 2 + s;
                bool cap = g.capture == i * 2 + s, hov = g.hover == id;
                g_hits.push_back({id, r, [id] {
                                      g.capture = id - kHitKey; // waits for a key
                                      SetFocus(g.hwnd);
                                  }});
                fill(r, cap ? kBlood : hov ? kInk3 : kInk, cap ? 0.3f : 0.9f, 3);
                stroke(r, cap || hov ? kGold : kInk3, 1.0f, 3);
                uint16_t k = kb_key(player, i, s);
                text(cap ? S(Str::PressKey) : k ? keys::display(k) : L"—", r, 12.5f, cap ? kGold : k ? kBone : kAsh,
                     k || cap ? 1.0f : 0.5f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_CENTER, 0.0f, true);
            }
        }
        text(S(Str::KeyHint), {c.left, c.bottom + 8, c.right, c.bottom + 30}, 12, kAsh, 0.8f);
        return;
    }
    std::vector<ListRow> sources;
    for (int b = 0; b < padlayout::kButtons; b++) sources.push_back({S((Str)((int)Str::InA + b))});
    for (int i = padlayout::kButtons - 1; i >= 0; i--) { // drawn bottom up: an open list lies over the rows below it
        int col = i < 6 ? 0 : 1, row = i % 6;
        float x = c.left + 26 + col * 390, y = top + row * 52;
        int src = pad_source(pad, i);
        text(S((Str)((int)Str::InA + i)), {x, y, x + 150, y + 30}, 13, src != i ? kGold : kAsh); // gold: not its own button
        drop_list(kHitPadMap + i * 16, x + 160, y - 1, {200, 200, 0, 0}, sources[src], sources, src, L"", [pad, i](int row) {
            if (row >= 0 && row < padlayout::kButtons) pad_source_set(pad, i, row);
        });
        if (src != i) text(S(Str::PadChanged), {x + 160, y + 32, x + 370, y + 50}, 11.5f, kGold, 0.9f);
    }
    const bool one = ports && game_ini("pad_ports") == "0"; // every pad is player 1's: the other players' pages do nothing
    const bool off = one && pad > 0;
    wchar_t hint[512];
    if (!two) wcscpy_s(hint, S(Str::PadHint));
    else if (off) swprintf(hint, 512, S(Str::PadHintOff), pad + 1);
    else swprintf(hint, 512, S(Str::PadHintPlayer), pad + 1, pad + 1);
    text(hint, {c.left, c.bottom + 8, c.right, c.bottom + 30}, 12, off ? kGold : kAsh, 0.9f);

    // the controllers connected now, whose they are; the buttons held light up (with ports: who is who, and the swap)
    const int rows = std::max<int>(1, (int)g.pads.size());
    const float head = ports ? 42.0f : 0.0f;
    const bool unknown = !g.pads.empty() && !g.pads.back().known; // they are listed last
    D2D1_RECT_F c2 = {c.left, c.bottom + 36, c.right, c.bottom + 36 + 50 + head + rows * 36 + 10 + (unknown ? 40 : 0)};
    const float y2 = ports ? card(c2, S(Str::PortsCard), help_id(Str::PortsCard)) : card(c2, S(Str::PadsNow));
    if (ports) {
        segmented(kHitPadPorts, c2.left + 26, y2, {S(Str::PortsEach), S(Str::PortsOne)}, one ? 1 : 0,
                  [](int i) { game_ini_set("pad_ports", i ? "0" : "1"); }, 170);
        const bool swapped = game_ini("pad_swap") == "1";
        D2D1_RECT_F sw = {c2.right - 26 - 190, y2, c2.right - 26, y2 + 30};
        button(kHitPadSwap, sw, S(swapped ? Str::PadSwapped : Str::PadSwap), false,
               [] { game_ini_set("pad_swap", game_ini("pad_swap") == "1" ? "0" : "1"); }, !one);
        if (swapped && !one) stroke(sw, kGold, 0.9f);
    }
    float py = y2 + head;
    if (g.pads.empty()) text(S(Str::PadsNone), {c2.left + 26, py, c2.right - 26, py + 30}, 13, kAsh, 0.8f);
    for (const pads::Pad &p : g.pads) {
        D2D1_RECT_F badge = {c2.left + 26, py + 3, c2.left + 26 + 52, py + 29};
        const bool on = p.held != 0;
        fill(badge, on ? kBlood : kInk3, on ? 1.0f : 0.8f, 4);
        if (two && p.player == pad + 1) stroke(badge, kGold, 1.0f, 4); // the page's player
        text(p.player ? std::to_wstring(p.player) + L"P" : L"—", badge, 13.5f, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD, L"Segoe UI",
             DWRITE_TEXT_ALIGNMENT_CENTER);
        std::wstring name = p.name;
        if (p.xbox) name = std::wstring(S(Str::PadXbox)) + L" " + std::to_wstring(p.number);
        if (!p.player && p.known) name += std::wstring(L"  \x00B7  ") + S(Str::PadExtra);
        text(name, {badge.right + 14, py, c2.left + 440, py + 32}, 13.5f, kBone, 1.0f, on ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
             nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        std::wstring held;
        for (int i = 0; i < 16; i++)
            if (p.held >> i & 1) held += (held.empty() ? L"" : L"  +  ") + std::wstring(S((Str)((int)Str::InA + i)));
        if (held.empty() && on) held = S(Str::PadStick);
        if (held.empty()) held = S(p.known ? Str::PadTry : Str::PadUnknown);
        text(held, {c2.left + 450, py, c2.right - 26, py + 32}, 12.5f, on || !p.known ? kGold : kAsh,
             on || !p.known ? 1.0f : 0.6f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_TRAILING, 0.0f, true);
        py += 36;
    }
    if (unknown) text(S(Str::PadUnknownNote), {c2.left + 26, py + 2, c2.right - 26, py + 40}, 12, kAsh, 0.9f);
}

} // namespace launcher
