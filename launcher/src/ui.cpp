#include "painter.h"
#include "music_cache.h"

namespace launcher {

App g;
std::vector<Hit> g_hits;
std::vector<Tip> g_tips;
std::vector<std::wstring> g_overflow;
std::map<std::string, std::map<std::string, std::string>> g_pending; // section -> hayabusa.ini key -> value not saved yet

// The icon font: Segoe Fluent Icons comes with Windows 11 only. Windows 10 has the same icons at the same code points in
// Segoe MDL2 Assets; without it the menu's icons were boxes there (players, 2026-10-24).
// Under Wine neither may be there (Batocera: every menu icon a box, 2026-11-18): then the icons are left out (nullptr).
const wchar_t *g_icon_font; // --mdl2 (with --snap): Segoe MDL2 Assets, as on Windows 10
bool g_fonts_basic;         // --fonts-basic (with --snap): as without a Chinese or an icon font (Wine on Linux)

// The Chinese text's font: Microsoft YaHei UI on Windows. Wine on Linux has none of Windows' fonts and Chinese came out as
// boxes (Batocera, 2026-11-18): then a Chinese font the system has (Noto / Source Han / WenQuanYi, installed in Linux or
// copied into the Wine prefix's Fonts), else any family with Chinese characters; none, and the launcher is in English.
std::wstring g_zh_family;

// The website's palette (:root of akirahayabusa.github.io/ngb-hurricane-patch)
D2D1_COLOR_F rgb(uint32_t v, float a) { return D2D1::ColorF(v, a); }

bool inside(const D2D1_RECT_F &r, float x, float y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }

// --- resources --------------------------------------------------------------------------------------------------

IWICBitmapSource *load_jpeg(int id)
{
    if (!id) return nullptr; // a game with no key art of its own (GameInfo::hero 0)
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
    if (!r) return nullptr;
    void *data = LockResource(LoadResource(nullptr, r));
    DWORD size = SizeofResource(nullptr, r);
    IWICStream *stream = nullptr;
    IWICBitmapDecoder *dec = nullptr;
    IWICBitmapFrameDecode *frame = nullptr;
    IWICFormatConverter *conv = nullptr;
    IWICBitmapSource *out = nullptr;
    if (SUCCEEDED(g.wic->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromMemory((BYTE *)data, size)) &&
        SUCCEEDED(g.wic->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &dec)) &&
        SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(g.wic->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                   WICBitmapPaletteTypeMedianCut))) {
        IWICBitmap *bmp = nullptr; // decode now: the resource stream is only read once
        if (SUCCEEDED(g.wic->CreateBitmapFromSource(conv, WICBitmapCacheOnLoad, &bmp))) out = bmp;
    }
    release(conv);
    release(frame);
    release(dec);
    release(stream);
    return out;
}

bool has_family(const wchar_t *name)
{
    IDWriteFontCollection *fc = nullptr;
    UINT32 index = 0;
    BOOL found = FALSE;
    bool ok = g.dw && SUCCEEDED(g.dw->GetSystemFontCollection(&fc, FALSE)) && SUCCEEDED(fc->FindFamilyName(name, &index, &found)) && found;
    if (fc) fc->Release();
    return ok;
}

const wchar_t *icon_font()
{
    static bool chosen;
    if (!chosen) {
        chosen = true;
        if (g_fonts_basic) g_icon_font = nullptr;
        else if (!g_icon_font)
            g_icon_font = has_family(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons"
                          : has_family(L"Segoe MDL2 Assets") ? L"Segoe MDL2 Assets" : nullptr;
    }
    return g_icon_font;
}
const wchar_t *zh_font()
{
    static bool chosen;
    if (!chosen) {
        chosen = true;
        static const wchar_t *const kKnown[] = {L"Microsoft YaHei UI", L"Microsoft YaHei", L"SimHei", L"SimSun", L"Noto Sans CJK SC",
                                               L"Noto Sans SC", L"Source Han Sans SC", L"Source Han Sans CN", L"WenQuanYi Micro Hei",
                                               L"WenQuanYi Zen Hei", L"Droid Sans Fallback", L"AR PL UMing CN"};
        if (!g_fonts_basic)
            for (const wchar_t *f : kKnown)
                if (has_family(f)) {
                    g_zh_family = f;
                    break;
                }
        IDWriteFontCollection *fc = nullptr;
        if (!g_fonts_basic && g_zh_family.empty() && g.dw && SUCCEEDED(g.dw->GetSystemFontCollection(&fc, FALSE))) {
            for (UINT32 i = 0, n = fc->GetFontFamilyCount(); i < n && g_zh_family.empty(); i++) {
                IDWriteFontFamily *fam = nullptr;
                IDWriteFont *font = nullptr;
                BOOL a = FALSE, b = FALSE;
                if (SUCCEEDED(fc->GetFontFamily(i, &fam)) && SUCCEEDED(fam->GetFont(0, &font)) && SUCCEEDED(font->HasCharacter(0x5FCD, &a)) &&
                    SUCCEEDED(font->HasCharacter(0x6587, &b)) && a && b) {
                    IDWriteLocalizedStrings *names = nullptr;
                    wchar_t name[128];
                    if (SUCCEEDED(fam->GetFamilyNames(&names)) && SUCCEEDED(names->GetString(0, name, 128))) g_zh_family = name;
                    if (names) names->Release();
                }
                if (font) font->Release();
                if (fam) fam->Release();
            }
        }
        if (fc) fc->Release();
    }
    return g_zh_family.empty() ? nullptr : g_zh_family.c_str();
}
// The page title: YaHei UI in both languages on Windows (as before); without a Chinese font, Segoe UI
const wchar_t *title_font() { return zh_font() ? zh_font() : L"Segoe UI"; }
// The text font of the language shown
const wchar_t *ui_font()
{
    const wchar_t *zh = g_lang == Lang::Zh ? zh_font() : nullptr;
    return zh ? zh : L"Segoe UI";
}

ID2D1Bitmap *to_bitmap(ID2D1RenderTarget *rt, IWICBitmapSource *src)
{
    ID2D1Bitmap *b = nullptr;
    if (src) rt->CreateBitmapFromWicBitmap(src, nullptr, &b);
    return b;
}

void paint()
{
    if (!g.rt) {
        RECT rc;
        GetClientRect(g.hwnd, &rc);
        if (FAILED(g.d2d->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),
                                                 D2D1::HwndRenderTargetProperties(g.hwnd, D2D1::SizeU(rc.right, rc.bottom)), &g.rt)))
            return;
        float dpi = (float)GetDpiForWindow(g.hwnd);
        g.rt->SetDpi(dpi, dpi);
        g.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    static ID2D1Bitmap *hero[kGameCount], *texture, *pay[2];
    static ID2D1RenderTarget *made_for;
    if (made_for != g.rt) {
        for (auto &b : hero) release(b);
        release(texture);
        for (auto &b : pay) release(b);
        for (int i = 0; i < kGameCount; i++) hero[i] = to_bitmap(g.rt, g.hero_src[i]);
        texture = to_bitmap(g.rt, g.texture_src);
        for (int i = 0; i < 2; i++) pay[i] = to_bitmap(g.rt, g.pay_src[i]);
        made_for = g.rt;
    }
    g.rt->BeginDraw();
    Painter p{g.rt, hero[g.module], texture, pay}; // none: the series' name over stripes (Painter::background)
    p.draw();
    if (g.rt->EndDraw() == D2DERR_RECREATE_TARGET) {
        for (auto &b : hero) release(b);
        release(texture);
        for (auto &b : pay) release(b);
        release(g.rt);
        made_for = nullptr;
    }
}

int hit_at(float x, float y)
{
    for (auto it = g_hits.rbegin(); it != g_hits.rend(); ++it)
        if (inside(it->r, x, y)) return it->id;
    return -1;
}

