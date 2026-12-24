#include "xbe_identity.h"
#include "install.h"
#include "strings.h"

#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <functional>
#include <iterator>
#include <vector>

namespace install {

namespace {

// XDVDFS: the volume descriptor is at sector 32 of the game partition: "MICROSOFT*XBOX*MEDIA", the root directory's
// sector and size. A directory is a binary tree of entries {u16 left, u16 right (in dwords from the directory's
// start, 0 = none), u32 sector, u32 size, u8 attributes (0x10 = directory), u8 name length, name}, each dword
// aligned; the rest of a sector is padding (0xFF). An extract-xiso image starts with the partition; a full disc
// image has it further in (XGD1 0x18300000, XGD2 0xFD90000, XGD3 0x2080000).
constexpr uint32_t kSector = 2048;
const uint64_t kPartitions[] = {0, 0x18300000ull, 0xFD90000ull, 0x2080000ull};
const char kMagic[] = "MICROSOFT*XBOX*MEDIA";

struct Entry {
    std::wstring path; // relative, with backslashes
    uint64_t offset;   // in the image
    uint32_t size;
    bool dir;
};

bool read_at(HANDLE h, uint64_t off, void *buf, DWORD n)
{
    LARGE_INTEGER li;
    li.QuadPart = (LONGLONG)off;
    DWORD got = 0;
    return SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && ReadFile(h, buf, n, &got, nullptr) && got == n;
}

bool find_partition(HANDLE h, uint64_t *part, uint32_t *root_sector, uint32_t *root_size)
{
    for (uint64_t p : kPartitions) {
        uint8_t vd[kSector];
        if (!read_at(h, p + 32ull * kSector, vd, kSector)) continue;
        if (memcmp(vd, kMagic, 20) || memcmp(vd + 0x7EC, kMagic, 20)) continue;
        memcpy(root_sector, vd + 20, 4);
        memcpy(root_size, vd + 24, 4);
        *part = p;
        return true;
    }
    return false;
}

std::wstring widen(const char *s, size_t n)
{
    std::wstring w;
    for (size_t i = 0; i < n; i++) w += (wchar_t)(uint8_t)s[i]; // XDVDFS names are 8-bit (ASCII in practice)
    return w;
}

// A name a file or folder of an image may have: nothing that leads out of the folder it is written to ("..", a path, a
// drive) and nothing Windows gives another meaning
bool good_name(const std::wstring &n)
{
    if (n.find_first_not_of(L". ") == std::wstring::npos) return false; // "", ".", "..", and what Windows makes one of them
    return std::all_of(n.begin(), n.end(), [](wchar_t c) { return c >= 32 && !wcschr(L"\\/:*?\"<>|", c); });
}

constexpr size_t kMostEntries = 200000; // far above any disc: an image of folders holding each other ends here

bool walk(HANDLE h, uint64_t part, uint32_t sector, uint32_t size, const std::wstring &prefix, std::vector<Entry> &out, int depth, int guard);

// A directory's entries in their order (left, the entry, right). seen: the entries met, each once; one met again is a
// damaged directory, which would not end. guard: how deep the calls are, all folders together (the stack).
bool walk_tree(HANDLE h, uint64_t part, const std::vector<uint8_t> &dir, uint32_t off, const std::wstring &prefix,
               std::vector<Entry> &out, int depth, int guard, std::vector<bool> &seen)
{
    if (guard > 2000 || out.size() > kMostEntries || (size_t)off * 4 + 14 > dir.size() || seen[off]) return false;
    seen[off] = true;
    const uint8_t *e = &dir[(size_t)off * 4];
    uint16_t left, right;
    uint32_t sector, size;
    memcpy(&left, e, 2);
    memcpy(&right, e + 2, 2);
    memcpy(&sector, e + 4, 4);
    memcpy(&size, e + 8, 4);
    uint8_t attr = e[12], len = e[13];
    if ((size_t)off * 4 + 14 + len > dir.size()) return false;
    if (left && left != 0xFFFF && !walk_tree(h, part, dir, left, prefix, out, depth, guard + 1, seen)) return false;
    std::wstring name = widen((const char *)e + 14, len);
    if (!good_name(name)) return false;
    name = prefix + name;
    bool is_dir = (attr & 0x10) != 0;
    out.push_back({name, part + (uint64_t)sector * kSector, size, is_dir});
    if (is_dir && size && !walk(h, part, sector, size, name + L"\\", out, depth + 1, guard + 1)) return false;
    if (right && right != 0xFFFF && !walk_tree(h, part, dir, right, prefix, out, depth, guard + 1, seen)) return false;
    return true;
}

bool walk(HANDLE h, uint64_t part, uint32_t sector, uint32_t size, const std::wstring &prefix, std::vector<Entry> &out, int depth, int guard)
{
    if (depth > 32 || size > 64u * 1024 * 1024) return false;
    std::vector<uint8_t> dir((size + kSector - 1) / kSector * kSector);
    if (!read_at(h, part + (uint64_t)sector * kSector, dir.data(), (DWORD)dir.size())) return false;
    std::vector<bool> seen(dir.size() / 4 + 1);
    return walk_tree(h, part, dir, 0, prefix, out, depth, guard, seen);
}

bool list(const std::wstring &iso, std::vector<Entry> &out, std::wstring *error)
{
    HANDLE h = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        *error = S(Str::WhyOpenImage);
        return false;
    }
    uint64_t part;
    uint32_t root, root_size;
    bool ok = find_partition(h, &part, &root, &root_size);
    if (!ok) *error = S(Str::NotAnImage);
    else if (!(ok = walk(h, part, root, root_size, L"", out, 0, 0))) *error = S(Str::WhyImageDir);
    CloseHandle(h);
    return ok;
}

bool make_dirs(const std::wstring &path)
{
    if (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS) return true;
    size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos || slash < 3) return false;
    return make_dirs(path.substr(0, slash)) && (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS);
}

