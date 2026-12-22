#include "saves.h"
#include "doa_profile.h"
#include "strings.h"

#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <filesystem>

namespace fs = std::filesystem;

namespace saves {

namespace {

Title g_shown = {L"5443000d", false};       // set_title's (the window's thread)
thread_local const Title *t_own = nullptr; // TitleOnThisThread's
const Title &cur() { return t_own ? *t_own : g_shown; }
// UDATA (the slots) and TDATA (the system save) of the title
std::vector<std::wstring> title_dirs() { return {L"UDATA\\" + cur().id, L"TDATA\\" + cur().id}; }

// An error's text for the page. ec.message() is a new string each call: the old wstring(message().begin(),
// message().end()) paired two of them and crashed (a copy that failed on a link, in a test, 2026-11-13). The text is
// in the system's ANSI code page (Chinese on a Chinese Windows).
std::wstring error_text(const std::error_code &ec)
{
    std::string m = ec.message();
    int n = MultiByteToWideChar(CP_ACP, 0, m.data(), (int)m.size(), nullptr, 0);
    std::wstring w(n > 0 ? n : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_ACP, 0, m.data(), (int)m.size(), &w[0], n);
    return w;
}

// The title's downloadable content beside its system save (Ninja Gaiden 2004's update $u and packs $c)
bool content_entry(const fs::path &p)
{
    std::wstring n = p.filename().wstring();
    return !_wcsicmp(n.c_str(), L"$u") || !_wcsicmp(n.c_str(), L"$c");
}

// A file's or folder's last write, seconds since 1970 (0 if unreadable)
long long written(const fs::path &p)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return 0;
    unsigned long long t = ((unsigned long long)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
    return (long long)((t - 116444736000000000ull) / 10000000ull); // 100 ns since 1601 -> seconds since 1970
}

// "Name=..." from a SaveMeta.xbx (UTF-16 with a byte-order mark)
std::wstring meta_name(const fs::path &meta)
{
    FILE *f = _wfopen(meta.c_str(), L"rb");
    if (!f) return L"";
    wchar_t buf[256] = {};
    size_t n = fread(buf, sizeof(wchar_t), 255, f);
    fclose(f);
    std::wstring s(buf, n);
    if (!s.empty() && s[0] == 0xFEFF) s.erase(0, 1);
    size_t a = s.find(L"Name=");
    if (a == std::wstring::npos) return L"";
    size_t b = s.find_first_of(L"\r\n", a);
    return s.substr(a + 5, b == std::wstring::npos ? std::wstring::npos : b - a - 5);
}

std::wstring stamp()
{
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t b[32];
    swprintf(b, 32, L"%04u-%02u-%02u_%02u-%02u-%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return b;
}

// A new, unused backup folder: <backup_root>\<date>[_note]
fs::path new_backup_dir(const std::wstring &backup_root, const std::wstring &note)
{
    std::wstring name = stamp() + (note.empty() ? L"" : L"_" + note);
    fs::path p = fs::path(backup_root) / name;
    for (int i = 2; fs::exists(p); i++) p = fs::path(backup_root) / (name + L"_" + std::to_wstring(i));
    return p;
}

// What a folder holds; false when it cannot be read to its end (a copy of the part read would pass for the whole)
bool list_dir(const fs::path &dir, std::vector<fs::path> *out, std::wstring *error)
{
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) out->push_back(it->path());
    if (!ec) return true;
    *error = dir.wstring() + L": " + error_text(ec);
    return false;
}

// A file or a folder with all in it. The games mark some files as system files, and Windows does not write over one of
// those with another: what is there gets plain attributes first (the Dead or Alive port's launcher).
bool copy_tree(const fs::path &src, const fs::path &dst, std::wstring *error)
{
    std::error_code ec;
    if (fs::is_directory(src, ec)) {
        fs::create_directories(dst, ec);
        std::vector<fs::path> entries;
        if (!list_dir(src, &entries, error)) return false;
        for (const fs::path &e : entries)
            if (!copy_tree(e, dst / e.filename(), error)) return false;
        return true;
    }
    if (fs::exists(dst, ec)) SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (CopyFileW(src.c_str(), dst.c_str(), FALSE)) return true;
    *error = dst.wstring() + L": " + error_text(std::error_code((int)GetLastError(), std::system_category()));
    return false;
}

bool copy_saves(const fs::path &from, const fs::path &to, std::wstring *error)
{
    std::error_code ec;
    for (const std::wstring &t : title_dirs()) {
        fs::path src = from / t;
        if (!fs::exists(src, ec)) continue;
        fs::create_directories(to / t, ec);
        std::vector<fs::path> entries;
        if (!list_dir(src, &entries, error)) return false;
        for (const fs::path &e : entries)
            if (!content_entry(e) && !copy_tree(e, to / t / e.filename(), error)) return false;
    }
    return true;
}

// Moves root's title folders into `to` (rename; across drives copy, then remove the copied originals)
bool move_saves(const fs::path &root, const fs::path &to, std::wstring *error)
{
    std::error_code ec;
    for (const std::wstring &t : title_dirs()) {
        fs::path dir = root / t;
        if (!fs::exists(dir, ec)) continue;
        fs::create_directories(to / t, ec);
        std::vector<fs::path> entries; // listed first: the folder changes as they move
        if (!list_dir(dir, &entries, error)) return false;
        for (const fs::path &src : entries) {
            if (content_entry(src)) continue;
            fs::path dst = to / t / src.filename();
            fs::rename(src, dst, ec);
            if (!ec) continue;
            ec.clear();
            if (!copy_tree(src, dst, error)) return false;
            fs::remove_all(src, ec); // only once the copy is complete
            if (ec) {
                *error = src.wstring() + L": " + error_text(ec);
                return false;
            }
        }
    }
    return true;
}

} // namespace

void set_title(const std::wstring &title, bool tdata_saves) { g_shown = {title, tdata_saves}; }
Title title() { return cur(); }
TitleOnThisThread::TitleOnThisThread(const Title &t) { t_own = new Title(t); }
TitleOnThisThread::~TitleOnThisThread() { delete t_own, t_own = nullptr; }

namespace {

bool hmac_sha1(const uint8_t *key, size_t klen, const uint8_t *data, size_t len, uint8_t out[20])
{
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    bool ok = !BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) &&
              !BCryptCreateHash(alg, &h, nullptr, 0, (PUCHAR)key, (ULONG)klen, 0) &&
              !BCryptHashData(h, (PUCHAR)data, (ULONG)len, 0) && !BCryptFinishHash(h, out, 20, 0);
    if (h) BCryptDestroyHash(h);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}

// The signature this port gives part of a file (saves.h): the port's keys are 16 zero bytes both; console: bound to the
// console (a second HMAC). False when the part does not fit in the file.
bool port_signature(const std::vector<uint8_t> &b, const SignedPart &part, bool console, uint8_t sig[20])
{
    static const uint8_t zero[16] = {};
    uint8_t inner[20];
    size_t len = part.len ? part.len : b.size() > part.data ? b.size() - part.data : 0;
    if (!len || part.sig + 20 > b.size() || part.data + len > b.size()) return false;
    if (!console) return hmac_sha1(zero, 16, b.data() + part.data, len, sig);
    return hmac_sha1(zero, 16, b.data() + part.data, len, inner) && hmac_sha1(zero, 16, inner, 20, sig);
}

constexpr size_t kMostSave = 64u << 20; // no game's save is near it: a larger file is something else

bool read_all(const fs::path &p, std::vector<uint8_t> &b)
{
    FILE *f = _wfopen(p.c_str(), L"rb");
    if (!f) return false;
    b.clear();
    uint8_t buf[65536];
    size_t n;
    while (b.size() <= kMostSave && (n = fread(buf, 1, sizeof buf, f)) > 0) b.insert(b.end(), buf, buf + n);
    fclose(f);
    return b.size() <= kMostSave;
}

} // namespace

