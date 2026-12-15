// The player's music as the console's soundtracks (soundtrack.h; project/docs/42).
#include "audio/soundtrack.h"

#include "audio/st_db.h"
#include "common.h"

#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propsys.h>

#include <algorithm>
#include <cwctype>
#include <map>
#include <mutex>
#include <vector>

namespace soundtrack {
namespace {

// The console's own copies of a CD (a player's, 2026-12-15: format 0x161, 24000 bytes a second) are WMA 2 at 192 kbps,
// 44.1 kHz stereo: what a converted song is made as. In each converted song's cache name: a new converter makes them again.
constexpr UINT32 kKbps = 192, kRate = 44100, kConverter = 1;
const wchar_t *const kMusicFiles[] = {L".mp3", L".m4a", L".mp4", L".aac", L".adts", L".wma", L".wav", L".flac", L".3gp"};

// Media Foundation, loaded when there is a music folder (Windows N editions without the Media Feature Pack, and Wine,
// may lack it: then only the soundtracks that need no conversion are there)
struct Mf {
    HRESULT(WINAPI *startup)(ULONG, DWORD);
    HRESULT(WINAPI *create_media_type)(IMFMediaType **);
    HRESULT(WINAPI *create_attributes)(IMFAttributes **, UINT32);
    HRESULT(WINAPI *source_reader)(LPCWSTR, IMFAttributes *, IMFSourceReader **);
    HRESULT(WINAPI *sink_writer)(LPCWSTR, IMFByteStream *, IMFAttributes *, IMFSinkWriter **);
    HRESULT(WINAPI *audio_types)(REFGUID, DWORD, IMFAttributes *, IMFCollection **);
    HRESULT(WINAPI *get_service)(IUnknown *, REFGUID, REFIID, LPVOID *);
    bool load()
    {
        HMODULE plat = LoadLibraryW(L"mfplat.dll"), rw = LoadLibraryW(L"mfreadwrite.dll"), mf = LoadLibraryW(L"mf.dll");
        if (!plat || !rw || !mf) return false;
        *(FARPROC *)&startup = GetProcAddress(plat, "MFStartup");
        *(FARPROC *)&create_media_type = GetProcAddress(plat, "MFCreateMediaType");
        *(FARPROC *)&create_attributes = GetProcAddress(plat, "MFCreateAttributes");
        *(FARPROC *)&source_reader = GetProcAddress(rw, "MFCreateSourceReaderFromURL");
        *(FARPROC *)&sink_writer = GetProcAddress(rw, "MFCreateSinkWriterFromURL");
        *(FARPROC *)&audio_types = GetProcAddress(mf, "MFTranscodeGetAudioOutputAvailableTypes");
        *(FARPROC *)&get_service = GetProcAddress(mf, "MFGetService");
        return startup && create_media_type && create_attributes && source_reader && sink_writer && audio_types && get_service &&
               SUCCEEDED(startup(MF_VERSION, MFSTARTUP_LITE));
    }
} g_mf;

template <class T> struct Com {
    T *p = nullptr;
    Com() = default;
    Com(const Com &) = delete;
    Com &operator=(const Com &) = delete;
    ~Com() { if (p) p->Release(); }
    T **operator&() { return &p; }
    T *operator->() const { return p; }
    operator T *() const { return p; }
};

std::mutex g_mu;
bool g_on;                                   // a music folder: ST.DB and the songs below come from here
std::wstring g_cache;                        // <the port's folder>\cache\music
std::wstring g_db;                           // the ST.DB the games read now
std::map<std::string, std::wstring> g_songs; // "\tdata\fffe0000\music\%04x\%08x.wma" -> the host file
std::vector<stdb::Soundtrack> g_tracks;      // what g_db holds
int g_db_version;
bool g_can_convert;                          // a WMA encoder (the worker's first look)

std::wstring lower(std::wstring s)
{
    for (wchar_t &c : s) c = (wchar_t)towlower(c);
    return s;
}
std::u16string u16(const std::wstring &w) { return std::u16string(w.begin(), w.end()); }
std::wstring leaf(const std::wstring &p)
{
    const size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? p : p.substr(s + 1);
}
std::string song_path(uint32_t song)
{
    char b[64];
    snprintf(b, sizeof b, "\\tdata\\fffe0000\\music\\%04x\\%08x.wma", song >> 16, song);
    return b;
}
bool exists(const std::wstring &p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
std::vector<uint8_t> read_file(const std::wstring &p)
{
    std::vector<uint8_t> d;
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return d;
    LARGE_INTEGER n = {};
    if (GetFileSizeEx(h, &n) && n.QuadPart < (64 << 20)) {
        d.resize((size_t)n.QuadPart);
        DWORD got = 0;
        if (!ReadFile(h, d.data(), (DWORD)d.size(), &got, nullptr) || got != d.size()) d.clear();
    }
    CloseHandle(h);
    return d;
}
bool write_file(const std::wstring &p, const void *data, size_t n)
{
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    const bool ok = WriteFile(h, data, (DWORD)n, &put, nullptr) && put == n;
    CloseHandle(h);
    return ok;
}

// A soundtrack id not in use, from want on: the song files' folder number is its low 16 bits (XOpenSoundtrackSong's
// "%04x\\%08x.WMA" of the song id's high and whole words), so ids stay within them
uint32_t free_id(uint32_t want)
{
    for (uint32_t id = want & 0xFFFF;; id = (id + 1) & 0xFFFF)
        if (std::none_of(g_tracks.begin(), g_tracks.end(), [&](const stdb::Soundtrack &t) { return t.id == id; })) return id;
}
// The same 16 bits for the same name each run: a soundtrack's and a song's ids stay when others are added or taken away
// (a game may keep them in its saves: Xtreme's playlists)
uint32_t stable16(const std::wstring &s)
{
    uint32_t h = 2166136261u;
    for (wchar_t c : s) h = (h ^ c) * 16777619u;
    return (h ^ h >> 16) & 0xFFFF;
}

// Under g_mu: g_tracks written as the next ST.DB, which the games' next look at it reads (XAPI opens it each time)
void publish()
{
    const std::vector<uint8_t> db = stdb::build(g_tracks);
    const std::wstring path = g_cache + L"\\ST_" + std::to_wstring(g_db_version++) + L".DB";
    if (!write_file(path, db.data(), db.size())) {
        logf("[soundtrack] cannot write %s (error %lu)", narrow(path).c_str(), GetLastError());
        return;
    }
    if (!g_db.empty()) DeleteFileW(g_db.c_str()); // fails while a game still reads it: then at the next start
    g_db = path;
}

// ---- A music file made ready: the console's WMA as it is, anything else converted --------------------------------
struct Ready {
    std::wstring host;
    uint32_t ms = 0;
    std::u16string title;
};

std::wstring cache_key(const std::wstring &file, const WIN32_FILE_ATTRIBUTE_DATA &a)
{
    uint64_t h = 1469598103934665603ull;
    auto add = [&](const void *p, size_t n) {
        for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 1099511628211ull;
    };
    const std::wstring l = lower(file);
    add(l.data(), l.size() * 2);
    add(&a.nFileSizeLow, 4), add(&a.nFileSizeHigh, 4), add(&a.ftLastWriteTime, 8), add(&kConverter, 4);
    wchar_t b[24];
    swprintf(b, 24, L"%016llx", (unsigned long long)h);
    return b;
}

// The cache's note of a song: "direct" (the file as it is) or "wma", its length in ms, its title (UTF-8 lines)
bool read_note(const std::wstring &path, bool &direct, Ready &r)
{
    const std::vector<uint8_t> d = read_file(path);
    const std::string s(d.begin(), d.end());
    const size_t a = s.find('\n'), b = a == std::string::npos ? a : s.find('\n', a + 1);
    if (b == std::string::npos) return false;
    direct = s.compare(0, a, "direct") == 0;
    r.ms = (uint32_t)strtoul(s.c_str() + a + 1, nullptr, 10);
    r.title = u16(widen(s.substr(b + 1)));
    return r.ms > 0;
}

// The source's length, title and whether the console's decoder plays it as it is (WMA 1 or 2, at most stereo, 48 kHz)
bool probe(const std::wstring &file, uint32_t &ms, std::u16string &title, bool &direct)
{
    Com<IMFSourceReader> r;
    if (FAILED(g_mf.source_reader(file.c_str(), nullptr, &r))) return false;
    PROPVARIANT v;
    PropVariantInit(&v);
    if (FAILED(r->GetPresentationAttribute(MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &v))) return false;
    ms = (uint32_t)(v.uhVal.QuadPart / 10000);
    PropVariantClear(&v);
    Com<IMFMediaType> t;
    if (FAILED(r->GetNativeMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &t))) return false;
    GUID sub = {};
    UINT32 ch = 0, rate = 0;
    t->GetGUID(MF_MT_SUBTYPE, &sub);
    t->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
    t->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
    direct = (sub.Data1 == 0x160 || sub.Data1 == 0x161) && ch <= 2 && rate <= 48000 && _wcsicmp(file.c_str() + file.size() - 4, L".wma") == 0;
    title.clear();
    Com<IMFMediaSource> src;
    Com<IPropertyStore> ps;
    if (SUCCEEDED(r->GetServiceForStream(MF_SOURCE_READER_MEDIASOURCE, GUID_NULL, IID_PPV_ARGS(&src))) &&
        SUCCEEDED(g_mf.get_service(src, MF_PROPERTY_HANDLER_SERVICE, IID_PPV_ARGS(&ps)))) {
        static const PROPERTYKEY kTitle = {{0xF29F85E0, 0x4FF9, 0x1068, {0xAB, 0x91, 0x08, 0x00, 0x2B, 0x27, 0xB3, 0xD9}}, 2};
        PROPVARIANT tv;
        PropVariantInit(&tv);
        if (SUCCEEDED(ps->GetValue(kTitle, &tv)) && tv.vt == VT_LPWSTR && tv.pwszVal && *tv.pwszVal) title = u16(tv.pwszVal);
        PropVariantClear(&tv);
    }
    if (title.empty()) {
        std::wstring n = leaf(file);
        title = u16(n.substr(0, n.find_last_of(L'.')));
    }
    return ms > 0;
}

// The encoder's WMA 2 type nearest kRate stereo at kKbps
bool wma_type(IMFMediaType **out)
{
    Com<IMFCollection> types;
    if (FAILED(g_mf.audio_types(MFAudioFormat_WMAudioV8, MFT_ENUM_FLAG_ALL, nullptr, &types))) return false;
    DWORD n = 0;
    types->GetElementCount(&n);
    int best = INT_MAX;
    for (DWORD i = 0; i < n; i++) {
        Com<IUnknown> u;
        IMFMediaType *t = nullptr;
        if (FAILED(types->GetElement(i, &u)) || FAILED(u->QueryInterface(IID_PPV_ARGS(&t)))) continue;
        UINT32 ch = 0, rate = 0, bytes = 0;
        t->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
        t->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
        t->GetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, &bytes);
        const int score = (ch == 2 ? 0 : 1 << 20) + (rate == kRate ? 0 : 1 << 19) + abs((int)(bytes * 8 / 1000) - (int)kKbps);
        if (score < best) {
            best = score;
            if (*out) (*out)->Release();
            *out = t;
        } else {
            t->Release();
        }
    }
    return *out != nullptr;
}

bool convert(const std::wstring &in, const std::wstring &out)
{
    Com<IMFMediaType> wma, pcm, got;
    if (!wma_type(&wma)) return false;
    UINT32 ch = 2, rate = kRate;
    wma->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
    wma->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
    Com<IMFSourceReader> r;
    if (FAILED(g_mf.source_reader(in.c_str(), nullptr, &r))) return false;
    r->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
    r->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    // the reader decodes and converts to the encoder's rate and channels
    if (FAILED(g_mf.create_media_type(&pcm))) return false;
    pcm->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    pcm->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    pcm->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, ch);
    pcm->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
    pcm->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, ch * 2);
    pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, ch * 2 * rate);
    if (FAILED(r->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, pcm)) ||
        FAILED(r->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &got)))
        return false;
    Com<IMFSinkWriter> w;
    DWORD stream = 0;
    if (FAILED(g_mf.sink_writer(out.c_str(), nullptr, nullptr, &w)) || FAILED(w->AddStream(wma, &stream)) ||
        FAILED(w->SetInputMediaType(stream, got, nullptr)) || FAILED(w->BeginWriting()))
        return false;
    for (;;) {
        DWORD flags = 0;
        LONGLONG ts = 0;
        Com<IMFSample> s;
        if (FAILED(r->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, &ts, &s))) return false;
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
        if (s && FAILED(w->WriteSample(stream, s))) return false;
    }
    return SUCCEEDED(w->Finalize());
}