// The programs the port knows (shared/known_xbes.inc, the list the loader reads too): default.xbe tells the edition,
// then the programs it launches must be there. An edition is a bit of the list's editions column.
enum : unsigned {
    E_X21 = 1u << 0,     // the user's Hurricane edition x2.1, Chinese / English
    E_X21JP = 1u << 1,   // ... Japanese / English
    E_BASICX2 = 1u << 2, // the basic edition x2, Chinese / English
    E_US = 1u << 3,      // the US release they are all made from
    E_NG04 = 1u << 4,    // Ninja Gaiden (2004)'s disc
    E_JK = 1u << 5,      // Ninja Gaiden Black's Japan / Korea release
    E_EU = 1u << 6,      // Ninja Gaiden Black's European release
    E_NG04EU = 1u << 7,  // Ninja Gaiden (2004)'s European disc
    E_NG04JPD = 1u << 8, // Ninja Gaiden (2004)'s Japanese shop demo
    E_DOAU = 1u << 9,    // Dead or Alive Ultimate (either disc: 1 and 2)
    E_DOA3 = 1u << 10,   // Dead or Alive 3: the US disc
    E_DOA3EU = 1u << 11, // ... the European
    E_DOA3JP = 1u << 12, // ... the Japanese
    E_DOA3AS = 1u << 13, // ... the Asian
    E_DOAX = 1u << 14,   // Dead or Alive Xtreme Beach Volleyball
    E_T3JP = 1u << 15,   // Tenchu 3: the Japanese disc
    E_T3US = 1u << 16,   // ... the US
    E_T3EU = 1u << 17,   // ... the European (its default.xbe starts UK.xbe or France.xbe)
    E_T3ZH = 1u << 18,   // ... the Japanese disc translated into Simplified Chinese
    E_NGB_US_BASED = E_X21 | E_X21JP | E_BASICX2 | E_US,
    E_NG04_ANY = E_NG04 | E_NG04EU | E_NG04JPD,
};
enum Need { Main, Bundled, Other, TitleUpdate };
const struct {
    const char *sha256;
    const wchar_t *file;
    unsigned editions;
    Need need;
} kKnown[] = {
#define X(sha256, file, editions, need, profile) {sha256, L"" file, editions, need},
#include "known_xbes.inc"
#undef X
};
// Each edition's bit, the launcher's name for it and the name check_game reports
const struct {
    unsigned bit;
    Edition edition;
    const wchar_t *name;
} kEditions[] = {
    {E_X21, Edition::X21, L"x2.1 zh"}, {E_X21JP, Edition::X21Jp, L"x2.1 jp"}, {E_BASICX2, Edition::BasicX2, L"x2 basic"},
    {E_US, Edition::Us, L"US"},        {E_NG04, Edition::Ng04, L"NG2004"}, {E_JK, Edition::JapanKorea, L"Japan / Korea"},
    {E_EU, Edition::Europe, L"Europe"},        {E_NG04EU, Edition::Ng04Europe, L"NG2004 Europe"},
    {E_NG04JPD, Edition::Ng04JpDemo, L"NG2004 Japan demo"},
    {E_DOAU, Edition::Ultimate, L"DOA Ultimate"}, {E_DOA3, Edition::Doa3, L"DOA3 US"},
    {E_DOA3EU, Edition::Doa3Europe, L"DOA3 Europe"}, {E_DOA3JP, Edition::Doa3Japan, L"DOA3 Japan"},
    {E_DOA3AS, Edition::Doa3Asia, L"DOA3 Asia"}, {E_DOAX, Edition::Xtreme, L"DOAX"},
    {E_T3JP, Edition::Tenchu3Japan, L"Tenchu 3 Japan"}, {E_T3US, Edition::Tenchu3Us, L"Tenchu 3 US"},
    {E_T3EU, Edition::Tenchu3Europe, L"Tenchu 3 Europe"}, {E_T3ZH, Edition::Tenchu3Chinese, L"Tenchu 3 Chinese"},
};

