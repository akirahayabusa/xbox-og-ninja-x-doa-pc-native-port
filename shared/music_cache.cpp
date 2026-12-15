// The player's music files made ready for the console's soundtracks (music_cache.h; project/docs/42).
#include "music_cache.h"

#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propsys.h>

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cwctype>
#include <iterator>
#include <mutex>

namespace music {
namespace {

const wchar_t *const kMusicFiles[] = {L".mp3", L".m4a", L".mp4", L".aac", L".adts", L".wma", L".wav", L".flac", L".3gp"};

// Media Foundation's functions, from its DLLs (not linked: a Windows without them still runs the program)
struct Mf {
    HRESULT(WINAPI *startup)(ULONG, DWORD);
    HRESULT(WINAPI *create_media_type)(IMFMediaType **);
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
        *(FARPROC *)&source_reader = GetProcAddress(rw, "MFCreateSourceReaderFromURL");
        *(FARPROC *)&sink_writer = GetProcAddress(rw, "MFCreateSinkWriterFromURL");
        *(FARPROC *)&audio_types = GetProcAddress(mf, "MFTranscodeGetAudioOutputAvailableTypes");
        *(FARPROC *)&get_service = GetProcAddress(mf, "MFGetService");
        return startup && create_media_type && source_reader && sink_writer && audio_types && get_service &&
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

std::wstring lower(std::wstring s)
{
    for (wchar_t &c : s) c = (wchar_t)towlower(c);
    return s;
}
std::u16string u16(const std::wstring &w) { return std::u16string(w.begin(), w.end()); }
std::string utf8(const std::wstring &w)
{
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
std::wstring from_utf8(const std::string &s)
{
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
bool exists(const std::wstring &p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool hex4(const std::wstring &n) { return n.size() == 4 && std::all_of(n.begin(), n.end(), iswxdigit); }

// The file's full path as Windows spells it: the launcher (its folder dialog) and the game program (--music-dir, an ini
// edited by hand: "E:/Music", ".\music") name the same file alike, so they find each other's conversions
std::wstring full_path(const std::wstring &file)
{
    wchar_t b[1024];
    const DWORD n = GetFullPathNameW(file.c_str(), 1024, b, nullptr);
    return n && n < 1024 ? std::wstring(b, n) : file;
}

std::wstring cache_key(const std::wstring &file, const WIN32_FILE_ATTRIBUTE_DATA &a)
{
    uint64_t h = 1469598103934665603ull;
    auto add = [&](const void *p, size_t n) {
        for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 1099511628211ull;
    };
    const std::wstring l = lower(full_path(file));
    add(l.data(), l.size() * 2);
    add(&a.nFileSizeLow, 4), add(&a.nFileSizeHigh, 4), add(&a.ftLastWriteTime, 8), add(&kConverter, 4);
    wchar_t b[24];
    swprintf(b, 24, L"%016llx", (unsigned long long)h);
    return b;
}

// The cache's note of a file, three UTF-8 lines: "direct" (the file as it is) or "wma", its length in ms, its title; or,
// for a file left out, "bad", why (kBad), its title. Returns Ready (direct: which), a left-out result, or NotInCache.
const char *const kBad[] = {"unreadable", "failed", "noencoder"};
const Result kBadResult[] = {Result::Unreadable, Result::ConvertFailed, Result::NoEncoder};
Result read_note(const std::wstring &path, bool &direct, Song &r)
{
    const std::vector<uint8_t> d = read_file(path);
    const std::string s(d.begin(), d.end());
    const size_t a = s.find('\n'), b = a == std::string::npos ? a : s.find('\n', a + 1);
    if (b == std::string::npos) return Result::NotInCache;
    r.title = u16(from_utf8(s.substr(b + 1)));
    if (s.compare(0, a, "bad") == 0) {
        const std::string why = s.substr(a + 1, b - a - 1);
        for (int i = 0; i < 3; i++)
            if (why == kBad[i]) return kBadResult[i];
        return Result::NotInCache;
    }
    direct = s.compare(0, a, "direct") == 0;
    r.ms = (uint32_t)strtoul(s.c_str() + a + 1, nullptr, 10);
    return r.ms > 0 ? Result::Ready : Result::NotInCache;
}
void write_note(const std::wstring &path, const std::string &first, const std::string &second, const std::u16string &title)
{
    const std::string n = first + "\n" + second + "\n" + utf8(std::wstring(title.begin(), title.end()));
    write_file(path, n.data(), n.size());
}
// A file left out, noted (its title: the file's name, for a file Windows cannot read)
Result note_bad(const std::wstring &path, Result why, const std::wstring &file, Song &r)
{
    if (r.title.empty()) {
        const std::wstring n = leaf(file);
        r.title = u16(n.substr(0, n.find_last_of(L'.')));
    }
    for (int i = 0; i < 3; i++)
        if (kBadResult[i] == why) write_note(path, "bad", kBad[i], r.title);
    return why;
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

Result convert(const std::wstring &in, const std::wstring &out, const std::atomic<bool> *cancel)
{
    Com<IMFMediaType> wma, pcm, got;
    if (!wma_type(&wma)) return Result::ConvertFailed;
    UINT32 ch = 2, rate = kRate;
    wma->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch);
    wma->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
    Com<IMFSourceReader> r;
    if (FAILED(g_mf.source_reader(in.c_str(), nullptr, &r))) return Result::ConvertFailed;
    r->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
    r->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    // the reader decodes and converts to the encoder's rate and channels
    if (FAILED(g_mf.create_media_type(&pcm))) return Result::ConvertFailed;
    pcm->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    pcm->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    pcm->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, ch);
    pcm->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
    pcm->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, ch * 2);
    pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, ch * 2 * rate);
    if (FAILED(r->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, pcm)) ||
        FAILED(r->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &got)))
        return Result::ConvertFailed;
    Com<IMFSinkWriter> w;
    DWORD stream = 0;
    if (FAILED(g_mf.sink_writer(out.c_str(), nullptr, nullptr, &w)) || FAILED(w->AddStream(wma, &stream)) ||
        FAILED(w->SetInputMediaType(stream, got, nullptr)) || FAILED(w->BeginWriting()))
        return Result::ConvertFailed;
    for (;;) {
        if (cancel && cancel->load()) return Result::Cancelled;
        DWORD flags = 0;
        LONGLONG ts = 0;
        Com<IMFSample> s;
        if (FAILED(r->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, &ts, &s))) return Result::ConvertFailed;
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
        if (s && FAILED(w->WriteSample(stream, s))) return Result::ConvertFailed;
    }
    return SUCCEEDED(w->Finalize()) ? Result::Converted : Result::ConvertFailed;
}

} // namespace