const SignedPart kSignedFirst20 = {0, 20, 0};

// name matches one of the space-separated patterns (case ignored; * any run of characters)
static bool name_matches(const std::wstring &name, const wchar_t *patterns)
{
    auto match = [](const wchar_t *p, const wchar_t *pe, const wchar_t *s, auto &self) -> bool {
        if (p == pe) return !*s;
        if (*p == L'*') return self(p + 1, pe, s, self) || (*s && self(p, pe, s + 1, self));
        return *s && towlower(*p) == towlower(*s) && self(p + 1, pe, s + 1, self);
    };
    for (const wchar_t *p = patterns; *p;) {
        while (*p == L' ') p++;
        const wchar_t *e = p;
        while (*e && *e != L' ') e++;
        if (e > p && match(p, e, name.c_str(), match)) return true;
        p = e;
    }
    return false;
}

bool resign(const std::wstring &root, const std::wstring &backup_root, const Signing *kinds, int *count,
            std::wstring *made, std::wstring *error, std::vector<std::wstring> *not_opened, std::atomic<int> *progress,
            const std::atomic<bool> *cancel)
{
    *count = 0;
    std::error_code ec;
    std::vector<std::pair<fs::path, const Signing *>> files; // the named files in TDATA and in each slot of UDATA
    auto take = [&](const fs::path &dir) {
        for (const auto &f : fs::directory_iterator(dir, ec)) {
            if (!f.is_regular_file(ec)) continue;
            for (const Signing *k = kinds; k->files; k++)
                if (name_matches(f.path().filename().wstring(), k->files) && (k->size ? f.file_size(ec) == k->size : f.file_size(ec) <= kMostSave)) {
                    files.push_back({f.path(), k});
                    break;
                }
        }
    };
    take(fs::path(root) / title_dirs()[1]);
    for (const auto &slot : fs::directory_iterator(fs::path(root) / title_dirs()[0], ec))
        if (slot.is_directory(ec)) take(slot.path());
    struct Fix {
        fs::path file;
        std::vector<std::pair<uint32_t, std::vector<uint8_t>>> sigs; // where, the new 20 bytes
        std::vector<uint8_t> whole; // the whole file instead (a Dead or Alive Ultimate profile made again)
    };
    std::vector<Fix> todo;
    for (const auto &[p, kind] : files) {
        std::vector<uint8_t> b;
        if (!read_all(p, b)) {
            *error = S_with(Str::WhyRead, p.wstring());
            return false;
        }
        Fix fix{p, {}, {}};
        if (kind->doa_profile && !doa_profile::opens(b, doa_profile::kPortAddress)) {
            uint8_t from[6];
            if (!doa_profile::find_address(b, from, progress, cancel) ||
                !doa_profile::encrypt_again(b, from, doa_profile::kPortAddress)) {
                if (cancel && cancel->load()) return false;
                if (not_opened) not_opened->push_back(p.wstring());
                continue; // left as it was: none of an Xbox's addresses opens it
            }
            fix.whole = b;
        }
        bool fits = true; // a file too short for the layout is not a save of this kind: left alone
        for (int i = 0; fits && i < kind->part_count; i++) {
            const SignedPart &part = kind->parts[i];
            uint8_t sig[20];
            fits = port_signature(b, part, kind->console, sig);
            if (fits && memcmp(sig, b.data() + part.sig, 20))
                fix.sigs.push_back({part.sig, std::vector<uint8_t>(sig, sig + 20)});
        }
        if (fits && !fix.whole.empty())
            for (const auto &sg : fix.sigs) memcpy(fix.whole.data() + sg.first, sg.second.data(), 20);
        if (fits && (!fix.sigs.empty() || !fix.whole.empty())) todo.push_back(fix);
    }
    if (cancel && cancel->load()) return false;
    if (todo.empty()) return true;
    if (!backup(root, backup_root, L"before-resign", made, error)) return false;
    for (const Fix &t : todo) {
        FILE *f = _wfopen(t.file.c_str(), L"r+b"); // the same size: written over in place
        bool ok = f != nullptr;
        if (!t.whole.empty()) ok = ok && fwrite(t.whole.data(), 1, t.whole.size(), f) == t.whole.size();
        else
            for (const auto &s : t.sigs)
                ok = ok && !fseek(f, (long)s.first, SEEK_SET) && fwrite(s.second.data(), 1, 20, f) == 20;
        if (f) ok = !fclose(f) && ok;
        if (!ok) {
            *error = S_with(Str::WhyWrite, t.file.wstring());
            return false;
        }
        ++*count;
    }
    return true;
}