// The programs an edition must have beside default.xbe, in the list's order, each once
std::vector<std::wstring> bundled_files(unsigned bit)
{
    std::vector<std::wstring> out;
    for (const auto &k : kKnown)
        if (k.need == Bundled && (k.editions & bit) && std::find(out.begin(), out.end(), k.file) == out.end()) out.push_back(k.file);
    return out;
}

// Whether hash is one of file's known builds for that edition
bool known_for(const std::wstring &file, const std::string &hash, unsigned bit)
{
    for (const auto &k : kKnown)
        if (k.need == Bundled && (k.editions & bit) && file == k.file && hash == k.sha256) return true;
    return false;
}

// The edition a title update's program belongs to (the list's TitleUpdate entry), or Edition::None
Edition update_edition(const std::string &hash)
{
    for (const auto &k : kKnown)
        if (k.need == TitleUpdate && hash == k.sha256)
            for (const auto &e : kEditions)
                if (k.editions & e.bit) return e.edition;
    return Edition::None;
}

// Ninja Gaiden (2004)'s title updates (the list's TitleUpdate); bit: only one of that edition
bool is_ng04_update(const std::string &hash, unsigned bit = E_NG04_ANY)
{
    for (const auto &k : kKnown)
        if (k.need == TitleUpdate && hash == k.sha256 && (k.editions & bit)) return true;
    return false;
}

// The check of a copy, wherever its files are: hash_of(name, &sha256) gives a file's SHA-256, false when it is not there
GameCheck check_files(const std::function<bool(const std::wstring &, std::string *)> &hash_of)
{
    GameCheck c;
    std::string hash;
    if (!hash_of(L"default.xbe", &hash)) {
        c.detail = L"default.xbe: missing";
        return c;
    }
    const auto *main = std::find_if(std::begin(kKnown), std::end(kKnown), [&](const auto &k) { return k.need == Main && hash == k.sha256; });
    const auto *ed = main == std::end(kKnown) ? std::end(kEditions)
                                              : std::find_if(std::begin(kEditions), std::end(kEditions), [&](const auto &e) { return e.bit == main->editions; });
    if (ed == std::end(kEditions)) {
        c.fault = Fault::UnknownXbe;
        c.detail = L"default.xbe: another build";
        return c;
    }
    c.edition = ed->edition;
    const std::vector<std::wstring> files = bundled_files(ed->bit);
    for (const std::wstring &f : files) {
        c.file = f;
        if (!hash_of(f, &hash)) {
            c.fault = Fault::MissingFile;
            c.detail = f + L": missing";
            return c;
        }
        if (!known_for(f, hash, ed->bit)) {
            c.fault = Fault::OtherFile;
            c.detail = f + L": another build";
            return c;
        }
    }
    c.file.clear();
    c.fault = Fault::Ok;
    c.detail = std::wstring(ed->name) + L": default.xbe + " + std::to_wstring(files.size());
    return c;
}

} // namespace

