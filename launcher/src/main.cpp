// Ninja Gaiden Black launcher: starts the game and (in later steps) installs it, sets the display, the
// graphics card, the controls and manages the saves (project/docs/08). The window is drawn with Direct2D and
// DirectWrite in the colours and art of the project's website (launcher/art/SOURCES.md).
//
// --snap OUT.png [PAGE]: draw the window at 1180x700 into OUT.png and exit (screenshots for review).
// --snap-bottom (with --snap): the page scrolled to its end, for what lies below the first screen.
// --extract IMAGE DEST: install from IMAGE into DEST without the window (tests); the result on the console.
#include "painter.h"

namespace launcher {


// --snap: the window drawn off screen into a PNG
// --hits FILE (tests, with --snap): every click area the drawing registered, in order (the topmost last), one per line:
// "id left top right bottom" in the window's own coordinates (tools/launcher_clicks.ps1 clicks each; docs/33 stage 4)
std::wstring g_hits_out, g_overflow_out;
bool g_note_overflow;
// --music-sim PHASE:DONE:TOTAL[:SONG] (tests, with --snap on the Display page): the music row's work shown at that point,
// after the folder is read (reading, converting; stopped: a conversion stopped)
std::wstring g_music_sim;

LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    float scale = 96.0f / (float)GetDpiForWindow(h);
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(h, &ps);
        paint();
        EndPaint(h, &ps);
        watch_pads(h);
        return 0;
    }
    case WM_SIZE:
        if (g.rt) g.rt->Resize(D2D1::SizeU(LOWORD(lp), HIWORD(lp)));
        return 0;
    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        release(g.rt);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (g.list_open && g.list_scroll_max > 0) {
            static int rest; // a high-resolution wheel (touchpads, the Steam Deck's) sends parts of a notch
            rest += GET_WHEEL_DELTA_WPARAM(wp);
            int delta = rest / WHEEL_DELTA;
            rest -= delta * WHEEL_DELTA;
            g.list_scroll -= delta;
            if (g.list_scroll < 0) g.list_scroll = 0;
            if (g.list_scroll > g.list_scroll_max) g.list_scroll = g.list_scroll_max;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (g.help && g.help_max > 0) { // the help panel's text: the same, inside it
            g.help_target -= GET_WHEEL_DELTA_WPARAM(wp) * 80.0f / WHEEL_DELTA;
            g.help_target = std::min(std::max(g.help_target, 0.0f), g.help_max);
            SetTimer(h, kTimerScroll, 15, nullptr);
            return 0;
        }
        if (!g.list_open && !g.help && !g.ask && g.page_max > 0) { // the page: 80 pixels a notch, sliding there
            g.scroll_target -= GET_WHEEL_DELTA_WPARAM(wp) * 80.0f / WHEEL_DELTA;
            g.scroll_target = std::min(std::max(g.scroll_target, 0.0f), g.page_max);
            SetTimer(h, kTimerScroll, 15, nullptr);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN: { // a slider: dragged until the button is released
        int id = hit_at(GET_X_LPARAM(lp) * scale, GET_Y_LPARAM(lp) * scale);
        if ((id == kHitGain || id == kHitGamma) && !g.list_open && !g.help && !g.ask) {
            g.drag = id;
            SetCapture(h);
            drag_to(GET_X_LPARAM(lp) * scale);
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (g.drag) {
            drag_to(GET_X_LPARAM(lp) * scale);
            return 0;
        }
        int id = hit_at(GET_X_LPARAM(lp) * scale, GET_Y_LPARAM(lp) * scale);
        g.mouse_x = GET_X_LPARAM(lp) * scale, g.mouse_y = GET_Y_LPARAM(lp) * scale;
        int tip = -1;
        for (size_t i = g_tips.size(); i-- > 0;)
            if (inside(g_tips[i].r, g.mouse_x, g.mouse_y)) { tip = (int)i; break; }
        if (tip != g.tip || tip >= 0) InvalidateRect(h, nullptr, FALSE); // shown, moved with the mouse, or gone
        if (id != g.hover) {
            g.hover = id;
            SetCursor(LoadCursorW(nullptr, id == kHitDnsAddr ? (LPCWSTR)IDC_IBEAM : id >= 0 && id != kHitNone ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW));
            InvalidateRect(h, nullptr, FALSE);
        }
        TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0};
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        g.hover = -1;
        g.mouse_x = g.mouse_y = -1;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, g.hover == kHitDnsAddr ? (LPCWSTR)IDC_IBEAM
                                           : g.hover >= 0 && g.hover != kHitNone ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: // a key box waiting: Esc cancels, Delete clears, any other key binds
        if (g.capture >= 0) {
            uint16_t k = keys::from_message(wp, lp);
            if (k == VK_LMENU || k == VK_RMENU) return 0; // Alt: the game drops every key while it is held; still waiting
            if (k != VK_ESCAPE && pad_tab() < 0) kb_set(g.ctl_tab, g.capture / 2, g.capture % 2, k == VK_DELETE ? 0 : k);
            g.capture = -1;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (g.list_open && (wp == VK_UP || wp == VK_DOWN)) {
            g.list_scroll += wp == VK_DOWN ? 1 : -1;
            if (g.list_scroll < 0) g.list_scroll = 0;
            if (g.list_scroll > g.list_scroll_max) g.list_scroll = g.list_scroll_max;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_CHAR: // the InsigniaDNS address being typed: digits and dots; Enter keeps it, Esc drops it, Ctrl+V pastes
        if (g.dns_edit) {
            auto add = [](wchar_t c) {
                if (((c >= L'0' && c <= L'9') || c == L'.') && g.dns_text.size() < 15) g.dns_text += c;
            };
            wchar_t c = (wchar_t)wp;
            if (c == L'\r') dns_edit_end(true);
            else if (c == 27) dns_edit_end(false);
            else if (c == L'\b') {
                if (!g.dns_text.empty()) g.dns_text.pop_back();
            } else if (c == 22 && OpenClipboard(h)) {
                if (HANDLE d = GetClipboardData(CF_UNICODETEXT))
                    if (const wchar_t *p = (const wchar_t *)GlobalLock(d)) {
                        for (; *p; p++) add(*p);
                        GlobalUnlock(d);
                    }
                CloseClipboard();
            } else add(c);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_LBUTTONUP: {
        if (g.capture >= 0 && !g.drag) { // a click elsewhere cancels a waiting key box
            int cid = hit_at(GET_X_LPARAM(lp) * scale, GET_Y_LPARAM(lp) * scale);
            if (cid < kHitKey || cid >= kHitKey + padlayout::kInputs * 2) g.capture = -1;
        }
        if (g.drag) { // the slider's value is saved once it is let go
            char b[16];
            sprintf_s(b, "%.2f", g.drag_value);
            game_ini_set(g.drag == kHitGain ? "gain" : "gamma", b);
            g.drag = 0;
            ReleaseCapture();
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        const float mx = GET_X_LPARAM(lp) * scale, my = GET_Y_LPARAM(lp) * scale;
        if (hit_at(mx, my) != kHitDnsAddr) dns_edit_end(true); // a click elsewhere ends the typing
        // The topmost area's action, copied first: it may open a dialog, during which the window is drawn again and g_hits
        // made anew
        std::function<void()> act;
        for (auto it = g_hits.rbegin(); it != g_hits.rend(); ++it)
            if (inside(it->r, mx, my)) {
                act = it->act;
                break;
            }
        if (act) act();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_TIMER:
        if (wp == kTimerPads) { // drawn again only when a pad came, went or a button changed
            if (!IsIconic(h) && read_pads()) InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (wp == kTimerInstall && !installing()) install_finished();
        if (wp == kTimerMusic && !musiclib::busy()) music_ended();
        if (wp == kTimerResign) resign_tick();
        if (wp == kTimerScroll) { // a third of the way each tick: quick at first, then settling
            float d = g.scroll_target - g.page_scroll, e = g.help_target - g.help_scroll;
            g.page_scroll = std::fabs(d) < 0.5f ? g.scroll_target : g.page_scroll + d * 0.33f;
            g.help_scroll = std::fabs(e) < 0.5f ? g.help_target : g.help_scroll + e * 0.33f;
            if (g.page_scroll == g.scroll_target && g.help_scroll == g.help_target) KillTimer(h, kTimerScroll);
        }
        if (wp == kTimerSetup && g.setup_proc && WaitForSingleObject(g.setup_proc, 0) == WAIT_OBJECT_0) {
            CloseHandle(g.setup_proc); // the Setup Assistant ended: what it registered shows now
            g.setup_proc = nullptr;
            KillTimer(h, kTimerSetup);
            g.online_for.clear();
            online_check();
            // the dashboard closed and the console still has no machine account: its network test did not get through
            if (g.setup_is_dash && online_value("local") == "ok" && online_value("local_registered") != "1")
                local_note(S(Str::DashNoMachine));
        }
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_CLOSE:
        dns_edit_end(true); // an address still being typed counts, as with a click elsewhere
        if (unsaved()) { // ask first: save, don't save, or stay
            g.ask = kAskUnsavedClose;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (installing() && !g.close_anyway) { // ask first: closing stops the install (minutes of a large game's copy)
            g.ask = kAskCloseInstalling;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        // ask first: closing stops the music's conversion (what it made stays; the rest is converted another time)
        if (musiclib::state().phase == musiclib::Phase::Converting && !g.music_close_anyway) {
            g.ask = kAskMusicClose;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (installing()) { // stop the worker before the window goes (a half-written file stays: the next install overwrites it)
            g.prog.cancel = true;
            if (g.worker.joinable()) g.worker.join();
        }
        resign_stop(); // a re-sign still looking: stopped before it writes anything
        DestroyWindow(h);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
void write_hits()
{
    FILE *f = nullptr;
    if (_wfopen_s(&f, g_hits_out.c_str(), L"w") || !f) return;
    for (const Hit &h : g_hits) fprintf(f, "%d %.1f %.1f %.1f %.1f\n", h.id, h.r.left, h.r.top, h.r.right, h.r.bottom);
    fclose(f);
}

// --overflow FILE (tests, with --snap): each text taller than the place it was given, and each one cut short with "...",
// one a line; an empty file when all fit
void write_overflow()
{
    FILE *f = nullptr;
    if (_wfopen_s(&f, g_overflow_out.c_str(), L"wb") || !f) return;
    for (std::wstring s : g_overflow) {
        for (wchar_t &c : s)
            if (c == L'\n') c = L' ';
        fprintf(f, "%s\n", to_utf8(s).c_str());
    }
    fclose(f);
}

int snap(const wchar_t *out, int page)
{
    g.snapping = true;
    g.page = (Page)std::min(std::max(page, 0), kPageCount - 1);
    if (g.page == kControls && pad_tab() >= 0) { // tests: with --virtual-pads 2, virtual pad 2 holds A, so the page shows a press
        pads::start(g.virtual_pads, g.virtual_unknown);
        if (g.virtual_pads > 1) pads::hold_virtual(1, 0x1000);
        for (int i = 0; i < 30; i++) Sleep(50), read_pads();
    }
    if (g.page == kDisplay && game().soundtracks) { // the music row's folder read first (synchronously when snapping)
        music_refresh(false);
        if (!g_music_sim.empty()) {
            wchar_t phase[16] = L"", song[200] = L"";
            int done = 0, total = 0;
            swscanf_s(g_music_sim.c_str(), L"%15[a-z]:%d:%d:%199[^\n]", phase, 16, &done, &total, song, 200);
            const bool stopped = !wcscmp(phase, L"stopped");
            musiclib::simulate(!wcscmp(phase, L"reading") ? musiclib::Phase::Reading : !wcscmp(phase, L"converting") ? musiclib::Phase::Converting
                                                                                                                        : musiclib::Phase::Idle,
                               done, total, song, stopped);
        }
    }
    IWICBitmap *bmp = nullptr;
    ID2D1RenderTarget *rt = nullptr;
    const UINT W = (UINT)kW, H = (UINT)kH;
    if (FAILED(g.wic->CreateBitmap(W, H, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bmp))) return 1;
    D2D1_RENDER_TARGET_PROPERTIES p = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    if (FAILED(g.d2d->CreateWicBitmapRenderTarget(bmp, p, &rt))) return 1;
    ID2D1Bitmap *hero = to_bitmap(rt, g.hero_src[g.module]), *texture = to_bitmap(rt, g.texture_src);
    ID2D1Bitmap *pay[2] = {to_bitmap(rt, g.pay_src[0]), to_bitmap(rt, g.pay_src[1])};
    rt->BeginDraw();
    Painter pt{rt, hero, texture, pay};
    pt.draw();
    if (g.snap_bottom && g.page_max > 0) { // the first drawing measured the page: again, scrolled to its end
        g.page_scroll = g.scroll_target = g.page_max;
        pt.draw();
    }
    if (!g_hits_out.empty()) write_hits();
    if (g_note_overflow) write_overflow();
    HRESULT hr = rt->EndDraw();
    IWICStream *st = nullptr;
    IWICBitmapEncoder *enc = nullptr;
    IWICBitmapFrameEncode *fr = nullptr;
    if (SUCCEEDED(hr) && SUCCEEDED(g.wic->CreateStream(&st)) && SUCCEEDED(st->InitializeFromFilename(out, GENERIC_WRITE)) &&
        SUCCEEDED(g.wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
        SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(enc->CreateNewFrame(&fr, nullptr)) &&
        SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->WriteSource(bmp, nullptr)) && SUCCEEDED(fr->Commit()))
        hr = enc->Commit();
    release(fr);
    release(enc);
    release(st);
    release(hero);
    release(texture);
    for (auto *b : pay) release(b);
    release(rt);
    release(bmp);
    return SUCCEEDED(hr) ? 0 : 1;
}

} // namespace launcher

using namespace launcher;

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    init_monitor_aspect();
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    g.dir = exe;
    g.dir = g.dir.substr(0, g.dir.find_last_of(L"\\/"));
    g.ini = g.dir + L"\\launcher.ini";
    settings_file_carry_over(g.dir); // an older install's black.ini
    std::wstring lang = ini_get(L"lang");
    if (lang.empty()) g_lang = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE ? Lang::Zh : Lang::En;
    else g_lang = lang == L"en" ? Lang::En : Lang::Zh;
    g.module = game_by_key(ini_get(L"module").c_str());
    g_text_series = game().series;
    carry_over_gpu_preference();
    saves::set_title(saves_title(), game().tdata_saves);
    g.game = saved_game();
    set_dest(folder_of(g.game)); // installs go to the game folder
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g.d2d)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&g.dw)) ||
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g.wic))))
        return 1;
    for (int i = 0; i < kGameCount; i++) g.hero_src[i] = load_jpeg(kGames[i].hero);
    g.texture_src = load_jpeg(IDR_TEXTURE);
    g.pay_src[0] = load_jpeg(IDR_PAY_WECHAT);
    g.pay_src[1] = load_jpeg(IDR_PAY_ALIPAY);

    int argc = 0;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring snap_iso, snap_dlc_iso;
    for (int i = 1; i < argc; i++) {
        if (!wcscmp(argv[i], L"--resign") && i + 3 < argc) { // tests: --resign <hdd> <title id folder> <backup root> [game key]
            if (AttachConsole(ATTACH_PARENT_PROCESS)) freopen("CONOUT$", "w", stdout);
            // the game's files to sign (Black's when not given); a game without re-sign signs nothing
            const GameInfo &gi = kGames[i + 4 < argc && argv[i + 4][0] != L'-' ? game_by_key(argv[i + 4]) : kBlack];
            saves::set_title(argv[i + 2], gi.tdata_saves);
            int n = 0;
            std::wstring made, err;
            static const saves::Signing none[] = {{}};
            bool ok = saves::resign(saves::our_root(argv[i + 1]), argv[i + 3], gi.resign ? gi.resign : none, &n, &made, &err);
            wprintf(L"resign: %ls, %d files signed again, backup %ls %ls\n", ok ? L"ok" : L"failed", n, made.c_str(), err.c_str());
            fflush(stdout);
            return ok ? 0 : 1;
        }
        // tests: --saves backup | restore | import DIR, after --module: the Saves page's actions without their questions;
        // then the saves and backups into saves_test.txt
        if (!wcscmp(argv[i], L"--saves") && i + 1 < argc) {
            refresh_saves();
            if (!wcscmp(argv[i + 1], L"import") && i + 2 < argc) g.import_root = saves::find_root(argv[i + 2]), saves_action(kAskImportFolder);
            else if (!wcscmp(argv[i + 1], L"restore")) g.restore_index = 0, saves_action(kAskRestore);
            else if (!wcscmp(argv[i + 1], L"backup")) saves_action(0);
            std::wstring seen; // resign: its job as the page runs it (the window's timer stepped here), a progress line seen
            if (!wcscmp(argv[i + 1], L"resign"))
                for (saves_action(kAskResign); resigning(); Sleep(100))
                    if (resign_tick(), g.save_status.find(L'%') != std::wstring::npos) seen = g.save_status;
            refresh_saves();
            FILE *f = _wfopen((g.dir + L"\\saves_test.txt").c_str(), L"w, ccs=UTF-8");
            if (f) {
                fwprintf(f, L"%ls: %d saves, %d backups; %ls\n", game().key, (int)g.slots.size(), (int)g.backups.size(), g.save_status.c_str());
                for (const saves::Slot &sl : g.slots) fwprintf(f, L"  %ls (%ls)\n", sl.name.c_str(), sl.folder.c_str());
                if (!seen.empty()) fwprintf(f, L"  while: %ls\n", seen.c_str());
                fclose(f);
            }
            return g.save_status_bad ? 1 : 0;
        }
        if (!wcscmp(argv[i], L"--check-game") && i + 2 < argc) { // tests: DIR OUT, what install::check_game makes of DIR
            const install::GameCheck c = install::check_game(argv[i + 1]);
            FILE *f = nullptr;
            if (_wfopen_s(&f, argv[i + 2], L"w, ccs=UTF-8") || !f) return 1;
            fwprintf(f, L"%d %d %ls\n", c.ok() ? 1 : 0, (int)(c.ok() ? c.edition : install::Edition::None), c.detail.c_str());
            fclose(f);
            return 0;
        }
        if (!wcscmp(argv[i], L"--identify-image") && i + 2 < argc) { // tests: ISO OUT, what install::identify_image makes of ISO
            const install::ImageInfo im = install::identify_image(argv[i + 1]);
            FILE *f = nullptr;
            if (_wfopen_s(&f, argv[i + 2], L"w, ccs=UTF-8") || !f) return 1;
            fwprintf(f, L"kind %d edition %d fault %d bytes %llu %ls\n", (int)im.kind, (int)im.check.edition, (int)im.check.fault,
                     (unsigned long long)im.bytes, im.check.detail.c_str());
            fclose(f);
            return 0;
        }
        if (!wcscmp(argv[i], L"--update") && i + 1 < argc) { // tests (with --module doa1 | doa2 before it): install DIR | export
            // DIR | uninstall, then the state and what is installed into update_test.txt (Dead or Alive's launcher's)
            const std::wstring what = argv[i + 1], dir = i + 2 < argc ? argv[i + 2] : L"";
            if (what == L"install") g.dlc_dir = dir, install_update_now();
            else if (what == L"export") export_update_now(dir);
            else if (what == L"uninstall") g.uninstall_id = L"$u", g.uninstall_name = S(Str::TuRow), uninstall_now();
            g.tu_state = install::update_state(save_hdd());
            g.content = install::installed_content(save_hdd(), game().title_id);
            FILE *f = _wfopen((g.dir + L"\\update_test.txt").c_str(), L"w, ccs=UTF-8");
            if (f) {
                fwprintf(f, L"%ls: state %d; %ls\n", what.c_str(), (int)g.tu_state, g.dlc_result.c_str());
                for (const install::ContentItem &c : g.content) fwprintf(f, L"  %ls %ls %llu\n", c.id.c_str(), c.name.c_str(), c.bytes);
                fclose(f);
            }
            return g.dlc_bad ? 1 : 0;
        }
        if (!wcscmp(argv[i], L"--install-dlc") && i + 4 < argc) { // tests: SRC HDD EDITION OUT, install::install_dlc (EDITION: its number)
            const install::DlcResult r = install::install_dlc(argv[i + 1], argv[i + 2], (install::Edition)_wtoi(argv[i + 3]));
            FILE *f = nullptr;
            if (_wfopen_s(&f, argv[i + 4], L"w, ccs=UTF-8") || !f) return 1;
            fwprintf(f, L"%d %d %ls\n", r.state == install::DlcResult::Done ? 1 : 0, r.update ? 1 : 0, r.error.c_str());
            fclose(f);
            return 0;
        }
        if (!wcscmp(argv[i], L"--extract") && i + 2 < argc) {
            if (AttachConsole(ATTACH_PARENT_PROCESS)) freopen("CONOUT$", "w", stdout);
            install::Progress pr;
            DWORD t0 = GetTickCount();
            install::extract(argv[i + 1], argv[i + 2], pr);
            wprintf(L"state %d, %d of %d files, %llu of %llu bytes, %.1f s: %ls\n", pr.state.load(), pr.files.load(),
                    pr.file_count.load(), (unsigned long long)pr.done.load(), (unsigned long long)pr.total.load(),
                    (GetTickCount() - t0) / 1000.0, pr.message.c_str());
            fflush(stdout);
            return pr.state == 2 ? 0 : 1;
        }
        if (!wcscmp(argv[i], L"--iso") && i + 1 < argc) snap_iso = argv[i + 1]; // with --snap: this image chosen (set_image below)
        if (!wcscmp(argv[i], L"--dlc-iso") && i + 1 < argc) snap_dlc_iso = argv[i + 1]; // with --snap: the packs card's image
        if (!wcscmp(argv[i], L"--show-ask") && i + 1 < argc) g.ask = _wtoi(argv[i + 1]); // with --snap: a confirmation (4 reset)
        if (!wcscmp(argv[i], L"--snap-bottom")) g.snap_bottom = true, g.page_scroll = g.scroll_target = 100000; // the page scrolled to its end (the first drawing finds where that is)
        if (!wcscmp(argv[i], L"--as-running")) g.as_running = true; // with --snap: as if a game ran
        if (!wcscmp(argv[i], L"--as-unsaved")) game_ini_set("seamfill", game_ini("seamfill") == "1" ? "0" : "1"); // with --snap: a change not saved
        if (!wcscmp(argv[i], L"--music-list")) g.music_list = true; // with --snap: the music row's song list open
        if (!wcscmp(argv[i], L"--music-sim") && i + 1 < argc) g_music_sim = argv[i + 1]; // with --snap: g_music_sim
        if (!wcscmp(argv[i], L"--tab") && i + 1 < argc) g.ctl_tab = _wtoi(argv[i + 1]); // with --snap: the Controls page's tab
        if (!wcscmp(argv[i], L"--hits") && i + 1 < argc) g_hits_out = argv[i + 1]; // with --snap: the click areas (write_hits)
        if (!wcscmp(argv[i], L"--overflow") && i + 1 < argc) g_overflow_out = argv[i + 1], g_note_overflow = true; // with --snap: text that does not fit (write_overflow)
        if (!wcscmp(argv[i], L"--page") && i + 1 < argc) // tests: the window opens on page N (tools/launcher_clicks.ps1)
            g.page = (Page)std::min(std::max(_wtoi(argv[i + 1]), 0), kPageCount - 1);
        if (!wcscmp(argv[i], L"--show-list") && i + 1 < argc) { // with --snap: a drop-down list open (gpu | series | res | mode | aspect | window | padmapN)
            const wchar_t *v = argv[i + 1];
            if (!wcsncmp(v, L"padmap", 6) && v[6]) g.list_open = kHitPadMap + _wtoi(v + 6) * 16;
            else g.list_open = !wcscmp(v, L"gpu")    ? kHitGpu
                             : !wcscmp(v, L"series") ? kHitSeries
                            : !wcscmp(v, L"mode")   ? kHitMode
                            : !wcscmp(v, L"aspect") ? kHitAspect
                            : !wcscmp(v, L"window") ? kHitWin
                            : !wcscmp(v, L"shadow") ? kHitShadow
                            : !wcscmp(v, L"aniso")  ? kHitAniso
                            : !wcscmp(v, L"aa")     ? kHitAa
                            : !wcscmp(v, L"language") ? kHitSysLang
                            : !wcscmp(v, L"padmap") ? kHitPadMap
                            : !wcscmp(v, L"uninstall") ? kHitUninstall
                            : !wcscmp(v, L"copy") ? kHitCopyFrom
                                                    : kHitResList;
        }
        if (!wcscmp(argv[i], L"--show-help") && i + 1 < argc) // with --snap: open a "?" panel (image | installed | register | dlc | N: kSettingHelp's Nth)
            g.help = !wcscmp(argv[i + 1], L"image")       ? kHitHelpImage
                     : !wcscmp(argv[i + 1], L"installed") ? kHitHelpInstalled
                     : !wcscmp(argv[i + 1], L"register")  ? kHitHelpRegister
                     : !wcscmp(argv[i + 1], L"dlc")       ? kHitHelpDlc
                                                          : kHitHelpSet + _wtoi(argv[i + 1]);
        if (!wcscmp(argv[i], L"--game") && i + 1 < argc) { // with --snap: this game folder
            g.game = game_in(argv[i + 1]);
            set_dest(argv[i + 1]);
        }
        if (!wcscmp(argv[i], L"--module") && i + 1 < argc) { // with --snap; the saved choice stays as it was
            switch_module(game_by_key(argv[i + 1]), false);
        }
        if (!wcscmp(argv[i], L"--test-free") && i + 1 < argc) g.test_free_gb = _wtof(argv[i + 1]); // tests: before --migrate-ask; the music row's space
        if ((!wcscmp(argv[i], L"--migrate") || !wcscmp(argv[i], L"--migrate-ask")) && i + 1 < argc) {
            std::wstring why;
            if (!migrate::scan(argv[i + 1], &g.migrate, &why)) {
                wprintf(L"migrate: %ls\n", why.c_str());
                return 2;
            }
            if (!wcscmp(argv[i], L"--migrate-ask")) g.ask = kAskMigrate;
            else {
                std::wstring report;
                const bool ok = migrate::apply(g.migrate, &report);
                wprintf(L"migrate: %ls\n", report.c_str());
                wprintf(L"shown game: %ls (%ls)\n", g.game.c_str(), g.game_ok ? L"ready" : L"not ready"); // what Play sees now
                return ok ? 0 : 1;
            }
        }
        if (!wcscmp(argv[i], L"--shortcut") && i + 2 < argc) // tests: game KEY's shortcut made in DIR (not the desktop)
            return make_shortcut(game_by_key(argv[i + 1]), argv[i + 2]) ? 0 : 1;
        if (!wcscmp(argv[i], L"--copy-from") && i + 1 < argc) g.copy_from = game_by_key(argv[i + 1]); // with --show-ask 16
        if (!wcscmp(argv[i], L"--copy-now") && i + 1 < argc) { // tests, after --module and --copy-from: page N copied, saved
            const Page p = (Page)_wtoi(argv[i + 1]);
            if (!can_copy(p, g.copy_from)) return 2;
            for (Str s : copy_settings(p, g.copy_from, true)) wprintf(L"not copied: %d\n", (int)s);
            return save_settings() ? 0 : 1;
        }
        if (!wcscmp(argv[i], L"--virtual-pads") && i + 1 < argc) g.virtual_pads = _wtoi(argv[i + 1]); // tests: pads SDL makes up
        if (!wcscmp(argv[i], L"--virtual-unknown") && i + 1 < argc) g.virtual_unknown = _wtoi(argv[i + 1]);
        if (!wcscmp(argv[i], L"--lang") && i + 1 < argc) g_lang = !wcscmp(argv[i + 1], L"en") ? Lang::En : Lang::Zh;
        if (!wcscmp(argv[i], L"--dup-pick") && i + 1 < argc) { // with --snap: row N's Remove pressed (its confirmation)
            refresh_saves();
            g.dup_pick = _wtoi(argv[i + 1]), g.ask = kAskRemoveDup;
        }
        if (!wcscmp(argv[i], L"--dup-remove-now") && i + 1 < argc) { // with --snap: row N's removal confirmed
            refresh_saves();
            g.dup_pick = _wtoi(argv[i + 1]);
            saves_action(kAskRemoveDup);
        }
        if (!wcscmp(argv[i], L"--delete-account") && i + 1 < argc) g.delete_account = argv[i + 1], g.ask = kAskDeleteAccount; // with --snap: its confirmation
        if (!wcscmp(argv[i], L"--scroll") && i + 1 < argc) g.page_scroll = g.scroll_target = (float)_wtof(argv[i + 1]); // with --snap: the page scrolled down
        if (!wcscmp(argv[i], L"--help-scroll") && i + 1 < argc) g.help_for = g.help, g.help_scroll = g.help_target = (float)_wtof(argv[i + 1]); // with --snap, after --show-help
        if (!wcscmp(argv[i], L"--mouse") && i + 2 < argc) g.mouse_x = (float)_wtof(argv[i + 1]), g.mouse_y = (float)_wtof(argv[i + 2]); // with --snap: the mouse there (a cut text's tip)
        if (!wcscmp(argv[i], L"--mdl2")) g_icon_font = L"Segoe MDL2 Assets";
        if (!wcscmp(argv[i], L"--fonts-basic")) g_fonts_basic = true;
        if (!wcscmp(argv[i], L"--monitor") && i + 1 < argc) { // with --snap: as if the monitor were WxH (the shape list)
            int w = 0, h = 0;
            if (swscanf_s(argv[i + 1], L"%dx%d", &w, &h) == 2) init_monitor_aspect(w, h);
        }
    }
    if (g_lang == Lang::Zh && !zh_font()) g_lang = Lang::En; // no Chinese font (Wine on Linux): English, not boxes
    check_game();
    if (!snap_iso.empty()) set_image(snap_iso); // after the game and the language: its line says which
    if (!snap_dlc_iso.empty()) set_dlc_image(snap_dlc_iso);
    for (int i = 1; i < argc; i++)
        if (!wcscmp(argv[i], L"--import-now")) online_import(); // with --snap, before it on the line: the Import button pressed
        else if (!wcscmp(argv[i], L"--dash-now")) open_dashboard(); // the same, the Xbox Live button
        else if (!wcscmp(argv[i], L"--rebuild-now")) rebuild_console(); // the same, Rebuild (confirmed)
        else if (!wcscmp(argv[i], L"--delete-account-now") && i + 1 < argc) g.delete_account = argv[i + 1], delete_account(); // an account's Delete (confirmed)
        else if (!wcscmp(argv[i], L"--snap") && i + 1 < argc)
            return snap(argv[i + 1], i + 2 < argc && argv[i + 2][0] != L'-' ? _wtoi(argv[i + 2]) : 0);

    WNDCLASSEXW wc = {sizeof wc};
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    wc.lpszClassName = L"NgbLauncher";
    RegisterClassExW(&wc);
    // the window at 1180x700 DIPs, centred on the primary monitor's work area
    UINT dpi = GetDpiForSystem();
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, MulDiv((int)kW, dpi, 96), MulDiv((int)kH, dpi, 96)};
    AdjustWindowRectExForDpi(&r, style, FALSE, 0, dpi);
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int w = r.right - r.left, hgt = r.bottom - r.top;
    g.hwnd = CreateWindowExW(0, wc.lpszClassName, window_title().c_str(), style, work.left + std::max(0, (int)(work.right - work.left - w) / 2),
                             work.top + std::max(0, (int)(work.bottom - work.top - hgt) / 2), w, hgt, nullptr, nullptr, inst, nullptr);
    ShowWindow(g.hwnd, show);
    for (int i = 1; i < argc; i++) // tests (tools/launcher_busy.ps1): an install that only waits for Cancel or the window's close,
        if (!wcscmp(argv[i], L"--test-install")) { // to try what the launcher allows meanwhile (nothing is written)
            g.prog.total = 1ull << 30, g.prog.done = 1ull << 28, g.prog.file_count = 8, g.prog.files = 2, g.prog.cancel = false, g.prog.state = 1;
            g.worker = std::thread([] {
                while (!g.prog.cancel) Sleep(50);
                g.prog.state = 4;
            });
            SetTimer(g.hwnd, kTimerInstall, 100, nullptr);
        }
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    musiclib::cancel(); // the music row's work stopped (a song being converted dropped) before the program ends
    return 0;
}