std::wstring our_root(const std::wstring &hdd) { return (fs::path(hdd) / L"Partition1").wstring(); }
std::wstring xrevive_root(const std::wstring &folder) { return (fs::path(folder) / L"SaveData\\Ninja Gaiden_ Black\\HddData").wstring(); }

// Saves to speak of: a slot (a folder with SaveMeta.xbx) or the system save. A title folder with only its icons (as
// xRevive's before a first save) has none: importing it would have moved every slot here into a backup and left none.
bool has_saves(const std::wstring &root)
{
    std::error_code ec;
    if (cur().tdata_saves) {
        for (const auto &e : fs::directory_iterator(fs::path(root) / title_dirs()[1], ec))
            if (e.is_regular_file()) return true;
    } else if (fs::exists(fs::path(root) / title_dirs()[1] / L"system.dat", ec)) {
        return true;
    }
    for (const auto &e : fs::directory_iterator(fs::path(root) / title_dirs()[0], ec))
        if (e.is_directory() && fs::exists(e.path() / L"SaveMeta.xbx", ec)) return true;
    return false;
}

std::vector<Slot> slots(const std::wstring &root)
{
    std::vector<Slot> v;
    std::error_code ec;
    for (const auto &e : fs::directory_iterator(fs::path(root) / title_dirs()[0], ec)) {
        if (!e.is_directory()) continue;
        std::wstring name = meta_name(e.path() / L"SaveMeta.xbx");
        if (name.empty()) continue;
        long long t = 0; // the newest file: the games write their data again without touching SaveMeta.xbx
        std::error_code ec2;
        for (const auto &f : fs::directory_iterator(e.path(), ec2)) t = std::max(t, written(f.path()));
        v.push_back({name, t, e.path().filename().wstring()});
    }
    if (cur().tdata_saves)
        for (const auto &e : fs::directory_iterator(fs::path(root) / title_dirs()[1], ec))
            if (e.is_regular_file()) v.push_back({e.path().filename().wstring(), written(e.path()), L""});
    std::sort(v.begin(), v.end(), [](const Slot &a, const Slot &b) { return a.time > b.time; });
    return v;
}

