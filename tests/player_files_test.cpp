// The launcher's readers of files a player brings (launcher/src/saves.cpp, install.cpp), given damaged ones: a save import
// that cannot finish leaves the saves as they were, and a disc image writes nothing outside the folder it is meant for.
// In a folder of its own under the build's folder. Run by every build (loader CMakeLists.txt; a failure fails it).
#include "../launcher/src/install.h"
#include "../launcher/src/saves.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
static int g_failed;

static void check(const char *what, bool ok)
{
    if (!ok) g_failed++;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}

static void put(const fs::path &p, const std::string &s)
{
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << s;
}

static std::string get(const fs::path &p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

static std::map<std::wstring, std::string> tree(const fs::path &root) // every file under root and what is in it
{
    std::map<std::wstring, std::string> m;
    if (fs::exists(root))
        for (const auto &e : fs::recursive_directory_iterator(root))
            if (e.is_regular_file()) m[fs::relative(e.path(), root).wstring()] = get(e.path());
    return m;
}

static std::string meta(const std::u16string &name)
{
    std::u16string s = u"\xFEFFName=" + name + u"\r\n";
    return std::string((const char *)s.data(), s.size() * 2);
}

// --- saves

static void make_saves(const fs::path &root, const std::string &what)
{
    put(root / L"UDATA/5443000d/0123456789AB/SaveMeta.xbx", meta(u"1. CHAPTER 01 000:10"));
    put(root / L"UDATA/5443000d/0123456789AB/save000.dat", what + " slot");
    put(root / L"TDATA/5443000d/system.dat", what + " system");
}

static void saves_tests(const fs::path &w)
{
    const fs::path ours = w / L"hdd/Partition1", from = w / L"other/Partition1", back = w / L"backup";
    std::wstring made, error;

    make_saves(ours, "ours");
    make_saves(from, "theirs");
    check("import: works", saves::replace(from, ours, back, L"before-import", &made, &error));
    check("import: theirs are here", tree(ours) == tree(from));
    check("import: ours are in the backup", get(fs::path(made) / L"UDATA/5443000d/0123456789AB/save000.dat") == "ours slot");

    // one file that cannot be read: in use by another program
    auto blocked = [&](const fs::path &file, DWORD share) {
        return CreateFileW(file.c_str(), GENERIC_READ, share, nullptr, OPEN_EXISTING, 0, nullptr);
    };
    make_saves(ours, "ours");
    auto before = tree(ours);
    HANDLE h = blocked(from / L"UDATA/5443000d/0123456789AB/save000.dat", 0);
    error.clear();
    check("import of an unreadable file: refused", !saves::replace(from, ours, back, L"before-import", &made, &error));
    check("import of an unreadable file: says why", !error.empty());
    CloseHandle(h);
    check("import of an unreadable file: the saves are as they were", tree(ours) == before);

    // a save here that cannot be moved away (held open by a program that shares reading only)
    h = blocked(ours / L"TDATA/5443000d/system.dat", FILE_SHARE_READ);
    check("a save here in use: refused", !saves::replace(from, ours, back, L"before-import", &made, &error));
    CloseHandle(h);
    check("a save here in use: the saves are as they were", tree(ours) == before);

    // the folder chosen is this folder's own, spelled another way
    saves::replace(ours.wstring() + L"\\..\\PARTITION1", ours, back, L"before-import", &made, &error);
    check("import of our own folder: the saves are as they were", tree(ours) == before);

    // nothing of the work is left beside the saves
    int n = 0;
    for (const auto &e : fs::directory_iterator(w / L"hdd")) n += e.path().filename() != L"Partition1";
    check("no work folder left behind", n == 0);

    // names and data of any kind are read without harm
    std::mt19937 r(1);
    for (int i = 0; i < 300; i++) {
        std::string junk(r() % 700, 0);
        for (char &c : junk) c = (char)r();
        put(ours / L"UDATA/5443000d/0123456789AB/SaveMeta.xbx", i % 3 ? junk : meta(u"").substr(0, r() % 12) + junk);
        put(ours / L"UDATA/5443000d/0123456789AB/save000.dat", junk.substr(0, r() % 40));
        saves::slots(ours);
        saves::signed_here(ours, L"0123456789AB");
        const saves::Signing kinds[] = {{L"*.dat", 0, true, &saves::kSignedFirst20, 1}, {}};
        int count = 0;
        if (i % 50 == 0) saves::resign(ours, back, kinds, &count, &made, &error);
    }
    check("300 damaged saves read", true);
}

// --- disc images

struct File {
    std::string name;
    std::string data;
    std::vector<File> files; // a folder's, when dir
    bool dir = false;
};
static const uint32_t kSector = 2048;

static uint32_t add(std::string &img, const std::string &d) // at the next sector; its number
{
    img.resize((img.size() + kSector - 1) / kSector * kSector);
    const uint32_t s = (uint32_t)(img.size() / kSector);
    img += d;
    return s;
}

static std::pair<uint32_t, uint32_t> add_dir(std::string &img, const std::vector<File> &files)
{
    std::string d;
    for (size_t i = 0; i < files.size(); i++) {
        const File &f = files[i];
        std::pair<uint32_t, uint32_t> at = f.dir ? add_dir(img, f.files) : std::make_pair(add(img, f.data), (uint32_t)f.data.size());
        size_t end = d.size() + 14 + f.name.size();
        end = (end + 3) / 4 * 4;
        const uint16_t left = 0, right = i + 1 < files.size() ? (uint16_t)(end / 4) : 0;
        d.append((const char *)&left, 2).append((const char *)&right, 2).append((const char *)&at.first, 4).append((const char *)&at.second, 4);
        d += (char)(f.dir ? 0x10 : 0x80);
        d += (char)f.name.size();
        d += f.name;
        d.resize(end, (char)0xFF);
    }
    const uint32_t s = add(img, d);
    return {s, (uint32_t)d.size()};
}

static std::string image(const std::vector<File> &files)
{
    std::string img(33 * kSector, 0);
    const auto root = add_dir(img, files);
    img.resize((img.size() + kSector - 1) / kSector * kSector);
    char *vd = &img[32 * kSector];
    memcpy(vd, "MICROSOFT*XBOX*MEDIA", 20);
    memcpy(vd + 20, &root.first, 4);
    memcpy(vd + 24, &root.second, 4);
    memcpy(vd + 0x7EC, "MICROSOFT*XBOX*MEDIA", 20);
    return img;
}

static File folder(const std::string &name, const std::vector<File> &files) { return {name, "", files, true}; }

static std::string pack_image(const std::string &file)
{
    return image({folder("content", {folder("$c", {folder("5443000300030002", {{"ContentMeta.xbx", "meta"}, {file, "data"}})})})});
}

static void image_tests(const fs::path &w)
{
    const fs::path iso = w / L"dlc.iso", hdd = w / L"box/a/b/c/hdd";
    const fs::path packs = hdd / L"Partition1/TDATA/54430003/$c";
    fs::create_directories(hdd);
    put(iso, pack_image("pack.bin"));
    install::DlcResult r = install::install_dlc(iso, hdd, install::Edition::Ng04);
    check("a good image: installed", r.state == install::DlcResult::Done && get(packs / L"5443000300030002/pack.bin") == "data");

    auto outside = [&] { // files not under $c, in the folders above it
        int n = 0;
        for (const auto &f : tree(w / L"box")) n += f.first.find(L"54430003\\$c\\") == std::wstring::npos;
        return n;
    };
    for (const char *name : {"..\\..\\..\\..\\..\\..\\out.bin", "../../../../out.bin", "..", ".", "a:b", "..  ", "x\\..\\..\\..\\out.bin", "C:\\out.bin"}) {
        put(iso, pack_image(name));
        r = install::install_dlc(iso, hdd, install::Edition::Ng04);
        check(("a file named \"" + std::string(name) + "\": refused").c_str(), r.state != install::DlcResult::Done && !outside());
    }

    // a directory whose entries lead to each other, and a folder that holds itself
    std::string img = pack_image("pack.bin");
    const size_t entry = img.find("ContentMeta.xbx") - 14;
    std::string loop = img;
    const uint16_t second = (uint16_t)((img.find("pack.bin") - 14 - entry) / 4), first = 0x4000;
    memcpy(&loop[entry], &second, 2); // left and right both lead to the second entry
    memcpy(&loop[entry + 2], &second, 2);
    put(iso, loop);
    r = install::install_dlc(iso, hdd, install::Edition::Ng04);
    check("two ways to one entry: refused", r.state != install::DlcResult::Done);
    memcpy(&loop[entry], &first, 2); // beyond the directory
    put(iso, loop);
    r = install::install_dlc(iso, hdd, install::Edition::Ng04);
    check("an entry beyond its directory: refused", r.state != install::DlcResult::Done);

    // an image cut short: the pack already installed is as it was
    const auto before = tree(hdd);
    img = pack_image("pack.bin");
    put(iso, img.substr(0, img.size() - 1));
    install::install_dlc(iso, hdd, install::Edition::Ng04);
    std::string big = image({folder("content", {folder("$c", {folder("5443000300030002", {{"ContentMeta.xbx", "new"}, {"pack.bin", "new"}})})})});
    uint32_t size = 0x7FFFFFFF; // longer than the image
    memcpy(&big[big.find("pack.bin") - 14 + 8], &size, 4);
    put(iso, big);
    r = install::install_dlc(iso, hdd, install::Edition::Ng04);
    check("a file longer than the image: refused", r.state == install::DlcResult::Failed);
    check("a file longer than the image: the installed pack is as it was", tree(hdd) == before);

    // any bytes: no crash, no hang, nothing outside
    std::mt19937 rnd(2);
    const std::string good = pack_image("pack.bin");
    for (int i = 0; i < 400; i++) {
        std::string b = good;
        for (int k = 1 + rnd() % 6; k--;) b[33 * kSector + rnd() % (b.size() - 33 * kSector)] = (char)rnd();
        put(iso, b);
        install::identify_image(iso);
        install::install_dlc(iso, hdd, install::Edition::Ng04);
    }
    check("400 damaged images: nothing written outside", !outside());
}

int main()
{
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const fs::path w = fs::path(exe).parent_path() / (L"player_files_test_" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec;
    fs::remove_all(w, ec);
    saves_tests(w / L"saves");
    image_tests(w / L"image");
    fs::remove_all(w, ec);
    printf("player files: %s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}