// The worker's Media Foundation work (the encoder check, reading and converting files not in the cache) waits until the
// game has shown frames for music_convert_at seconds: beside the start it slowed it (DOAX on the integrated GPU, 200 songs
// not converted: first frame 0.73 -> 0.82 s with only the conversions waiting, 0.76 -> 0.86 s with nothing waiting;
// run/st_boot*). The songs in the cache are in the list from start() already, and a game that reads the list once at its
// start shows the songs converted in this run only from its next start anyway.
void wait_for_game()
{
    static bool waited;
    if (waited) return;
    waited = true;
    if (g_cfg.music_convert_at <= 0) return;
    const ULONGLONG t0 = GetTickCount64();
    while (g_frame_count.load() == 0 && GetTickCount64() - t0 < 60000) Sleep(100);
    Sleep((DWORD)g_cfg.music_convert_at * 1000);
    logf("[soundtrack] the music folder's files are looked at from now on (%d s after the game's first frame)",
         g_cfg.music_convert_at);
}

// cached_only: from the cache's note alone (no Media Foundation; at the start, before the game runs)
bool make_ready(const std::wstring &file, Ready &r, std::vector<std::wstring> &used, bool cached_only = false)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &a)) return false;
    const std::wstring key = cache_key(file, a), base = g_cache + L"\\" + key, note = base + L".txt", wma = base + L".wma";
    used.push_back(key);
    bool direct = false;
    if (read_note(note, direct, r) && (direct || exists(wma))) {
        r.host = direct ? file : wma;
        return true;
    }
    if (cached_only) return false;
    if (!probe(file, r.ms, r.title, direct)) {
        logf("[soundtrack] %s: not a music file Windows can read", narrow(file).c_str());
        return false;
    }
    if (!direct && !g_can_convert) return false;
    if (!direct) {
        const DWORD t0 = GetTickCount();
        const std::wstring part = base + L".part.wma"; // Media Foundation picks the container by the extension
        if (!convert(file, part) || !MoveFileExW(part.c_str(), wma.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileW(part.c_str());
            logf("[soundtrack] %s: could not be converted", narrow(file).c_str());
            return false;
        }
        logf("[soundtrack] %s: %.0f s converted in %lu ms", narrow(file).c_str(), r.ms / 1000.0, GetTickCount() - t0);
    }
    const std::string n = std::string(direct ? "direct" : "wma") + "\n" + std::to_string(r.ms) + "\n" +
                          narrow(std::wstring(r.title.begin(), r.title.end()));
    write_file(note, n.data(), n.size());
    r.host = direct ? file : wma;
    return true;
}