std::wstring find_root(const std::wstring &folder)
{
    for (const wchar_t *sub : {L"", L"\\Partition1", L"\\hdd\\Partition1", L"\\savedata\\Partition1"})
        if (has_saves(folder + sub)) return folder + sub;
    return L"";
}

std::vector<std::vector<Slot>> same_number(const std::vector<Slot> &slots)
{
    std::vector<std::vector<Slot>> by_number(31);
    for (const Slot &s : slots) {
        long n = wcstol(s.name.c_str(), nullptr, 10); // as the game reads it
        if (n >= 1 && n <= 30) by_number[n].push_back(s);
    }
    std::vector<std::vector<Slot>> v;
    for (auto &g : by_number) {
        if (g.size() < 2) continue;
        std::sort(g.begin(), g.end(), [](const Slot &a, const Slot &b) { return a.time < b.time; });
        v.push_back(g);
    }
    return v;
}

bool signed_here(const std::wstring &root, const std::wstring &folder)
{
    std::vector<uint8_t> b;
    uint8_t sig[20];
    return read_all(fs::path(root) / title_dirs()[0] / folder / L"save000.dat", b) && port_signature(b, kSignedFirst20, true, sig) &&
           !memcmp(sig, b.data(), 20);
}

bool remove_duplicate(const std::wstring &root, const std::wstring &folder, const std::wstring &name, std::wstring *error,
                      bool *changed)
{
    *changed = true; // until every check has passed
    // a folder name the game makes (0x328CCB: 12 hex digits), so nothing but a slot folder can be named here
    if (folder.size() != 12 || !std::all_of(folder.begin(), folder.end(), [](wchar_t c) { return iswxdigit(c) != 0; })) {
        *error = folder;
        return false;
    }
    const fs::path dir = fs::path(root) / title_dirs()[0] / folder;
    DWORD a = GetFileAttributesW(dir.c_str());
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) || (a & FILE_ATTRIBUTE_REPARSE_POINT)) {
        *error = dir.wstring();
        return false;
    }
    // the saves as they are now (the game or the player may have changed them since the page was drawn)
    const std::vector<Slot> now = slots(root);
    auto me = std::find_if(now.begin(), now.end(), [&](const Slot &s) { return !_wcsicmp(s.folder.c_str(), folder.c_str()); });
    bool other = false;
    if (me != now.end() && me->name == name) {
        for (const auto &grp : same_number(now))
            if (std::any_of(grp.begin(), grp.end(), [&](const Slot &s) { return !_wcsicmp(s.folder.c_str(), folder.c_str()); }))
                other = grp.size() >= 2;
    }
    if (!other) {
        *error = name;
        return false;
    }
    *changed = false;
    // to the Recycle Bin, as the launcher's own image deletion: the player can take it back from there
    std::wstring from = dir.wstring();
    from.push_back(L'\0'); // a double-null-terminated list
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    int r = SHFileOperationW(&op);
    if (r != 0 || op.fAnyOperationsAborted || GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES) {
        wchar_t b[32];
        swprintf(b, 32, L" (0x%x)", r);
        *error = dir.wstring() + b;
        return false;
    }
    return true;
}