bool load_mf()
{
    static std::once_flag once;
    static bool ok;
    std::call_once(once, [] { ok = g_mf.load(); });
    return ok;
}

bool can_encode()
{
    static std::once_flag once;
    static bool ok;
    std::call_once(once, [] {
        Com<IMFMediaType> t;
        ok = load_mf() && wma_type(&t);
    });
    return ok;
}

bool is_music_file(const std::wstring &name)
{
    const size_t dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    const std::wstring ext = lower(name.substr(dot));
    return std::find_if(std::begin(kMusicFiles), std::end(kMusicFiles), [&](const wchar_t *e) { return ext == e; }) !=
           std::end(kMusicFiles);
}

std::wstring leaf(const std::wstring &p)
{
    const size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? p : p.substr(s + 1);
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
        } else if (is_music_file(n)) {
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

Result prepare(const std::wstring &cache, const std::wstring &file, Mode mode, Song &r, std::wstring &key,
               const std::atomic<bool> *cancel, uint32_t *convert_ms)
{
    if (convert_ms) *convert_ms = 0;
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &a)) return Result::Unreadable;
    key = cache_key(file, a);
    const std::wstring base = cache + L"\\" + key, note = base + L".txt", wma = base + L".wma";
    bool direct = false;
    const Result noted = read_note(note, direct, r);
    if (noted == Result::Ready && (direct || exists(wma))) {
        r.host = direct ? file : wma;
        return Result::Ready;
    }
    if (mode == Mode::CacheOnly) return left_out(noted) ? noted : Result::NotInCache;
    r = Song{};
    if (!probe(file, r.ms, r.title, direct)) return note_bad(note, Result::Unreadable, file, r);
    if (!direct && mode == Mode::Look) return Result::NotInCache;
    if (!direct && !can_encode()) return note_bad(note, Result::NoEncoder, file, r);
    Result res = Result::Ready;
    if (!direct) {
        const DWORD t0 = GetTickCount();
        const std::wstring part = base + L".part.wma"; // Media Foundation picks the container by the extension
        res = convert(file, part, cancel);
        if (res == Result::Converted && !MoveFileExW(part.c_str(), wma.c_str(), MOVEFILE_REPLACE_EXISTING)) res = Result::ConvertFailed;
        if (res != Result::Converted) {
            DeleteFileW(part.c_str());
            return res == Result::Cancelled ? res : note_bad(note, res, file, r);
        }
        if (convert_ms) *convert_ms = GetTickCount() - t0;
    }
    write_note(note, direct ? "direct" : "wma", std::to_string(r.ms), r.title);
    r.host = direct ? file : wma;
    return res;
}

CacheLock::CacheLock(const std::wstring &cache)
{
    const std::wstring path = lower(full_path(cache));
    uint64_t h = 1469598103934665603ull;
    for (wchar_t c : path) h = (h ^ (uint16_t)c) * 1099511628211ull;
    wchar_t name[64];
    swprintf(name, 64, L"Local\\HayabusaMusicCache-%016llx", (unsigned long long)h);
    h_ = CreateMutexW(nullptr, FALSE, name);
}
CacheLock::~CacheLock()
{
    if (held_) ReleaseMutex(h_);
    if (h_) CloseHandle(h_);
}
bool CacheLock::try_take()
{
    if (!h_) return held_ = true; // no mutex (out of handles): as before there was one
    const DWORD w = WaitForSingleObject(h_, 0);
    return held_ = w == WAIT_OBJECT_0 || w == WAIT_ABANDONED;
}
void CacheLock::take()
{
    if (!h_) {
        held_ = true;
        return;
    }
    const DWORD w = WaitForSingleObject(h_, INFINITE);
    held_ = w == WAIT_OBJECT_0 || w == WAIT_ABANDONED;
}

int prune(const std::wstring &cache, const std::vector<std::wstring> &used)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((cache + L"\\*.*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        const std::wstring name = fd.cFileName;
        const size_t dot = name.find(L'.');
        if (dot != 16 || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue; // only cache_key's names
        if (std::find(used.begin(), used.end(), name.substr(0, 16)) == used.end() && DeleteFileW((cache + L"\\" + name).c_str())) n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

} // namespace music