// ---- The music folder ---------------------------------------------------------------------------------------------
bool music_file(const std::wstring &name)
{
    const size_t dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    const std::wstring ext = lower(name.substr(dot));
    return std::find_if(std::begin(kMusicFiles), std::end(kMusicFiles), [&](const wchar_t *e) { return ext == e; }) !=
           std::end(kMusicFiles);
}
bool hex4(const std::wstring &n) { return n.size() == 4 && std::all_of(n.begin(), n.end(), iswxdigit); }

struct Folder {
    std::wstring path, name;
    std::vector<std::wstring> files;
};

// Each folder with music files, in name order, its files in name order. Skipped: the console soundtracks' own song
// folders (0000, 0001... beside an ST.DB).
void scan(const std::wstring &dir, const std::wstring &name, bool skip_hex, std::vector<Folder> &out)
{
    std::vector<std::wstring> subdirs, files;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(skip_hex && hex4(n))) subdirs.push_back(n);
        } else if (music_file(n)) {
            files.push_back(n);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    auto by_name = [](const std::wstring &a, const std::wstring &b) { return lstrcmpiW(a.c_str(), b.c_str()) < 0; };
    std::sort(files.begin(), files.end(), by_name);
    std::sort(subdirs.begin(), subdirs.end(), by_name);
    if (!files.empty()) {
        Folder f{dir, name, {}};
        for (const std::wstring &n : files) f.files.push_back(dir + L"\\" + n);
        out.push_back(std::move(f));
    }
    for (const std::wstring &s : subdirs) scan(dir + L"\\" + s, s, false, out);
}