GameCheck check_game(const std::wstring &dir)
{
    return check_files([&](const std::wstring &name, std::string *hash) {
        std::wstring p = dir + L"\\" + name;
        DWORD a = GetFileAttributesW(p.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) return false;
        *hash = xbe_sha256_file(p);
        return true;
    });
}

static bool is_file(const std::wstring &p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool is_dir(const std::wstring &p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring tdata(const std::wstring &hdd, const std::wstring &title) { return hdd + L"\\Partition1\\TDATA\\" + title; }
static std::wstring ng04_tdata(const std::wstring &hdd) { return tdata(hdd, L"54430003"); }

DlcStatus dlc_status(const std::wstring &hdd)
{
    DlcStatus st;
    std::wstring t = ng04_tdata(hdd);
    st.update = is_file(t + L"\\$u\\default.xbe");
    if (st.update) st.update_for = update_edition(xbe_sha256_file(t + L"\\$u\\default.xbe"));
    auto pack = [&](const wchar_t *id) {
        std::wstring d = t + L"\\$c\\" + id;
        return is_file(d + L"\\ContentMeta.xbx") && is_file(d + L"\\live00.afs");
    };
    st.pack1 = pack(L"5443000300030002");
    st.pack2 = pack(L"5443000300030003");
    return st;
}

static uint64_t tree_bytes(const std::wstring &dir)
{
    uint64_t n = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) n += tree_bytes(dir + L"\\" + fd.cFileName);
        else n += (uint64_t)fd.nFileSizeHigh << 32 | fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

// A content package's name: ContentMeta.xbx holds UTF-16 text after its signed header, "[default]" then
// Name="..." (then the same per language)
static std::wstring content_name(const std::wstring &dir)
{
    HANDLE h = CreateFileW((dir + L"\\ContentMeta.xbx").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return L"";
    std::vector<uint8_t> b(64 * 1024);
    DWORD got = 0;
    ReadFile(h, b.data(), (DWORD)b.size(), &got, nullptr);
    CloseHandle(h);
    b.resize(got & ~1u);
    std::wstring text((const wchar_t *)b.data(), b.size() / 2);
    size_t at = text.find(L"[default]");
    size_t name = text.find(L"Name=\"", at == std::wstring::npos ? 0 : at);
    if (name == std::wstring::npos) return L"";
    name += 6;
    size_t end = text.find(L'"', name);
    if (end == std::wstring::npos || end - name > 64) return L"";
    return text.substr(name, end - name);
}

std::vector<ContentItem> installed_content(const std::wstring &hdd, const std::wstring &title)
{
    std::vector<ContentItem> out;
    std::wstring t = tdata(hdd, title);
    if (is_dir(t + L"\\$u")) out.push_back({L"$u", L"", tree_bytes(t + L"\\$u")});
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((t + L"\\$c\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
            std::wstring d = t + L"\\$c\\" + fd.cFileName;
            std::wstring name = content_name(d);
            out.push_back({fd.cFileName, name.empty() ? std::wstring(fd.cFileName) : name, tree_bytes(d)});
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return out;
}

static bool remove_tree(const std::wstring &dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            std::wstring p = dir + L"\\" + fd.cFileName;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                RemoveDirectoryW(p.c_str()); // a link to a folder: itself, never what it leads to
            else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) remove_tree(p);
            else {
                SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(p.c_str());
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return RemoveDirectoryW(dir.c_str()) != 0;
}

bool remove_content(const std::wstring &hdd, const std::wstring &title, const std::wstring &id, std::wstring *error)
{
    // only the update folder or a content id (16 hex digits) under this title's folder
    bool hex = id.size() == 16 && std::all_of(id.begin(), id.end(), [](wchar_t c) { return iswxdigit(c) != 0; });
    if (id != L"$u" && !hex) {
        *error = S_with(Str::WhyDelete, id);
        return false;
    }
    std::wstring dir = tdata(hdd, title) + (id == L"$u" ? std::wstring(L"\\$u") : L"\\$c\\" + id);
    if (!is_dir(dir)) return true;
    if (!remove_tree(dir)) {
        *error = S_with(Str::WhyDelete, dir);
        return false;
    }
    return true;
}

// Copies every file under from into to (folders made), replacing files of the same name.
static bool copy_tree(const std::wstring &from, const std::wstring &to, std::wstring *error)
{
    if (!make_dirs(to)) {
        *error = S_with(Str::WhyMakeFolder, to);
        return false;
    }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        std::wstring a = from + L"\\" + fd.cFileName, b = to + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = copy_tree(a, b, error);
        else if (!CopyFileW(a.c_str(), b.c_str(), FALSE)) {
            *error = S_with(Str::WhyCopy, a);
            ok = false;
        } else {
            SetFileAttributesW(b.c_str(), FILE_ATTRIBUTE_NORMAL); // a read-only source stays writable here (the signature)
        }
    } while (ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

// Every file under from moved into to (folders made), replacing files of the same name; from goes. On one drive.
static bool move_tree(const std::wstring &from, const std::wstring &to, std::wstring *error)
{
    if (!make_dirs(to)) {
        *error = S_with(Str::WhyMakeFolder, to);
        return false;
    }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        const std::wstring a = from + L"\\" + fd.cFileName, b = to + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = move_tree(a, b, error);
        else if (SetFileAttributesW(b.c_str(), FILE_ATTRIBUTE_NORMAL), !MoveFileExW(a.c_str(), b.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            *error = S_with(Str::WhyWrite, b);
            ok = false;
        }
    } while (ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok && RemoveDirectoryW(from.c_str());
}

// Content on its way onto the hard disk: copied whole into this folder of the title first, so a source that cannot be
// read to its end (a damaged image, a full disk, the hard disk's own folder chosen) changes nothing installed. Gone with it.
struct Stage {
    std::wstring dir;
    explicit Stage(const std::wstring &title) : dir(title + L"\\$new") { clear(); }
    ~Stage() { clear(); }
    void clear() const
    {
        if (is_dir(dir)) remove_tree(dir);
    }
};

// The Hurricane Packs' installers as a list of files: an extracted folder, or the installer as an Xbox disc image (its
// files read from the image, nothing extracted first). Paths relative, with backslashes; Entry::offset 0 for a folder's.
struct DlcSource {
    std::wstring folder, image; // one of them
    std::vector<Entry> files;
};

static void list_folder(const std::wstring &root, const std::wstring &rel, std::vector<Entry> &out, int depth)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((root + L"\\" + rel + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE || depth > 16) return;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        std::wstring p = rel + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) list_folder(root, p + L"\\", out, depth + 1);
        else out.push_back({p, 0, fd.nFileSizeLow, false});
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static bool open_source(const std::wstring &src, DlcSource &s, std::wstring *error)
{
    if (is_dir(src)) {
        s.folder = src;
        list_folder(src, L"", s.files, 0);
        return true;
    }
    s.image = src;
    std::vector<Entry> all;
    if (!list(src, all, error)) return false;
    for (const Entry &e : all)
        if (!e.dir) s.files.push_back(e);
    return true;
}

// A file of the source copied to dst (its folder made)
static bool copy_out(const DlcSource &s, const Entry &e, const std::wstring &dst, std::wstring *error)
{
    size_t slash = dst.find_last_of(L'\\');
    if (!make_dirs(dst.substr(0, slash))) {
        *error = S_with(Str::WhyMakeFolder, dst.substr(0, slash));
        return false;
    }
    if (!s.folder.empty()) {
        std::wstring from = s.folder + L"\\" + e.path;
        if (!CopyFileW(from.c_str(), dst.c_str(), FALSE)) {
            *error = S_with(Str::WhyCopy, from);
            return false;
        }
        SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL); // a read-only source stays writable here (the signature)
        return true;
    }
    HANDLE h = CreateFileW(s.image.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    HANDLE o = h == INVALID_HANDLE_VALUE ? INVALID_HANDLE_VALUE
                                         : CreateFileW(dst.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool ok = o != INVALID_HANDLE_VALUE;
    std::vector<uint8_t> buf(4 << 20);
    for (uint64_t done = 0; ok && done < e.size;) {
        DWORD n = (DWORD)std::min<uint64_t>(buf.size(), e.size - done), put = 0;
        ok = read_at(h, e.offset + done, buf.data(), n) && WriteFile(o, buf.data(), n, &put, nullptr) && put == n;
        done += n;
    }
    if (o != INVALID_HANDLE_VALUE) CloseHandle(o);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (!ok) *error = S_with(Str::WhyCopy, e.path);
    return ok;
}

constexpr uint32_t kMostXbe = 128u << 20; // twice a console's memory: no program is near it

static std::string source_xbe_sha256(const DlcSource &s, const Entry &e)
{
    if (!s.folder.empty()) return xbe_sha256_file(s.folder + L"\\" + e.path);
    HANDLE h = CreateFileW(s.image.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return "";
    LARGE_INTEGER image = {}; // a size the image does not hold is a damaged entry's: no memory taken for it
    if (!GetFileSizeEx(h, &image) || e.size > kMostXbe || e.offset + e.size > (uint64_t)image.QuadPart) return CloseHandle(h), "";
    std::vector<uint8_t> b(e.size);
    bool ok = read_at(h, e.offset, b.data(), e.size);
    CloseHandle(h);
    return ok ? xbe_sha256(b) : "";
}

static std::wstring lower(std::wstring s)
{
    for (wchar_t &c : s) c = (wchar_t)towlower(c);
    return s;
}

// An installer's title updates: each folder named $u (v1), uNTSC or uPAL (v2) holding a default.xbe that is a known
// 2004 title update (shared/known_xbes.inc)
struct UpdateDir {
    std::wstring dir;  // relative, with its backslash
    std::wstring root; // the folder holding it (the installer's "content"), lower case, with its backslash
    std::string hash;  // its default.xbe's SHA-256
};
static std::vector<UpdateDir> update_dirs(const DlcSource &s)
{
    std::vector<UpdateDir> out;
    for (const Entry &e : s.files) {
        std::wstring p = lower(e.path);
        if (p.size() < 12 || p.compare(p.size() - 12, 12, L"\\default.xbe")) continue;
        std::wstring dir = p.substr(0, p.size() - 11), name = dir.substr(0, dir.size() - 1);
        name = name.substr(name.find_last_of(L'\\') + 1);
        if (name != L"$u" && name != L"untsc" && name != L"upal") continue;
        std::string hash = source_xbe_sha256(s, e);
        if (is_ng04_update(hash)) out.push_back({e.path.substr(0, dir.size()), dir.substr(0, dir.size() - name.size() - 1), hash});
    }
    return out;
}

ImageInfo identify_image(const std::wstring &iso)
{
    ImageInfo info;
    DlcSource s;
    std::wstring error;
    if (!open_source(iso, s, &error) || !s.folder.empty()) return info;
    for (const Entry &e : s.files) info.bytes += e.size;
    info.kind = ImageKind::Other;
    info.check = check_files([&](const std::wstring &name, std::string *hash) {
        for (const Entry &e : s.files)
            if (!_wcsicmp(e.path.c_str(), name.c_str())) {
                *hash = source_xbe_sha256(s, e);
                return !hash->empty();
            }
        return false;
    });
    if (info.check.fault != Fault::NoXbe && info.check.fault != Fault::UnknownXbe) info.kind = ImageKind::Game;
    else if (!update_dirs(s).empty()) info.kind = ImageKind::DlcInstaller;
    return info;
}

DlcResult install_dlc(const std::wstring &src, const std::wstring &hdd, Edition edition)
{
    DlcResult r;
    DlcSource s;
    if (!open_source(src, s, &r.error)) { // a file that is no Xbox disc image
        r.state = DlcResult::NotInstaller;
        return r;
    }
    // This edition's title update is copied, never another's
    const auto ed = std::find_if(std::begin(kEditions), std::end(kEditions), [&](const auto &e) { return e.edition == edition; });
    std::wstring update_dir; // relative, with its backslash
    const std::vector<UpdateDir> updates = update_dirs(s);
    const bool any_update = !updates.empty();
    std::vector<std::wstring> roots; // the folders holding the update folders (the installer's "content")
    for (const UpdateDir &u : updates) {
        roots.push_back(u.root);
        if (ed != std::end(kEditions) && is_ng04_update(u.hash, ed->bit)) update_dir = u.dir;
    }
    // The packs: every content folder in the $c (v1) or c (v2) beside the update folders, or anywhere when there are
    // none (a folder exported with the packs only)
    auto pack_rel = [&](const std::wstring &p) -> size_t { // where the content id starts, or npos
        std::wstring l = lower(p);
        for (const wchar_t *c : {L"$c\\", L"c\\"})
            for (size_t at = l.find(c); at != std::wstring::npos; at = l.find(c, at + 1)) {
                if (at && l[at - 1] != L'\\') continue;
                std::wstring before = l.substr(0, at);
                if (!roots.empty() && std::find(roots.begin(), roots.end(), before) == roots.end()) continue;
                return at + wcslen(c);
            }
        return std::wstring::npos;
    };
    std::vector<std::pair<const Entry *, std::wstring>> packs; // the file, its path under $c
    for (const Entry &e : s.files) {
        size_t at = pack_rel(e.path);
        if (at != std::wstring::npos && e.path.find(L'\\', at) != std::wstring::npos) packs.push_back({&e, e.path.substr(at)});
    }
    if (!any_update && packs.empty()) {
        r.state = DlcResult::NotInstaller;
        r.error = S(Str::DlcNotInstaller);
        return r;
    }
    std::wstring t = ng04_tdata(hdd);
    const Stage stage(t);
    if (!update_dir.empty())
        for (const Entry &e : s.files)
            if (e.path.size() > update_dir.size() && !lower(e.path).compare(0, update_dir.size(), lower(update_dir)) &&
                !copy_out(s, e, stage.dir + L"\\$u\\" + e.path.substr(update_dir.size()), &r.error))
                return r;
    for (const auto &p : packs)
        if (!copy_out(s, *p.first, stage.dir + L"\\$c\\" + p.second, &r.error)) return r;
    if (!update_dir.empty()) {
        // the update replaces the one installed (its files, of whichever edition, all of them)
        if (is_dir(t + L"\\$u") && !remove_tree(t + L"\\$u")) {
            r.error = S_with(Str::WhyDelete, t + L"\\$u");
            return r;
        }
        if (!move_tree(stage.dir + L"\\$u", t + L"\\$u", &r.error)) return r;
        r.update = true;
    }
    if (!packs.empty() && !move_tree(stage.dir + L"\\$c", t + L"\\$c", &r.error)) return r;
    r.state = DlcResult::Done;
    return r;
}

bool export_dlc(const std::wstring &hdd, const std::wstring &dest, std::wstring *made, std::wstring *error)
{
    std::wstring t = ng04_tdata(hdd);
    bool have_u = is_dir(t + L"\\$u"), have_c = is_dir(t + L"\\$c");
    if (!have_u && !have_c) {
        *error = S(Str::WhyNothingInstalled);
        return false;
    }
    std::wstring out = dest + L"\\Ninja Gaiden DLC Installer\\content";
    if (!make_dirs(out)) {
        *error = S_with(Str::WhyMakeFolder, out);
        return false;
    }
    if (have_u && !copy_tree(t + L"\\$u", out + L"\\$u", error)) return false;
    if (have_c && !copy_tree(t + L"\\$c", out + L"\\$c", error)) return false;
    *made = dest + L"\\Ninja Gaiden DLC Installer";
    return true;
}

void extract(const std::wstring &iso, const std::wstring &dest, Progress &p)
{
    auto fail = [&](const std::wstring &why) {
        std::lock_guard<std::mutex> g(p.lock);
        p.message = why;
        p.state = 3;
    };
    p.state = 1;
    p.check_failed = false;
    std::vector<Entry> files;
    std::wstring error;
    if (!list(iso, files, &error)) return fail(error);
    uint64_t total = 0;
    int count = 0;
    for (const Entry &e : files)
        if (!e.dir) total += e.size, count++;
    p.total = total;
    p.file_count = count;
    if (!make_dirs(dest)) return fail(S_with(Str::WhyMakeFolder, dest));
    HANDLE h = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return fail(S(Str::WhyOpenImage));
    std::vector<uint8_t> buf(4 << 20);
    for (const Entry &e : files) {
        if (p.cancel) {
            CloseHandle(h);
            p.state = 4;
            return;
        }
        std::wstring out = dest + L"\\" + e.path;
        if (e.dir) {
            if (!make_dirs(out)) return CloseHandle(h), fail(S_with(Str::WhyMakeFolder, out));
            continue;
        }
        {
            std::lock_guard<std::mutex> g(p.lock);
            p.message = e.path;
        }
        HANDLE o = CreateFileW(out.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (o == INVALID_HANDLE_VALUE) return CloseHandle(h), fail(S_with(Str::WhyWrite, out));
        uint64_t left = e.size, at = e.offset;
        bool ok = true;
        while (left && ok && !p.cancel) {
            DWORD n = (DWORD)std::min<uint64_t>(left, buf.size()), wrote = 0;
            ok = read_at(h, at, buf.data(), n) && WriteFile(o, buf.data(), n, &wrote, nullptr) && wrote == n;
            left -= n;
            at += n;
            p.done += n;
        }
        CloseHandle(o);
        if (!ok) return CloseHandle(h), fail(S_with(Str::WhyReadWrite, e.path));
        p.files++;
    }
    CloseHandle(h);
    if (p.cancel) {
        p.state = 4;
        return;
    }
    // the copy checked as it is on disk (the image was checked before: this catches a bad write)
    const GameCheck c = check_game(dest);
    if (!c.ok()) {
        p.check_failed = true;
        return fail(c.detail);
    }
    p.state = 2;
}

// ---- Dead or Alive Ultimate's title update (from the Dead or Alive port's launcher 1.1.0)

static const wchar_t kUpdateExport[] = L"Dead or Alive Ultimate Update";
static std::wstring doa_tdata(const std::wstring &hdd) { return tdata(hdd, L"54430006"); }

// u holds the update's programs (shared/known_xbes.inc: Ultimate's TitleUpdate entries), each the known build
static bool known_update(const std::wstring &u)
{
    int n = 0;
    for (const auto &k : kKnown) {
        if (k.need != TitleUpdate || !(k.editions & E_DOAU)) continue;
        n++;
        if (!is_file(u + L"\\" + k.file) || xbe_sha256_file(u + L"\\" + k.file) != k.sha256) return false;
    }
    return n > 0;
}

UpdateState update_state(const std::wstring &hdd)
{
    const std::wstring u = doa_tdata(hdd) + L"\\$u";
    if (!is_dir(u)) return UpdateState::None;
    return known_update(u) ? UpdateState::Known : UpdateState::Other;
}

bool install_update(const std::wstring &src, const std::wstring &hdd, std::wstring *error)
{
    // the folder holding $u: the export's layout, a TDATA\54430006 folder (another hard disk), or $u's parent; or $u itself
    std::wstring base, u;
    for (const std::wstring &c : {src + L"\\" + kUpdateExport + L"\\content", src + L"\\content", src + L"\\TDATA\\54430006",
                                  src + L"\\54430006", src})
        if (is_dir(c + L"\\$u")) {
            base = c, u = c + L"\\$u";
            break;
        }
    if (u.empty() && is_file(src + L"\\doa2.xbe")) u = src;
    if (u.empty()) {
        *error = S(Str::WhyNoUpdate);
        return false;
    }
    if (!known_update(u)) {
        *error = S(Str::WhyUpdateOther);
        return false;
    }
    const std::wstring t = doa_tdata(hdd);
    if (_wcsicmp(u.c_str(), (t + L"\\$u").c_str()) == 0) return true; // the hard disk's own
    const Stage stage(t);
    const bool packs = !base.empty() && is_dir(base + L"\\$c");
    if (!copy_tree(u, stage.dir + L"\\$u", error)) return false;
    if (packs && !copy_tree(base + L"\\$c", stage.dir + L"\\$c", error)) return false;
    return move_tree(stage.dir + L"\\$u", t + L"\\$u", error) &&
           (!packs || move_tree(stage.dir + L"\\$c", t + L"\\$c", error));
}

bool export_update(const std::wstring &hdd, const std::wstring &dest, std::wstring *made, std::wstring *error)
{
    const std::wstring t = doa_tdata(hdd);
    bool have_u = is_dir(t + L"\\$u"), have_c = is_dir(t + L"\\$c");
    if (!have_u && !have_c) {
        *error = S(Str::WhyNothingInstalled);
        return false;
    }
    std::wstring out = dest + L"\\" + kUpdateExport + L"\\content";
    if (!make_dirs(out)) {
        *error = S_with(Str::WhyMakeFolder, out);
        return false;
    }
    if (have_u && !copy_tree(t + L"\\$u", out + L"\\$u", error)) return false;
    if (have_c && !copy_tree(t + L"\\$c", out + L"\\$c", error)) return false;
    *made = dest + L"\\" + kUpdateExport;
    return true;
}

} // namespace install