std::vector<Backup> backups(const std::wstring &backup_root)
{
    std::vector<Backup> v;
    std::error_code ec;
    for (const auto &e : fs::directory_iterator(backup_root, ec)) {
        if (!e.is_directory() || !has_saves(e.path().wstring())) continue;
        std::wstring name = e.path().filename().wstring(); // 2026-10-22_14-03-11[_note]
        size_t u = name.find(L'_', 11);
        std::wstring note = u == std::wstring::npos ? L"" : name.substr(u + 1);
        v.push_back({e.path().wstring(), note, written(e.path()), (int)slots(e.path().wstring()).size()});
    }
    std::sort(v.begin(), v.end(), [](const Backup &a, const Backup &b) { return a.dir > b.dir; }); // dated names
    return v;
}

bool backup(const std::wstring &root, const std::wstring &backup_root, const std::wstring &note, std::wstring *made,
            std::wstring *error)
{
    if (!has_saves(root)) {
        *error = S_with(Str::WhyNoSaves, root);
        return false;
    }
    fs::path dir = new_backup_dir(backup_root, note);
    *made = dir.wstring();
    return copy_saves(root, dir, error);
}

bool replace(const std::wstring &from, const std::wstring &to, const std::wstring &backup_root, const std::wstring &note,
             std::wstring *made, std::wstring *error)
{
    if (!has_saves(from)) {
        *error = S_with(Str::WhyNoSaves, from);
        return false;
    }
    made->clear();
    std::error_code ec;
    if (fs::equivalent(from, to, ec)) return true; // the same folder: its saves are here already
    // The new saves are copied whole before anything here is touched, beside the folder they are for, so that only moves
    // on one drive are left to do; should one of those fail, what was moved goes back.
    fs::path stage = to;
    stage += L".new";
    auto drop_stage = [&] { std::error_code e; fs::remove_all(stage, e); };
    drop_stage(); // of a launcher stopped in the middle
    if (!copy_saves(from, stage, error)) {
        drop_stage();
        return false;
    }
    fs::path dir;
    if (has_saves(to)) { // what is there now is kept, not deleted
        dir = new_backup_dir(backup_root, note);
        *made = dir.wstring();
        if (!move_saves(to, dir, error)) {
            std::wstring back;
            if (!move_saves(dir, to, &back)) *error += L"; " + back; // the rest is in the backup
            drop_stage();
            return false;
        }
    }
    if (!move_saves(stage, to, error)) {
        std::wstring back;
        bool ok = move_saves(to, stage, &back); // what came in already goes out again, then ours come back
        if (!dir.empty()) ok = move_saves(dir, to, &back) && ok;
        if (!ok) *error += L"; " + back;
        drop_stage();
        return false;
    }
    drop_stage();
    return true;
}

} // namespace saves