// The music files' cache files not used this run (their sources gone or changed): deleted at the end
void prune(const std::vector<std::wstring> &used)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((g_cache + L"\\*.*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    int n = 0;
    do {
        const std::wstring name = fd.cFileName;
        const size_t dot = name.find(L'.');
        if (dot != 16 || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue; // only cache_key's names
        if (std::find(used.begin(), used.end(), name.substr(0, 16)) == used.end() && DeleteFileW((g_cache + L"\\" + name).c_str())) n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (n) logf("[soundtrack] %d cache files of music no longer in the folder deleted", n);
}

// A folder's songs made ready, in its order; false (cached_only) when one is not in the cache yet
bool folder_ready(const Folder &f, bool cached_only, std::vector<Ready> &ready, std::vector<std::wstring> &names,
                  std::vector<std::wstring> &used, int &left_out)
{
    for (const std::wstring &file : f.files) {
        Ready r;
        if (make_ready(file, r, used, cached_only)) ready.push_back(r), names.push_back(leaf(file));
        else if (cached_only) return false;
        else left_out++;
    }
    return true;
}

// The folder's soundtrack(s) added to g_tracks (g_mu held), whole: one a folder (a second and more past the console's
// 504 songs). XGetSoundtrackSongInfo keeps the soundtrack and the song group it read last (0x2820C0, 0x281F00) and does
// not read them again, so one the game has seen must not change (docs/42). Returns the soundtracks added.
int add_folder(const Folder &f, const std::wstring &root, const std::vector<Ready> &ready, const std::vector<std::wstring> &names)
{
    const std::wstring rel = lower(f.path.substr(std::min(f.path.size(), root.size())));
    int added = 0;
    for (size_t first = 0, part = 1; first < ready.size(); first += stdb::kMaxSongs, part++) {
        if (g_tracks.size() >= stdb::kMaxSoundtracks) break;
        stdb::Soundtrack t;
        t.id = free_id(stable16(rel + L"|" + std::to_wstring(part)));
        t.name = stdb::fit_name(u16(f.name));
        if (part > 1) t.name = stdb::fit_name(t.name.substr(0, 27)) + u" " + u16(std::to_wstring(part));
        std::vector<uint32_t> ids;
        for (size_t i = first; i < ready.size() && i < first + stdb::kMaxSongs; i++) {
            uint32_t low = stable16(lower(names[i]));
            while (std::find(ids.begin(), ids.end(), low) != ids.end()) low = (low + 1) & 0xFFFF;
            ids.push_back(low);
            stdb::Song s;
            s.id = t.id << 16 | low;
            s.ms = ready[i].ms;
            s.name = stdb::fit_name(ready[i].title);
            g_songs[song_path(s.id)] = ready[i].host;
            t.songs.push_back(s);
        }
        g_tracks.push_back(std::move(t));
        added++;
    }
    return added;
}

std::vector<std::wstring> g_started; // the folders whose soundtracks start() made from the cache

DWORD WINAPI worker(void *)
{
    { // host code: off the game's CPU, below the game
        DWORD_PTR proc = 0, sys = 0;
        GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
        if (g_game_cpu && (proc & ~g_game_cpu)) SetThreadAffinityMask(GetCurrentThread(), proc & ~g_game_cpu);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    }
    wait_for_game();
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    {
        Com<IMFMediaType> t;
        g_can_convert = wma_type(&t);
    }
    if (!g_can_convert)
        logf("[soundtrack] Windows has no WMA encoder (Media Foundation without it: some Wine / Proton set-ups): the music "
             "folder's WMA files that need no conversion are used, the other music files are left out");
    const std::wstring root = g_cfg.music_dir;
    const DWORD at = GetFileAttributesW(root.c_str());
    if (at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY)) { // a drive not there: its cache kept
        logf("[soundtrack] the music folder %s is not there: only the saves' own soundtracks", narrow(root).c_str());
        CoUninitialize();
        return 0;
    }
    std::vector<Folder> folders;
    scan(root, leaf(root), exists(root + L"\\ST.DB"), folders);
    int songs = 0, tracks = 0, left_out = 0;
    std::vector<std::wstring> used;
    for (const Folder &f : folders) {
        std::vector<Ready> ready;
        std::vector<std::wstring> names;
        folder_ready(f, false, ready, names, used, left_out);
        songs += (int)ready.size();
        if (std::find(g_started.begin(), g_started.end(), f.path) != g_started.end()) continue; // in since the start
        std::lock_guard<std::mutex> lk(g_mu);
        const int added = add_folder(f, root, ready, names);
        tracks += added;
        if (added) publish(); // at the end: what the game has read stays as it was
    }
    logf("[soundtrack] the music folder: %d songs ready (%d soundtracks of them added now, for the next start in the games "
         "that read the list once), %d files left out", songs, tracks, left_out);
    prune(used);
    CoUninitialize();
    return 0;
}

} // namespace

void start(const std::wstring &hdd)
{
    if (g_cfg.music_dir.empty()) return;
    std::lock_guard<std::mutex> lk(g_mu);
    // beside the shader cache, not among the saves (their backups would carry it)
    CreateDirectoryW((g_cfg.port_dir + L"\\cache").c_str(), nullptr);
    g_cache = g_cfg.port_dir + L"\\cache\\music";
    CreateDirectoryW(g_cache.c_str(), nullptr);
    { // the databases and parts of a run before
        WIN32_FIND_DATAW fd;
        for (const wchar_t *pat : {L"\\ST_*.DB", L"\\*.part.wma"}) {
            HANDLE h = FindFirstFileW((g_cache + pat).c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE) continue;
            do DeleteFileW((g_cache + L"\\" + fd.cFileName).c_str());
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    // the saves' own soundtracks, as they are (their songs where they are)
    std::vector<stdb::Soundtrack> own;
    const std::wstring own_db = hdd + L"\\Partition1\\TDATA\\FFFE0000\\MUSIC\\ST.DB";
    if (exists(own_db) && !stdb::parse(read_file(own_db), own)) logf("[soundtrack] %s: not read (not a soundtrack database)", narrow(own_db).c_str());
    g_tracks = own;
    // the music folder's own ST.DB (a console's MUSIC folder): its soundtracks after those, numbered anew
    std::vector<stdb::Soundtrack> copied;
    const std::wstring root = g_cfg.music_dir, copied_db = root + L"\\ST.DB";
    if (exists(copied_db) && !stdb::parse(read_file(copied_db), copied)) logf("[soundtrack] %s: not read (not a soundtrack database)", narrow(copied_db).c_str());
    int copied_songs = 0;
    for (stdb::Soundtrack t : copied) {
        if (g_tracks.size() >= stdb::kMaxSoundtracks) break;
        // the same soundtrack as one of the saves' (the console's MUSIC folder copied to both): once
        if (std::any_of(own.begin(), own.end(), [&](const stdb::Soundtrack &o) {
                return o.id == t.id && o.name == t.name && o.songs.size() == t.songs.size();
            }))
            continue;
        const uint32_t id = free_id(t.id); // its own when free
        std::vector<stdb::Song> songs;
        for (stdb::Song s : t.songs) {
            wchar_t rel[32];
            swprintf(rel, 32, L"\\%04x\\%08x.wma", s.id >> 16, s.id);
            if (!exists(root + rel)) continue; // XOpenSoundtrackSong would fail: left out
            s.id = id << 16 | (s.id & 0xFFFF);
            g_songs[song_path(s.id)] = root + rel;
            songs.push_back(s);
        }
        t.id = id;
        t.songs = songs;
        copied_songs += (int)songs.size();
        g_tracks.push_back(std::move(t));
    }
    // the folders whose songs are all in the cache (converted in a run before): in now, before the game reads the list
    // (Dead or Alive Xtreme reads it once, at its start). Their ids after the console's (those keep theirs), their place
    // first: the game lists no more than 64 songs (0x1C4314), and the music put on the PC is what the player chose here.
    const DWORD t0 = GetTickCount();
    const size_t console_tracks = g_tracks.size();
    int cached_songs = 0;
    const DWORD at = GetFileAttributesW(root.c_str());
    if (at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY)) {
        std::vector<Folder> folders;
        scan(root, leaf(root), exists(copied_db), folders);
        std::vector<std::wstring> used;
        int left_out = 0;
        for (const Folder &f : folders) {
            std::vector<Ready> ready;
            std::vector<std::wstring> names;
            if (!folder_ready(f, true, ready, names, used, left_out) || ready.empty()) continue;
            if (add_folder(f, root, ready, names)) g_started.push_back(f.path), cached_songs += (int)ready.size();
        }
    }
    std::rotate(g_tracks.begin(), g_tracks.begin() + console_tracks, g_tracks.end());
    size_t all = 0;
    for (const stdb::Soundtrack &t : g_tracks) all += t.songs.size();
    publish();
    g_on = true;
    logf("[soundtrack] %d songs of the music folder from the cache (%d folders) in %lu ms; %d songs in all%s",
         cached_songs, (int)g_started.size(), GetTickCount() - t0, (int)all,
         all > 64 ? " (Dead or Alive Xtreme's radio lists the first 64: the PC's folders, then the console's)" : "");
    const bool mf = g_mf.load();
    logf("[soundtrack] music folder %s: the saves' %d soundtracks, its ST.DB's %d (%d songs); its music files %s (cache %s)",
         narrow(root).c_str(), (int)own.size(), (int)copied.size(), copied_songs,
         mf ? "being made ready" : "left out: Windows' Media Foundation is not there", narrow(g_cache).c_str());
    if (mf) CloseHandle(CreateThread(nullptr, 0, worker, nullptr, 0, nullptr));
}

bool redirect(const std::string &rest, std::wstring &host)
{
    if (!g_on) return false;
    std::lock_guard<std::mutex> lk(g_mu);
    static std::vector<std::string> told; // each file's first open logged
    const bool first = std::find(told.begin(), told.end(), rest) == told.end();
    if (rest == "\\tdata\\fffe0000\\music\\st.db") {
        host = g_db;
        if (host.empty()) return false;
        if (std::find(told.begin(), told.end(), narrow(host)) == told.end()) {
            told.push_back(narrow(host));
            size_t n = 0;
            for (const stdb::Soundtrack &t : g_tracks) n += t.songs.size();
            logf("[soundtrack] the game reads the soundtracks: %d with %d songs (%s)", (int)g_tracks.size(), (int)n, narrow(host).c_str());
        }
        return true;
    }
    auto it = g_songs.find(rest);
    if (it == g_songs.end()) return false;
    host = it->second;
    if (first) {
        told.push_back(rest);
        logf("[soundtrack] song %s: %s", rest.c_str() + 22, narrow(host).c_str());
    }
    return true;
}

} // namespace soundtrack
