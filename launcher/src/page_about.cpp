#include "painter.h"

namespace launcher {


// Support: the author's note, then the WeChat Pay and Alipay codes side by side under it
void Painter::support_page()
{
    const float x = kNavW + 56, w = 800;
    text(S(Str::SponsorTitle), {x, 46, x + 700, 98}, 32, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 102, x + 36, 104}, kBlood);
    // the card as tall as its text (Dead or Alive's English runs a paragraph longer than the others), at least 210
    D2D1_RECT_F c = {x, 116, x + w, 326};
    IDWriteTextFormat *fmt = nullptr;
    IDWriteTextLayout *layout = nullptr;
    const wchar_t *t = S(Str::SponsorText);
    if (SUCCEEDED(g.dw->CreateTextFormat(ui_font(), nullptr,
                                         DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14,
                                         g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt))) {
        fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 22, 17);
        DWRITE_TEXT_METRICS m;
        if (SUCCEEDED(g.dw->CreateTextLayout(t, (UINT32)wcslen(t), fmt, w - 52, 2000, &layout)) && SUCCEEDED(layout->GetMetrics(&m)))
            c.bottom = std::max(c.bottom, c.top + 18 + m.height + 14);
    }
    fill(c, kInk, 0.66f);
    stroke(c, kInk3);
    fill({c.left, c.top, c.left + 3, c.bottom}, kGold, 0.8f);
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(kBone, 0.92f), &b);
    if (b && layout) rt->DrawTextLayout({c.left + 26, c.top + 18}, layout, b);
    release(b);
    release(layout);
    release(fmt);
    if (!pay) return;
    const float top = c.bottom + 16, bottom = kH - 16, gap = 40;
    float ws[2] = {}, total = gap;
    for (int i = 0; i < 2; i++)
        if (pay[i]) {
            D2D1_SIZE_F sz = pay[i]->GetSize();
            total += ws[i] = (bottom - top) * sz.width / sz.height;
        }
    float px = x + (w - total) / 2;
    for (int i = 0; i < 2; i++) {
        if (!pay[i]) continue;
        rt->DrawBitmap(pay[i], {px, top, px + ws[i], bottom}, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        px += ws[i] + gap;
    }
}

void Painter::about_page()
{
    const float x = kNavW + 56, w = 800, lx = x + 26, vx = x + 150;
    text(S(Str::NavAbout), {x, 46, x + 700, 98}, 32, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 102, x + 36, 104}, kBlood);
    D2D1_RECT_F c = {x, 116, x + w, 116 + 50 + 72 + 9 * 31 + 6}; // the description: four lines of English
    float y = card(c, S(Str::AboutTitle));
    text(S(Str::AboutDesc), {lx, y, c.right - 20, y + 68}, 13.5f, kBone, 0.92f);
    y += 72;
    auto row = [&](Str label, const std::wstring &v, int link) { // link: kLinks index to open on a click, or -1
        text(S(label), {lx, y, vx - 10, y + 28}, 13.5f, kAsh);
        D2D1_RECT_F r = {vx, y, vx + std::min(c.right - 26 - vx, measure(v, 13.5f, DWRITE_FONT_WEIGHT_NORMAL) + 4), y + 28};
        bool hov = link >= 0 && g.hover == kHitWebsite + link;
        if (link >= 0) g_hits.push_back({kHitWebsite + link, r, [link] { ShellExecuteW(g.hwnd, L"open", kLinks[link], nullptr, nullptr, SW_SHOWNORMAL); }});
        text(v, {vx, y, c.right - 26, y + 28}, 13.5f, link >= 0 ? (hov ? kGold : kBone) : kBone, 1.0f,
             DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        if (link >= 0) fill({r.left, r.bottom - 5, r.right - 4, r.bottom - 4}, hov ? kGold : kAsh, hov ? 1.0f : 0.5f);
        y += 31;
    };
    wchar_t ver[128];
    swprintf(ver, 128, S(Str::AboutVersion), L"" GAME_VERSION, L"" GAME_VERSION);
    row(Str::AboutVersionLabel, ver, -1);
    row(Str::AboutAuthorLabel, L"bilibili \u54C8\u96C5\u5E03\u6492", -1);
    row(Str::AboutSiteLabel, kLinks[0], 0);
    row(Str::AboutSourceLabel, kLinks[1], 1);
    row(Str::AboutGithubLabel, kLinks[2], 2); // every series' sources
    row(Str::AboutDoaSourceLabel, kLinks[3], 3);
    row(Str::AboutBilibiliLabel, kLinks[4], 4);
    row(Str::AboutEmailLabel, L"2682557218@qq.com", 5);
    row(Str::AboutLicenseLabel, S(Str::AboutLicense), -1);
    D2D1_RECT_F c2 = {x, c.bottom + 10, x + w, c.bottom + 10 + 46 + 130}; // five lines of English
    y = card(c2, S(Str::LegalTitle));
    IDWriteTextFormat *fmt = nullptr;
    if (SUCCEEDED(g.dw->CreateTextFormat(ui_font(), nullptr,
                                         DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13,
                                         g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt))) {
        fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 21, 16);
        ID2D1SolidColorBrush *b = nullptr;
        rt->CreateSolidColorBrush(rgb(kBone, 0.85f), &b);
        const wchar_t *s = S(Str::LegalText);
        if (b) rt->DrawText(s, (UINT32)wcslen(s), fmt, {lx, y - 6, c2.right - 26, c2.bottom - 6}, b), b->Release();
        fmt->Release();
    }
}

void Painter::placeholder_page()
{
    const float x = kNavW + 56;
    text(S((Str)((int)Str::NavStart + g.page)), {x, 110, x + 700, 170}, 34, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 176, x + 36, 178}, kBlood);
    text(S(Str::ComingSoon), {x, 196, x + 700, 230}, 15, kAsh);
}

} // namespace launcher