// The window's title: the product and the game shown (docs/37 §16), in the language chosen
std::wstring window_title() { return std::wstring(S(Str::WindowTitle)) + L" \x2014 " + S(game().name); }
void update_title()
{
    if (g.hwnd) SetWindowTextW(g.hwnd, window_title().c_str());
}

void open_list(int id)
{
    g.list_open = id;
    g.list_scroll = g.list_scroll_max = 0;
}

void close_list()
{
    g.list_open = 0;
    g.list_scroll = g.list_scroll_max = 0;
}

void show_page(Page p)
{
    if (g.page != p) g.page_scroll = g.scroll_target = 0; // another page opens at its top
    g.page = p;
    if (g.page == kSaves) g.saves_read = false; // read the disk again when the page is opened
    if (g.page == kInstall) g.dlc_read = false; // (the game may have installed its update)
    if (g.page == kOnline) g.audio_read = false; // and the microphones and speakers
    if (g.page == kDisplay && game().soundtracks && !musiclib::busy()) music_refresh(false); // songs added or converted since
}

// A confirmation's yes: what it asked
void ask_yes(int ask)
{
    if (ask == kAskUnsavedStart || ask == kAskUnsavedClose) { // save, then go on
        if (!save_settings_or_say()) return; // not saved: neither starts nor closes over them
        if (ask == kAskUnsavedStart) launch_game();
        else PostMessageW(g.hwnd, WM_CLOSE, 0, 0);
    } else if (ask == kAskRestore || ask == kAskImport || ask == kAskImportFolder || ask == kAskExport || ask == kAskResign ||
               ask == kAskRemoveDup)
        saves_action(ask);
    else if (ask == kAskDelete) delete_image();
    else if (ask == kAskReset) reset_page(g.page);
    else if (ask == kAskUninstall) uninstall_now();
    else if (ask == kAskNewConsole) new_console();
    else if (ask == kAskRebuildConsole) rebuild_console();
    else if (ask == kAskDeleteAccount) delete_account();
    else if (ask == kAskCopy) copy_settings(g.page, g.copy_from, true);
    else if (ask == kAskMigrate) migrate_now();
    else if (ask == kAskCloseInstalling) g.close_anyway = true, PostMessageW(g.hwnd, WM_CLOSE, 0, 0);
    else if (ask == kAskMusicConvert) music_convert_start();
    else if (ask == kAskMusicClose) musiclib::cancel(), g.music_close_anyway = true, PostMessageW(g.hwnd, WM_CLOSE, 0, 0);
    else if (ask == kAskMusicStart) { // the conversion stopped (the game carries it on), then Play as without it
        musiclib::cancel();
        if (unsaved()) g.ask = kAskUnsavedStart;
        else launch_game();
    } else start_install();
}

// The unsaved-settings confirmations' "don't save": the settings as they were, then go on
void ask_alt(int ask)
{
    discard_settings();
    if (ask == kAskUnsavedStart) launch_game();
    else PostMessageW(g.hwnd, WM_CLOSE, 0, 0);
}

void set_lang(Lang l)
{
    if (l == Lang::Zh && !zh_font()) return; // no Chinese font (Wine on Linux): the launcher stays in English
    g_lang = l;
    ini_set(L"lang", l == Lang::Zh ? L"zh" : L"en");
    g.online_for.clear(); // what the game program answers is in this language too (loader player_text)
    update_title();
}

// A dragged slider follows the mouse: x (in DIPs) over its track, in 0.05 steps
void drag_to(float x)
{
    for (const Hit &hit : g_hits)
        if (hit.id == g.drag) {
            float left = hit.r.left + 10, t = (x - left) / kSliderW;
            float v = kSliderMin + std::min(1.0f, std::max(0.0f, t)) * (kSliderMax - kSliderMin);
            g.drag_value = std::round(v * 20.0f) / 20.0f;
            InvalidateRect(g.hwnd, nullptr, FALSE);
            return;
        }
}

void Painter::text(const std::wstring &s, D2D1_RECT_F r, float size, uint32_t color, float alpha,
          DWRITE_FONT_WEIGHT weight, const wchar_t *family,
          DWRITE_TEXT_ALIGNMENT align, float spacing, bool one_line)
{
    IDWriteTextFormat *fmt = nullptr;
    if (!family) family = ui_font();
    if (FAILED(g.dw->CreateTextFormat(family, nullptr, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size,
                                      g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt)))
        return;
    fmt->SetTextAlignment(align);
    fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    fmt->SetWordWrapping(one_line ? DWRITE_WORD_WRAPPING_NO_WRAP : DWRITE_WORD_WRAPPING_WRAP);
    IDWriteInlineObject *dots = nullptr; // one line: what does not fit ends in an ellipsis
    if (one_line && SUCCEEDED(g.dw->CreateEllipsisTrimmingSign(fmt, &dots))) {
        DWRITE_TRIMMING t = {DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        fmt->SetTrimming(&t, dots);
    }
    IDWriteTextLayout *layout = nullptr;
    if (one_line && !s.empty()) { // cut short? (laid out without the ellipsis, wider than its place): its tip
        IDWriteTextLayout *whole = nullptr;
        fmt->SetTrimming(&kNoTrim, nullptr);
        DWRITE_TEXT_METRICS m;
        if (SUCCEEDED(g.dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 100000.0f, r.bottom - r.top, &whole)) &&
            SUCCEEDED(whole->GetMetrics(&m)) && m.width > r.right - r.left + 0.5f) {
            D2D1_MATRIX_3X2_F t;
            rt->GetTransform(&t); // the page's scroll: tips are kept where they are on the window
            D2D1_RECT_F w = {r.left + t._31, std::max(r.top + t._32, 0.0f), r.right + t._31, std::min(r.bottom + t._32, kH)};
            if (w.bottom > w.top) g_tips.push_back({w, s});
            if (g_note_overflow) g_overflow.push_back(L"cut short: " + s);
        }
        release(whole);
        if (dots) {
            DWRITE_TRIMMING tr = {DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
            fmt->SetTrimming(&tr, dots);
        }
    }
    if (SUCCEEDED(g.dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, r.right - r.left, r.bottom - r.top, &layout))) {
        if (spacing != 0.0f) {
            IDWriteTextLayout1 *l1 = nullptr;
            if (SUCCEEDED(layout->QueryInterface(__uuidof(IDWriteTextLayout1), (void **)&l1))) {
                l1->SetCharacterSpacing(0, spacing, 0, {0, (UINT32)s.size()});
                l1->Release();
            }
        }
        ID2D1SolidColorBrush *b = nullptr;
        rt->CreateSolidColorBrush(rgb(color, alpha), &b);
        if (b) {
            rt->DrawTextLayout({r.left, r.top}, layout, b, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            b->Release();
        }
        DWRITE_TEXT_METRICS m;
        if (!s.empty() && SUCCEEDED(layout->GetMetrics(&m))) {
            if (measuring) content_bottom = std::max(content_bottom, r.top + m.top + m.height);
            if (g_note_overflow && m.height > r.bottom - r.top + 3) g_overflow.push_back(L"over by " + std::to_wstring((int)(m.height - (r.bottom - r.top))) + L": " + s);
        }
        layout->Release();
    }
    release(dots);
    fmt->Release();
}

void Painter::fill(D2D1_RECT_F r, uint32_t color, float alpha, float radius)
{
    if (measuring) content_bottom = std::max(content_bottom, r.bottom);
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(color, alpha), &b);
    if (!b) return;
    if (radius > 0) rt->FillRoundedRectangle({r, radius, radius}, b);
    else rt->FillRectangle(r, b);
    b->Release();
}

void Painter::stroke(D2D1_RECT_F r, uint32_t color, float alpha, float radius, float width)
{
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(color, alpha), &b);
    if (!b) return;
    if (radius > 0) rt->DrawRoundedRectangle({r, radius, radius}, b, width);
    else rt->DrawRectangle(r, b, width);
    b->Release();
}

// A linear gradient from (x0,y0) colour a to (x1,y1) colour b over rect r
void Painter::gradient(D2D1_RECT_F r, D2D1_POINT_2F p0, D2D1_COLOR_F a, D2D1_POINT_2F p1, D2D1_COLOR_F b)
{
    D2D1_GRADIENT_STOP stops[2] = {{0.0f, a}, {1.0f, b}};
    ID2D1GradientStopCollection *coll = nullptr;
    ID2D1LinearGradientBrush *br = nullptr;
    if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 2, &coll)) &&
        SUCCEEDED(rt->CreateLinearGradientBrush({p0, p1}, coll, &br)))
        rt->FillRectangle(r, br);
    release(br);
    release(coll);
}

void Painter::background()
{
    rt->Clear(rgb(kInk));
    if (texture) { // the website's body texture, tiled, under its dark veil (rgba(11,10,13,.80 -> .92))
        ID2D1BitmapBrush *bb = nullptr;
        D2D1_BITMAP_BRUSH_PROPERTIES bp = {D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR};
        if (SUCCEEDED(rt->CreateBitmapBrush(texture, bp, &bb))) {
            rt->FillRectangle({0, 0, kW, kH}, bb);
            bb->Release();
        }
        gradient({0, 0, kW, kH}, {0, 0}, rgb(kInk, 0.80f), {0, kH}, rgb(kInk, 0.92f));
    }
    { // the key art at the top right, fading into the page on the left and at the bottom
        D2D1_RECT_F r = {kW - 900, 0, kW, game().hero_h};
        if (hero) rt->DrawBitmap(hero, r, 0.62f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        else no_art(r);
        gradient({r.left, r.top, r.left + 420, r.bottom}, {r.left, 0}, rgb(kInk, 1.0f), {r.left + 420, 0}, rgb(kInk, 0.0f));
        gradient({r.left, r.bottom - 200, r.right, r.bottom}, {0, r.bottom - 200}, rgb(kInk, 0.0f), {0, r.bottom}, rgb(kInk, 0.88f));
        fill({r.left, r.bottom, r.right, kH}, kInk, 0.88f);
        gradient({r.left, r.bottom, r.right, kH}, {0, r.bottom}, rgb(kInk, 0.0f), {0, kH}, rgb(kInk, 0.4f));
    }
}

// Where a game has no key art (a new game's page until it has a picture): thin gold stripes at 45 degrees and the
// series' Latin name large and faint, under the same fades as the art, so the page keeps its shape and look
void Painter::no_art(D2D1_RECT_F r)
{
    rt->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_ALIASED);
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(kGold, 0.07f), &b);
    if (b) {
        const float h = r.bottom - r.top;
        for (float x = r.left - h; x < r.right; x += 18) rt->DrawLine({x, r.bottom}, {x + h, r.top}, b, 1.0f);
        b->Release();
    }
    text(series().latin_name, {r.left + 300, r.top + 90, r.right + 200, r.top + 260}, 120, kBone, 0.07f,
         DWRITE_FONT_WEIGHT_BLACK, L"Segoe UI");
    rt->PopAxisAlignedClip();
}

void Painter::nav()
{
    fill({0, 0, kNavW, kH}, 0x16141a, 0.94f);
    fill({kNavW - 1, 0, kNavW, kH}, kInk3);
    // brand: the series, then the game in it
    const SeriesInfo &se = series();
    if (se.zh_name && zh_font())
        text(se.zh_name, {28, 24, kNavW - 12, 64}, 30, kBone, 1.0f, DWRITE_FONT_WEIGHT_BLACK, zh_font());
    else
        text(se.latin_name, {28, 24, kNavW - 4, 64}, se.latin_size, kBone, 1.0f, DWRITE_FONT_WEIGHT_BLACK, L"Segoe UI");
    text(game().brand, {29, 64, kNavW - 12, 82}, 11.5f, kGold, 1.0f,
         DWRITE_FONT_WEIGHT_SEMI_BOLD, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_LEADING, 2.2f);
    // the series, a drop-down list as wide as the games' two columns (28 to 208; the user, 2026-12-21, in place of the
    // names side by side): all always, another's install page is a click away (docs/37 §2)
    {
        std::vector<ListRow> rows;
        for (int i = 0; i < kSeriesCount; i++) rows.push_back({S(kSeries[i].name)});
        drop_list(kHitSeries, 28, 88, {180, 180, 0, 0}, rows[game().series], rows, game().series, L"", [](int i) { switch_series(i); });
    }
    // its games, two to a row (Ninja Gaiden: Black | 2004; Dead or Alive: 1U 2U / 3 X)
    for (int i = 0, n = 0; i < kGameCount; i++) {
        if (kGames[i].series != game().series) continue;
        const float bx = 28.0f + (n % 2) * 92, by = 128.0f + (n / 2) * 28;
        n++;
        D2D1_RECT_F r = {bx, by, bx + 88, by + 24};
        bool on = g.module == i, hov = g.hover == kHitModule + i;
        g_hits.push_back({kHitModule + i, r, [i] { switch_module(i); }});
        if (on) fill(r, kBlood, 0.16f, 3);
        stroke(r, on ? kBlood : kInk3, on ? 0.9f : 1.0f, 3);
        text(S(kGames[i].tab), r, 12.5f, on || hov ? kBone : kAsh, 1.0f,
             on ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    fill({28, 190, 64, 192}, kBlood);
    // pages (where they start: the same for every series, under Dead or Alive's two rows of games)
    for (int i = 0; i < kPageCount; i++) {
        D2D1_RECT_F r = {12, 203.0f + i * 48, kNavW - 13, 203.0f + i * 48 + 44};
        g_hits.push_back({i, r, [i] { show_page((Page)i); }});
        bool sel = g.page == i, hov = g.hover == i;
        if (sel) {
            fill(r, kBlood, 0.13f, 4);
            fill({r.left, r.top + 9, r.left + 3, r.bottom - 9}, kBlood);
        } else if (hov) {
            fill(r, kBone, 0.05f, 4);
        }
        uint32_t c = sel || hov ? kBone : i == kSupport ? kGold : kAsh; // Support stands out in gold, heart and all
        if (icon_font())
            text(kIcons[i], {r.left + 18, r.top, r.left + 44, r.bottom}, 17, sel ? kBlood : i == kSupport ? kGold : c, 1.0f,
                 DWRITE_FONT_WEIGHT_NORMAL, icon_font());
        text(S((Str)((int)Str::NavStart + i)), {r.left + 52, r.top, r.right - 8, r.bottom}, 15, c, 1.0f,
             sel ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL);
    }
    // language
    D2D1_RECT_F zh = {28, kH - 56, 76, kH - 28}, en = {80, kH - 56, 128, kH - 28};
    g_hits.push_back({kHitLangZh, zh, [] { set_lang(Lang::Zh); }});
    g_hits.push_back({kHitLangEn, en, [] { set_lang(Lang::En); }});
    for (int i = 0; i < 2; i++) {
        D2D1_RECT_F r = i ? en : zh;
        bool on = (g_lang == Lang::En) == (i == 1), hov = g.hover == (i ? kHitLangEn : kHitLangZh);
        if (on) fill(r, kBone, 0.08f, 3);
        stroke(r, on ? kGold : kInk3, on ? 0.9f : 1.0f, 3);
        text(i ? L"EN" : zh_font() ? L"\x4E2D\x6587" : L"ZH", r, 12.5f, on || hov ? kBone : kAsh, zh_font() || i ? 1.0f : 0.4f,
             DWRITE_FONT_WEIGHT_SEMI_BOLD, i || !zh_font() ? L"Segoe UI" : zh_font(), DWRITE_TEXT_ALIGNMENT_CENTER);
    }
}

// A button: primary = blood red, else outlined. Registers its hit when enabled.
void Painter::button(int id, D2D1_RECT_F r, const std::wstring &label, bool primary, std::function<void()> act, bool enabled)
{
    bool hov = enabled && g.hover == id;
    if (enabled) g_hits.push_back({id, r, std::move(act)});
    if (primary && enabled) {
        gradient(r, {0, r.top}, rgb(hov ? 0xe0484f : kBlood), {0, r.bottom}, rgb(hov ? 0xb82e37 : 0xa8262f));
        stroke(r, 0xe0484f, 0.9f);
    } else {
        fill(r, hov ? kInk3 : kInk, 0.96f); // nearly solid: read over bright key art too
        stroke(r, hov ? kGold : kInk3, enabled ? 1.0f : 0.6f);
    }
    text(label, r, primary ? 15.5f : 13.5f, enabled ? kBone : kAsh, enabled ? 1.0f : 0.75f,
         primary ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_CENTER);
}

// The width of a line of text
float Painter::measure(const std::wstring &s, float size, DWRITE_FONT_WEIGHT weight)
{
    IDWriteTextFormat *fmt = nullptr;
    IDWriteTextLayout *layout = nullptr;
    float w = 0;
    if (SUCCEEDED(g.dw->CreateTextFormat(ui_font(), nullptr, weight,
                                         DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"", &fmt)) &&
        SUCCEEDED(g.dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 4000, 100, &layout))) {
        DWRITE_TEXT_METRICS m;
        if (SUCCEEDED(layout->GetMetrics(&m))) w = m.widthIncludingTrailingWhitespace;
    }
    release(layout);
    release(fmt);
    return w;
}

float Painter::paragraph(const std::wstring &s, float x, float y, float width, float size, float line, float alpha, bool draw)
{
    IDWriteTextFormat *fmt = nullptr;
    IDWriteTextLayout *layout = nullptr;
    float height = 0;
    if (SUCCEEDED(g.dw->CreateTextFormat(ui_font(), nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                                         DWRITE_FONT_STRETCH_NORMAL, size, g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt))) {
        if (line > 0) fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, line, std::floor(line * 0.79f));
        DWRITE_TEXT_METRICS m;
        if (SUCCEEDED(g.dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, width, 100000.0f, &layout)) && SUCCEEDED(layout->GetMetrics(&m)))
            height = m.height;
    }
    ID2D1SolidColorBrush *b = nullptr;
    if (draw && layout) rt->CreateSolidColorBrush(rgb(kBone, alpha), &b);
    if (b) {
        rt->DrawTextLayout({x, y}, layout, b);
        if (measuring) content_bottom = std::max(content_bottom, y + height);
    }
    release(b);
    release(layout);
    release(fmt);
    return height;
}

// A card with a gold edge and a heading, a "?" after it when help is set; returns the content's top
float Painter::card(D2D1_RECT_F c, const std::wstring &heading, int help, bool shared)
{
    fill(c, kInk, 0.66f);
    stroke(c, kInk3);
    fill({c.left, c.top, c.left + 3, c.bottom}, kGold, 0.8f);
    text(heading, {c.left + 26, c.top + 10, c.right - 20, c.top + 44}, 16, kBone, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    float x = c.left + 26 + measure(heading, 16, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 10;
    if (help) help_mark(help, x, c.top + 17, 9.5f), x += 2 * 9.5f + 1 + 10;
    if (shared) all_games_tag(x, c.top + 17);
    return c.top + 50;
}

float Painter::all_games_tag(float x, float y)
{
    const int id = help_id(Str::AllGamesTag);
    const std::wstring s = S(Str::AllGamesTag);
    const float w = measure(s, 11, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 14;
    D2D1_RECT_F r = {x, y, x + w, y + 20};
    const bool hov = g.hover == id;
    fill(r, kGold, hov ? 0.22f : 0.10f, 10);
    stroke(r, kGold, hov ? 0.9f : 0.55f, 10);
    text(s, r, 11, kGold, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, nullptr, DWRITE_TEXT_ALIGNMENT_CENTER, 0.0f, true);
    g_hits.push_back({id, {r.left - 3, r.top - 4, r.right + 3, r.bottom + 4}, [id] { g.help = id; }});
    return r.right;
}

void Painter::shared_label(Str s, float lx, float y, float cx)
{
    text(S(s), {lx, y, cx - 10, y + 30}, 13.5f, kAsh, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    all_games_tag(lx + measure(S(s), 13.5f, DWRITE_FONT_WEIGHT_NORMAL) + 8, y + 5);
}

// A round "?" at (x, y) (its box's top-left) opening help `id`
void Painter::help_mark(int id, float x, float y, float r)
{
    D2D1_RECT_F q = {x, y, x + 2 * r + 1, y + 2 * r + 1};
    bool hov = g.hover == id;
    g_hits.push_back({id, {q.left - 4, q.top - 4, q.right + 4, q.bottom + 4}, [id] { g.help = id; }});
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(hov ? kGold : kAsh, hov ? 1.0f : 0.8f), &b);
    if (b) {
        D2D1_ELLIPSE e = {{(q.left + q.right) / 2, (q.top + q.bottom) / 2}, r, r};
        if (hov) {
            ID2D1SolidColorBrush *f = nullptr;
            rt->CreateSolidColorBrush(rgb(kGold, 0.16f), &f);
            if (f) rt->FillEllipse(e, f), f->Release();
        }
        rt->DrawEllipse(e, b, 1.2f);
        b->Release();
    }
    text(L"?", q, r * 1.3f, hov ? kGold : kAsh, 1.0f, DWRITE_FONT_WEIGHT_BOLD, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_CENTER);
}

// A setting's name on the left of its row, with its "?" after it
void Painter::setting_label(Str s, float lx, float y, float cx)
{
    text(S(s), {lx, y, cx - 10, y + 30}, 13.5f, kAsh);
    if (int id = help_id(s)) help_mark(id, lx + measure(S(s), 13.5f, DWRITE_FONT_WEIGHT_NORMAL) + 7, y + 8, 7.0f);
}

// A confirmation over the window: a title, the question, Continue / Cancel
void Painter::ask_panel()
{
    fill({0, 0, kW, kH}, kInk, 0.72f);
    g_hits.push_back({kHitAskNo, {0, 0, kW, kH}, [] { g.ask = 0; }}); // outside: cancel
    Str title = g.ask == kAskOverwrite ? Str::AskOverwriteTitle : g.ask == kAskNonEmpty ? Str::AskNonEmptyTitle
              : g.ask == kAskReset   ? Str::ResetTitle
                                     : Str::AskDeleteTitle;
    Str body = g.ask == kAskOverwrite ? Str::AskOverwrite : g.ask == kAskNonEmpty ? Str::AskNonEmpty
             : g.ask == kAskReset     ? (g.page == kDisplay ? Str::ResetDisplay : g.page == kControls ? Str::ResetControls
                                        : g.page == kOnline ? Str::ResetOnline : Str::ResetGraphics)
             : g.ask == kAskUnsavedStart ? Str::UnsavedStart
             : g.ask == kAskUnsavedClose ? Str::UnsavedClose
                                      : Str::DeleteConfirm;
    if (g.ask == kAskUnsavedStart || g.ask == kAskUnsavedClose) title = Str::UnsavedTitle;
    if (g.ask == kAskRestore) title = Str::AskRestoreTitle, body = Str::AskRestore;
    if (g.ask == kAskImport) title = Str::ImportX, body = Str::AskImport;
    if (g.ask == kAskImportFolder) title = Str::ImportCard, body = Str::AskImportFolder;
    if (g.ask == kAskExport) title = Str::ExportX, body = Str::AskExport;
    if (g.ask == kAskResign) title = Str::AskResignTitle, body = Str::AskResign;
    if (g.ask == kAskUninstall) title = Str::AskUninstallTitle, body = Str::AskUninstall;
    if (g.ask == kAskNewConsole) title = Str::AskNewConsoleTitle, body = Str::AskNewConsole;
    if (g.ask == kAskRebuildConsole) title = Str::AskRebuildTitle, body = Str::AskRebuild;
    if (g.ask == kAskDeleteAccount) title = Str::AskDeleteAccountTitle, body = Str::AskDeleteAccount;
    if (g.ask == kAskCopy) title = Str::AskCopyTitle, body = Str::AskCopy;
    if (g.ask == kAskMigrate) title = Str::MigrateCard;
    if (g.ask == kAskCloseInstalling)
        title = g.moving_games ? Str::AskCloseMoveTitle : Str::AskCloseInstallTitle, body = g.moving_games ? Str::AskCloseMove : Str::AskCloseInstall;
    std::wstring body_text = S_game(body, game());
    if (g.ask == kAskCopy && can_copy(g.page, g.copy_from)) {
        std::wstring skipped;
        for (Str s : copy_settings(g.page, g.copy_from, false)) skipped += (skipped.empty() ? L"" : S(Str::ListComma)) + std::wstring(S(s));
        wchar_t sk[512] = L"";
        if (!skipped.empty()) swprintf(sk, 512, S(Str::CopySkipped), skipped.c_str(), S(game().name));
        const Str page = g.page == kDisplay ? Str::NavDisplay : g.page == kGraphics ? Str::NavGraphics : Str::NavControls;
        wchar_t b[2048];
        swprintf(b, 2048, S(Str::AskCopy), S(kGames[g.copy_from].name), S(page), S(game().name), sk);
        body_text = b;
    }
    if (g.ask == kAskDeleteAccount) {
        wchar_t b[2048];
        swprintf(b, 2048, S(body), g.delete_account.c_str());
        body_text = b;
    }
    if (g.ask == kAskUninstall) {
        wchar_t b[1024];
        swprintf(b, 1024, S(body), g.uninstall_name.c_str(), g.uninstall_size.c_str());
        body_text = b;
    }
    if (g.ask == kAskRemoveDup && g.dup_pick >= 0 && g.dup_pick < (int)g.dup_rows.size()) {
        title = Str::AskRemoveDupTitle;
        const saves::Slot &rm = g.dup_rows[g.dup_pick];
        long n = wcstol(rm.name.c_str(), nullptr, 10);
        std::wstring keep; // the number's other saves, which stay
        for (const saves::Slot &sl : g.dup_rows)
            if (sl.folder != rm.folder && wcstol(sl.name.c_str(), nullptr, 10) == n)
                keep += (keep.empty() ? L"" : L"  /  ") + sl.name + (g_lang == Lang::Zh ? L"（" : L" (") + when(sl.time) +
                        (g_lang == Lang::Zh ? L"）" : L")");
        wchar_t b[2048];
        swprintf(b, 2048, S(Str::AskRemoveDup), rm.name.c_str(), when(rm.time).c_str(), rm.folder.c_str(), keep.c_str());
        body_text = b;
    }
    if (g.ask == kAskMigrate) body_text = migrate::describe(g.migrate);
    if (g.ask == kAskMusicConvert || g.ask == kAskMusicClose || g.ask == kAskMusicStart) { // the music row's (musiclib)
        const musiclib::State ms = musiclib::state();
        const int waiting = ms.phase == musiclib::Phase::Converting ? ms.total - ms.done : ms.to_convert;
        wchar_t b[2048];
        if (g.ask == kAskMusicConvert) {
            title = Str::AskMusicTitle;
            swprintf(b, 2048, S(Str::AskMusic), music::leaf(ms.folder).c_str(), ms.ready + ms.to_convert + ms.left_out, ms.to_convert,
                     music_time(musiclib::seconds_needed(ms)).c_str(), content_size_text(musiclib::bytes_needed(ms)).c_str(),
                     content_size_text(music_free()).c_str());
        } else {
            title = Str::AskMusicBusyTitle;
            if (g.ask == kAskMusicClose) swprintf(b, 2048, S(Str::AskMusicClose), waiting);
            else swprintf(b, 2048, S(Str::AskMusicStart), waiting, music_time(musiclib::seconds_needed(ms)).c_str());
        }
        body_text = b;
    }
    const bool choose_console = g.ask == kAskMigrate && g.migrate.consoles == migrate::Consoles::Both;
    const bool choose_move = g.ask == kAskMigrate && !g.migrate.moves.empty(); // the games stay, or move here
    const float below = (choose_console ? 84.0f : 0.0f) + (choose_move ? 84.0f : 0.0f); // the choices under the text
    const float pw = g.ask == kAskMigrate || g.ask == kAskMusicConvert ? 680.0f : 560.0f,
                least = g.ask == kAskMigrate ? 390.0f + below + (choose_move ? 23.0f * g.migrate.moves.size() : 0.0f)
                      : g.ask == kAskMusicConvert ? 400.0f : g.ask == kAskDeleteAccount ? 360.0f : 300.0f,
                // taller when its text is: a gap stays between the last line and the buttons
                ph = std::min(kH - 16, std::max(least, 78 + paragraph(body_text, 0, 0, pw - 68, 14, 23, 1.0f, false) + 80 + below));
    const float px = (kW - pw) / 2, py = (kH - ph) / 2;
    D2D1_RECT_F p = {px, py, px + pw, py + ph};
    fill(p, 0x16141a, 0.98f, 6);
    stroke(p, kInk3, 1.0f, 6);
    fill({p.left, p.top + 6, p.left + 3, p.bottom - 6}, g.ask == kAskDelete || g.ask == kAskUninstall || g.ask == kAskDeleteAccount || g.ask == kAskRemoveDup || g.ask == kAskCloseInstalling || g.ask == kAskMusicClose ? kBlood : kGold, 0.85f);
    g_hits.push_back({kHitNone, p});
    text(S(title), {p.left + 34, p.top + 22, p.right - 30, p.top + 58}, 19, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({p.left + 34, p.top + 62, p.left + 64, p.top + 64}, kBlood);
    paragraph(body_text, p.left + 34, p.top + 78, pw - 68, 14, 23);
    if (choose_move) { // the default: they stay (the older launcher still finds them); moving needs room for the copies
        const float my = p.bottom - 150 - (choose_console ? 84 : 0);
        const bool can = migrate::can_move(g.migrate);
        text(S(Str::MoveWhich), {p.left + 34, my, p.right - 34, my + 26}, 13, kAsh);
        segmented(kHitMigrateMove, p.left + 34, my + 30, {S(Str::MoveKeep), S(Str::MoveHere)}, g.migrate.move && can ? 1 : 0,
                  [](int i) { g.migrate.move = i == 1; }, (pw - 68 - 6) / 2, can);
    }
    if (choose_console) { // the default: registered, then more accounts, then Ninja Gaiden's (migrate::scan)
        text(S(Str::MigrateWhichConsole), {p.left + 34, p.bottom - 150, p.right - 34, p.bottom - 124}, 13, kAsh);
        segmented(kHitMigrateKeep, p.left + 34, p.bottom - 120, {migrate::console_choice(g.migrate, false), migrate::console_choice(g.migrate, true)},
                  g.migrate.keep_old ? 1 : 0, [](int i) { g.migrate.keep_old = i == 1; }, (pw - 68 - 6) / 2);
    }
    bool unsaved_ask = g.ask == kAskUnsavedStart || g.ask == kAskUnsavedClose; // save / don't save; outside cancels
    const bool closing = g.ask == kAskCloseInstalling;
    const bool music_ask = g.ask == kAskMusicConvert || g.ask == kAskMusicClose || g.ask == kAskMusicStart;
    const Str no = unsaved_ask ? Str::DontSave : closing ? (g.moving_games ? Str::KeepMoving : Str::KeepInstalling)
                 : g.ask == kAskMusicConvert ? Str::MusicLater : g.ask == kAskMusicClose ? Str::MusicKeepConverting
                 : g.ask == kAskMusicStart ? Str::MusicWait : Str::Cancel;
    const wchar_t *yes = S(closing ? (g.moving_games ? Str::CloseStopMove : Str::CloseStopInstall) : g.ask == kAskDelete ? Str::MoveToBin : g.ask == kAskReset ? Str::ResetYes : unsaved_ask ? Str::Save
             : g.ask == kAskRemoveDup ? Str::SavesDupRemove : g.ask == kAskDeleteAccount ? Str::DeleteAccountYes : g.ask == kAskCopy ? Str::CopyYes : g.ask == kAskMigrate ? Str::MigrateYes
             : g.ask == kAskMusicConvert ? Str::MusicConvertNow : g.ask == kAskMusicClose ? Str::MusicCloseStop
             : g.ask == kAskMusicStart ? Str::MusicStartAnyway : Str::Continue);
    const float yw = std::max(closing ? 180.0f : music_ask ? 150.0f : 120.0f, // its yes says what it stops, on one line
                              measure(yes, 15.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 28);
    button(unsaved_ask ? kHitAskAlt : kHitAskNo, {p.right - 34 - yw - 12 - 160, p.bottom - 56, p.right - 34 - yw - 12, p.bottom - 20},
           S(no), false, [ask = g.ask, unsaved_ask] {
               g.ask = 0;
               if (unsaved_ask) ask_alt(ask); // don't save, then go on
           });
    button(kHitAskYes, {p.right - 34 - yw, p.bottom - 56, p.right - 34, p.bottom - 20}, yes, true, [ask = g.ask] {
               g.ask = 0;
               ask_yes(ask);
           });
}

// The "?" panel over the window
void Painter::help_panel()
{
    fill({0, 0, kW, kH}, kInk, 0.72f);
    g_hits.push_back({kHitHelpClose, {0, 0, kW, kH}, [] { g.help = 0; }}); // a click outside the panel closes it (the panel's own hits come later)
    bool image = g.help == kHitHelpImage, setting = g.help >= kHitHelpSet && g.help < kHitHelpSet + kSettingHelpCount;
    bool reg = g.help == kHitHelpRegister; // the registration steps: a larger panel
    bool big = reg || (setting && kSettingHelp[g.help - kHitHelpSet].label == Str::DnsCard); // so is DNS's
    bool dlc = g.help == kHitHelpDlc;
    Str title = setting ? kSettingHelp[g.help - kHitHelpSet].label : image ? Str::FromImage : reg ? Str::RegisterTitle
              : dlc ? (game().extra == Extra::TitleUpdate ? Str::TuCard : Str::DlcCard) : Str::InstalledGame;
    Str body_text = setting ? kSettingHelp[g.help - kHitHelpSet].help : image ? game().help_from_image
                  : reg ? Str::HelpRegister : dlc ? (game().extra == Extra::TitleUpdate ? Str::HelpTu : Str::HelpDlc) : Str::HelpInstalled;
    const float pw = big ? 820.0f : 640.0f, ph = big ? 640.0f : 460.0f, px = (kW - pw) / 2, py = (kH - ph) / 2;
    D2D1_RECT_F p = {px, py, px + pw, py + ph};
    fill(p, 0x16141a, 0.98f, 6);
    stroke(p, kInk3, 1.0f, 6);
    fill({p.left, p.top + 6, p.left + 3, p.bottom - 6}, kGold, 0.85f);
    g_hits.push_back({kHitNone, p}); // inside the panel: nothing (the topmost hit wins over the close area)
    text(S(title), {p.left + 34, p.top + 22, p.right - 30, p.top + 58}, 19, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({p.left + 34, p.top + 62, p.left + 64, p.top + 64}, kBlood);
    D2D1_RECT_F body = {p.left + 34, p.top + 78, p.right - 34, p.bottom - 74};
    IDWriteTextFormat *fmt = nullptr;
    if (SUCCEEDED(g.dw->CreateTextFormat(ui_font(), nullptr,
                                         DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14,
                                         g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt))) {
        fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 23, 18);
        // laid out to its full height; what does not fit scrolls with the wheel (a thin bar at the panel's edge)
        if (g.help != g.help_for) g.help_for = g.help, g.help_scroll = g.help_target = 0;
        const std::wstring shown = S_game(body_text, game());
        const wchar_t *s = shown.c_str();
        IDWriteTextLayout *layout = nullptr;
        ID2D1SolidColorBrush *b = nullptr;
        rt->CreateSolidColorBrush(rgb(kBone, 0.92f), &b);
        if (b && SUCCEEDED(g.dw->CreateTextLayout(s, (UINT32)wcslen(s), fmt, body.right - body.left, 100000.0f, &layout))) {
            DWRITE_TEXT_METRICS m = {};
            layout->GetMetrics(&m);
            float view = body.bottom - body.top;
            g.help_max = std::max(0.0f, m.height - view);
            g.help_target = std::min(g.help_target, g.help_max);
            g.help_scroll = std::min(g.help_scroll, g.help_max);
            rt->PushAxisAlignedClip(body, D2D1_ANTIALIAS_MODE_ALIASED);
            rt->DrawTextLayout({body.left, body.top - g.help_scroll}, layout, b);
            rt->PopAxisAlignedClip();
            if (g.help_max > 0) {
                float track = view, thumb = std::max(40.0f, track * view / m.height);
                float ty = body.top + (track - thumb) * g.help_scroll / g.help_max;
                fill({p.right - 16, body.top, p.right - 11, body.bottom}, kInk3, 0.5f, 2);
                fill({p.right - 16, ty, p.right - 11, ty + thumb}, kBone, 0.55f, 2);
            }
            layout->Release();
        }
        if (b) b->Release();
        fmt->Release();
    }
    button(kHitHelpClose, {p.right - 34 - 140, p.bottom - 56, p.right - 34, p.bottom - 20}, S(Str::GotIt), true, [] { g.help = 0; });
}

// A row of options; returns nothing, registers base + i for each
// enabled false: dimmed and not clickable, the choice still shown faintly (the console's analog sound with digital on)
// Options side by side; pick(i) when option i is clicked
void Painter::segmented(int base, float x, float y, const std::vector<std::wstring> &opts, int sel, std::function<void(int)> pick,
               float w, bool enabled)
{
    for (size_t i = 0; i < opts.size(); i++) {
        D2D1_RECT_F r = {x + i * (w + 6), y, x + i * (w + 6) + w, y + 30};
        bool on = (int)i == sel, hov = enabled && g.hover == base + (int)i;
        if (!enabled) {
            fill(r, on ? kBlood : kInk, on ? 0.08f : 0.45f, 3);
            stroke(r, on ? kBlood : kInk3, on ? 0.35f : 0.6f, 3);
            text(opts[i], r, 13, kAsh, 0.45f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_CENTER);
            continue;
        }
        g_hits.push_back({base + (int)i, r, [pick, i] { pick((int)i); }});
        if (on) {
            fill(r, kBlood, 0.22f, 3);
            stroke(r, kBlood, 0.9f, 3);
        } else {
            fill(r, hov ? kInk3 : kInk, 0.85f, 3);
            stroke(r, hov ? kGold : kInk3, 1.0f, 3);
        }
        text(opts[i], r, 13, on || hov ? kBone : kAsh, 1.0f, on ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
             nullptr, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
}

// A settings page's title, its note, and its card; returns the card's content top. The rows are 40 high.
float Painter::settings_page(Str title, Str heading, int rows, D2D1_RECT_F *card_out)
{
    const float x = kNavW + 56, w = 800;
    text(S(title), {x, 46, x + 700, 98}, 32, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 102, x + 36, 104}, kBlood);
    // Copy from (docs/37 §5): another game's settings on this page, as changes to save (confirmed first, kAskCopy)
    const bool copy = g.page == kDisplay || g.page == kGraphics || g.page == kControls;
    if (copy) {
        std::vector<ListRow> rows;
        std::vector<int> games;
        for (int m = 0; m < kGameCount; m++) {
            if (m == g.module) continue;
            const bool ok = can_copy(g.page, m);
            rows.push_back({S(kGames[m].name), L"", ok ? L"" : S(Str::CopyNotSame), 0, !ok});
            games.push_back(m);
        }
        drop_list(kHitCopyFrom, x + w - 372 - 124, 68, {124, 380, 0, 0}, {S(Str::CopyFrom), L"", L""}, rows, -1,
                  S(Str::CopyFromNote), [games](int row) {
                      if (row < 0 || row >= (int)games.size()) return;
                      g.copy_from = games[row];
                      g.ask = kAskCopy;
                  });
    }
    // under the title: when the settings take effect, or that there are changes still to save (two lines beside Copy from)
    const D2D1_RECT_F note = {x + 60, 88, x + w - (copy ? 510 : 380), copy ? 124.0f : 112.0f};
    if (unsaved()) text(S(Str::Unsaved), note, 12.5f, kGold, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    else if (game_running()) // the game read its settings when it started; it keeps what is saved now (loader settings_save)
        text(S(Str::GameRunningNote), note, 12.5f, kGold, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    else text(S(Str::AppliesNext), note, 12.5f, kAsh, 0.85f);
    // Save / Discard (enabled with unsaved changes, on any page) and Restore defaults (this page only, reset_page)
    bool dirty = unsaved();
    button(kHitSave, {x + w - 110, 66, x + w, 102}, S(Str::Save), true, [] { save_settings_or_say(); }, dirty);
    button(kHitDiscard, {x + w - 110 - 10 - 120, 66, x + w - 120, 102}, S(Str::Discard), false, [] { discard_settings(); }, dirty);
    button(kHitResetPage, {x + w - 230 - 10 - 120, 66, x + w - 240, 102}, S(Str::ResetPage), false, [] { g.ask = kAskReset; });
    *card_out = {x, 124, x + w, 124 + 50 + rows * 40.0f + 8};
    return card(*card_out, S(heading), help_id(heading));
}

// One row of a list: the choice on the left; b in a column, c on the right (strong: 1 or 2 = that one brighter)
// One row of an open list: a, then b and c in the shape's columns
void Painter::list_row(D2D1_RECT_F r, const ListRow &row, bool on, const ListShape &sh)
{
    const float dim = row.off ? 0.4f : 1.0f, l = r.left;
    float a_end = !row.b.empty()             ? l + sh.col_b - 8
                  : !row.c.empty() && sh.col_c ? l + sh.col_c - 8
                  : !row.c.empty()             ? r.right - 22 - measure(row.c, 12.5f, DWRITE_FONT_WEIGHT_NORMAL) // c on the right
                                               : r.right - 14;
    text(row.a, {l + 14, r.top, a_end, r.bottom}, 13.5f, on ? kBone : kAsh, dim,
         on ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    if (!row.b.empty())
        text(row.b, {l + sh.col_b, r.top, !row.c.empty() && sh.col_c ? l + sh.col_c - 8 : r.right - 14, r.bottom}, 12.5f,
             row.strong == 1 ? kBone : kAsh, (row.strong == 1 ? 1.0f : 0.7f) * dim, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    if (!row.c.empty())
        text(row.c, {sh.col_c ? l + sh.col_c : l + 14, r.top, r.right - 14, r.bottom}, 12.5f,
             row.strong == 2 || !row.strong ? kBone : kAsh, (row.strong == 2 ? 1.0f : 0.7f) * dim, DWRITE_FONT_WEIGHT_NORMAL,
             nullptr, sh.col_c ? DWRITE_TEXT_ALIGNMENT_LEADING : DWRITE_TEXT_ALIGNMENT_TRAILING, 0.0f, true);
}

// A drop-down list: the box shows `shown`; a click opens the rows (hit id + 1 + row) under it, over the rest of
// the page (drawn last, see draw), with an optional note at the bottom. A click anywhere else closes it.
// The box shows the choice (`shown.a`, and `shown.c` dimmer on the right); the open list is as wide as its rows need
// A box that opens a list; choose(row) when a row is clicked (the list then closes, as on any click while it is open)
void Painter::drop_list(int id, float x, float y, const ListShape &sh, const ListRow &shown, const std::vector<ListRow> &rows,
               int sel, const std::wstring &note, std::function<void(int)> choose)
{
    D2D1_RECT_F box = {x, y, x + sh.box_w, y + 32};
    bool open = g.list_open == id, hov = g.hover == id || open;
    fill(box, hov ? kInk3 : kInk, 0.96f, 3);
    stroke(box, hov ? kGold : kInk3, 1.0f, 3);
    // the choice keeps its whole width; the dimmer detail takes what is left (trimmed when long: 16:10's note)
    const float a_full = std::min(box.left + 12 + measure(shown.a, 13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 2, box.right - 34);
    float a_end = shown.c.empty() ? box.right - 34 : std::max(box.right - 40 - measure(shown.c, 12.5f, DWRITE_FONT_WEIGHT_NORMAL), a_full);
    text(shown.a, {box.left + 12, box.top, a_end, box.bottom}, 13.5f, kBone, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD,
         nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    if (!shown.c.empty() && a_end + 8 < box.right - 32)
        text(shown.c, {a_end + 8, box.top, box.right - 32, box.bottom}, 12.5f, kAsh, 0.85f, DWRITE_FONT_WEIGHT_NORMAL,
             nullptr, DWRITE_TEXT_ALIGNMENT_TRAILING, 0.0f, true);
    if (icon_font())
        text(L"\xE70D", {box.right - 28, box.top, box.right - 8, box.bottom}, 11, hov ? kGold : kAsh, 1.0f,
             DWRITE_FONT_WEIGHT_NORMAL, icon_font(), DWRITE_TEXT_ALIGNMENT_CENTER);
    else
        text(L"v", {box.right - 28, box.top, box.right - 8, box.bottom}, 11, hov ? kGold : kAsh, 1.0f,
             DWRITE_FONT_WEIGHT_NORMAL, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_CENTER);
    g_hits.push_back({id, box, [id] { open_list(id); }});
    if (!open) return;
    overlay = [this, id, box, sh, rows, sel, note, choose] {
        g_hits.push_back({kHitListClose, {0, 0, kW, kH}, close_list}); // outside the list: close it
        g_hits.push_back({id, box, close_list});                       // the box again: close it
        const float rh = 30;
        float w = std::max(sh.list_w, sh.box_w);
        for (const ListRow &row : rows) // wider for a longer wording (a path, longer still, is cut and has its tip)
            if (!row.b.empty() && row.c.empty()) w = std::max(w, std::min(480.0f, sh.col_b + measure(row.b, 12.5f, DWRITE_FONT_WEIGHT_NORMAL) + 24));
        const float note_h = note.empty() ? 0.0f : std::max(40.0f, paragraph(note, 0, 0, w - 28, 11.5f, 0, 1.0f, false) + 10);
        const int total = (int)rows.size();
        const float sc = measuring ? g.page_scroll : 0; // the page is drawn moved up by it (the navigation's own list is not)
        const float space_below = kH - (box.bottom - sc + 4) - 8;
        const float space_above = box.top - sc - 4 - 8;
        const float full_h = total * rh + 8 + note_h;
        // Open upward when the list would run off the bottom and there is more room above.
        const bool up = full_h > space_below && space_above > space_below;
        const float space = up ? space_above : space_below;
        int visible = (int)((space - 8 - note_h) / rh);
        if (visible < 1) visible = 1;
        if (visible > total) visible = total;
        const int max_first = total > visible ? total - visible : 0;
        if (g.list_scroll < 0) g.list_scroll = 0;
        if (g.list_scroll > max_first) g.list_scroll = max_first;
        g.list_scroll_max = max_first;
        const int first = g.list_scroll;
        const float h = visible * rh + 8 + note_h;
        // wider than the box and past the window's right edge (the uninstall list): line up with the box's right edge
        const float lx = box.left + w > kW - 8 ? box.right - w : box.left;
        D2D1_RECT_F list;
        if (up) list = {lx, box.top - 4 - h, lx + w, box.top - 4};
        else list = {lx, box.bottom + 4, lx + w, box.bottom + 4 + h};
        fill(list, 0x16141a, 1.0f, 4);
        stroke(list, kGold, 0.8f, 4);
        const bool scroll = total > visible;
        const float row_right = list.right - 4 - (scroll ? 12 : 0);
        for (int vi = 0; vi < visible; vi++) {
            const int i = first + vi;
            D2D1_RECT_F r = {list.left + 4, list.top + 4 + vi * rh, row_right, list.top + 4 + (vi + 1) * rh};
            int rid = id + 1 + i;
            bool on = i == sel, over = !rows[i].off && g.hover == rid;
            if (rows[i].off) g_hits.push_back({kHitNone, r, close_list}); // a row that cannot be chosen: the list closes
            else g_hits.push_back({rid, r, [choose, i] {
                                       choose(i);
                                       close_list();
                                   }});
            if (on) fill({r.left, r.top + 7, r.left + 3, r.bottom - 7}, kBlood);
            if (over) fill(r, kBone, 0.06f, 3);
            list_row(r, rows[i], on || over, sh);
        }
        if (scroll) {
            const float bar_x = list.right - 9, bar_top = list.top + 6, bar_h = h - 12 - note_h;
            fill({bar_x, bar_top, bar_x + 3, bar_top + bar_h}, kInk3, 0.8f, 2);
            const float thumb_h = std::max(18.0f, bar_h * visible / total);
            const float thumb_y = bar_top + (bar_h - thumb_h) * (max_first ? (float)first / max_first : 0.0f);
            fill({bar_x, thumb_y, bar_x + 3, thumb_y + thumb_h}, kGold, 0.8f, 2);
        }
        if (!note.empty()) {
            float ny = list.bottom - 4 - note_h;
            fill({list.left + 14, ny, list.right - 14, ny + 1}, kInk3);
            g_hits.push_back({kHitNone, {list.left, ny, list.right, list.bottom}, close_list});
            text(note, {list.left + 14, ny + 6, list.right - 14, list.bottom - 2}, 11.5f, kAsh, 0.85f);
        }
    };
}

// The whole wording of the cut text under the mouse, in a box beside it (wrapped, kept inside the window)
void Painter::tip_box()
{
    g.tip = -1;
    if (g.mouse_x < 0 || g.drag || g.list_open) return;
    for (size_t i = g_tips.size(); i-- > 0;)
        if (inside(g_tips[i].r, g.mouse_x, g.mouse_y)) { g.tip = (int)i; break; }
    if (g.tip < 0) return;
    const std::wstring &s = g_tips[g.tip].s;
    IDWriteTextFormat *fmt = nullptr;
    if (FAILED(g.dw->CreateTextFormat(ui_font(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                      DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13, g_lang == Lang::Zh ? L"zh-cn" : L"en-us", &fmt)))
        return;
    IDWriteTextLayout *l = nullptr;
    DWRITE_TEXT_METRICS m = {};
    if (SUCCEEDED(g.dw->CreateTextLayout(s.c_str(), (UINT32)s.size(), fmt, 520.0f, 1000.0f, &l)) && SUCCEEDED(l->GetMetrics(&m))) {
        float w = m.width + 24, hgt = m.height + 16;
        float x = std::min(g.mouse_x + 14, kW - w - 8), y = g.mouse_y + 22;
        if (y + hgt > kH - 8) y = g.mouse_y - hgt - 10; // above the mouse near the bottom
        x = std::max(x, 8.0f), y = std::max(y, 8.0f);
        D2D1_RECT_F b = {x, y, x + w, y + hgt};
        fill(b, 0x16141a, 0.97f, 4);
        stroke(b, kInk3, 1.0f, 4);
        ID2D1SolidColorBrush *br = nullptr;
        rt->CreateSolidColorBrush(rgb(kBone, 0.95f), &br);
        if (br) rt->DrawTextLayout({x + 12, y + 8}, l, br), br->Release();
    }
    release(l);
    fmt->Release();
}

void Painter::draw()
{
    g_hits.clear();
    g_tips.clear();
    g_overflow.clear();
    background();
    nav();
    const std::function<void()> nav_list = std::move(overlay); // the series' list, open: over everything, not cut at the page's edge
    overlay = nullptr;
    // the page, moved up by how far it is scrolled and kept right of the navigation; its hits moved with it after
    const size_t first_hit = g_hits.size();
    const float sc = g.page_scroll;
    rt->PushAxisAlignedClip({kNavW, 0, kW, kH}, D2D1_ANTIALIAS_MODE_ALIASED);
    rt->SetTransform(D2D1::Matrix3x2F::Translation(0, -sc));
    measuring = true;
    content_bottom = 0;
    if (g.page == kStart) start_page();
    else if (g.page == kInstall) install_page();
    else if (g.page == kDisplay) display_page();
    else if (g.page == kGraphics) graphics_page();
    else if (g.page == kSaves) saves_page();
    else if (g.page == kAbout) about_page();
    else if (g.page == kSupport) support_page();
    else if (g.page == kControls) controls_page();
    else if (g.page == kOnline) online_page();
    else placeholder_page();
    const std::function<void()> page_list = std::move(overlay); // taken out: --snap draws twice with one Painter
    overlay = nullptr;
    if (page_list) page_list(); // an open drop-down list, over the page
    // A list still open whose box this page does not draw (left open by another page): as with any open list, a click
    // anywhere only closes it
    else if (g.list_open && !nav_list) g_hits.push_back({kHitListClose, {0, 0, kW, kH}, close_list});
    measuring = false;
    rt->SetTransform(D2D1::Matrix3x2F::Identity());
    rt->PopAxisAlignedClip();
    for (size_t i = first_hit; i < g_hits.size(); i++) {
        D2D1_RECT_F &r = g_hits[i].r;
        if (r.left <= 0 && r.top <= 0 && r.right >= kW && r.bottom >= kH) continue; // a whole-window catch (a list's outside)
        r.top = std::max(r.top - sc, 0.0f);
        r.bottom = std::min(r.bottom - sc, kH);
        if (r.bottom <= r.top) r = {0, 0, 0, 0}; // scrolled out of the window
    }
    g.page_max = content_bottom + 20 - kH; // a margin under the last thing; a few pixels more are not worth a scroll
    if (g.page_max < 12) g.page_max = 0;
    if (g.scroll_target > g.page_max) g.scroll_target = g.page_max;
    if (g.page_scroll > g.page_max) { // the page became shorter (saves removed, a list closed): drawn again where it now ends
        g.page_scroll = g.page_max;
        if (!g.snapping) InvalidateRect(g.hwnd, nullptr, FALSE);
    }
    if (g.page_max > 0) { // a thin bar at the right edge: how much of the page shows, and where
        const float top = 10, track = kH - 20, thumb = std::max(40.0f, track * kH / (kH + g.page_max));
        float y = top + (track - thumb) * g.page_scroll / g.page_max;
        fill({kW - 9, top, kW - 3, top + track}, kInk3, 0.5f, 3);
        fill({kW - 9, y, kW - 3, y + thumb}, kBone, 0.55f, 3);
    }
    if (nav_list) nav_list();
    if (g.help) help_panel();
    if (g.ask) ask_panel();
    if (!g.help && !g.ask) tip_box();
}

} // namespace launcher
