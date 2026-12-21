// Tests of the code the loader and the launcher share (shared/), run after every build (loader/CMakeLists.txt): a
// failure fails the build. docs/34 §3.
//   key names: every key the settings file can hold spelled and read back as itself, every spelling read case-blind,
//   "none" and nothing as no key; the layout: every input named once, no default key on two inputs, every default key
//   spelled by name (not 0xNN); SHA-256: the standard's test vectors (FIPS 180-2: "abc", the empty message) and a
//   file, as the known builds are told by it; an XBE's identity (xbe_identity.h): extract-xiso's changed byte put back,
//   nothing else touched.
#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "command_line.h"
#include "hayabusa_ini.h"
#include "keynames.h"
#include "padlayout.h"
#include "sha256.h"
#include "xbe_identity.h"

static int g_failed;

static void fail(const char *what, const std::string &detail)
{
    printf("shared_tests: FAILED %s: %s\n", what, detail.c_str());
    g_failed++;
}

static std::string lower(std::string s)
{
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// hayabusa.ini's sections (shared/hayabusa_ini.cpp; docs/37 §18 5.1): a game reads the global keys and its own
// section, never another game's; an old file without sections is every game's until the first write shares it out
static void expect(const char *what, const std::string &got, const std::string &want)
{
    if (got != want) fail(what, "\"" + got + "\", wanted \"" + want + "\"");
}

// xbe_identity.h: a program from an extract-xiso image (jmp) and from the disc (jge) are one; nothing else changes
static void xbe_identity_tests()
{
    const uint8_t original[] = {0x90, 0xE8, 0xCA, 0xFD, 0xFF, 0xFF, 0x85, 0xC0, 0x7D, 0x05, 0x57};
    std::vector<uint8_t> disc(original, original + sizeof original);
    std::vector<uint8_t> xiso = disc;
    xiso[8] = 0xEB;
    expect("identity: disc and extract-xiso copies", xbe_sha256(xiso), sha256_hex(disc));
    expect("identity: the disc's copy as it is", xbe_sha256(disc), sha256_hex(disc));
    std::vector<uint8_t> other = xiso;
    other[2] = 0xCB; // another call: not extract-xiso's pattern, left alone
    expect("identity: another program's jmp", xbe_sha256(other), sha256_hex(other));
    std::vector<uint8_t> two = xiso;
    two.insert(two.end(), xiso.begin(), xiso.end());
    if (undo_xiso_media_patch(two) != 2 || two[8] != 0x7D || two[sizeof original + 8] != 0x7D) fail("identity", "two places");
    std::vector<uint8_t> tail(xiso.begin(), xiso.begin() + 8); // the pattern cut short at the end: nothing read past it
    expect("identity: a cut pattern", xbe_sha256(tail), sha256_hex(tail));
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    GetTempPathW(MAX_PATH, dir);
    GetTempFileNameW(dir, L"xbe", 0, path);
    if (FILE *f = _wfopen(path, L"wb")) {
        fwrite(xiso.data(), 1, xiso.size(), f);
        fclose(f);
    }
    expect("identity: a file", xbe_sha256_file(path), sha256_hex(disc));
    DeleteFileW(path);
    if (!xbe_sha256_file(L"").empty()) fail("identity", "no file");
}

// The file itself: a save that cannot be made leaves the old one whole, and a file that cannot be read is not taken for
// a missing one (its settings would be saved over)
static void hayabusa_ini_file_tests()
{
    using namespace hini;
    const std::wstring path = L"shared_tests_hayabusa.ini", part = path + L".tmp";
    auto there = [](const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; };
    auto msaa = [&] {
        File f;
        return load(path, &f) ? get(f, "black", "msaa") : std::string("unreadable");
    };
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileW(path.c_str());
    File f;
    if (!load_for_change(path, &f) || f.head != new_head()) fail("no file", "not a new one's head");
    set_line(f, "black", "msaa", "msaa = 4");
    if (!save(path, f) || there(part)) fail("save", "not saved, or its part file left");
    expect("saved", msaa(), "4");

    File g;
    if (!load_for_change(path, &g)) fail("load_for_change", "a readable file refused");
    set_line(g, "black", "msaa", "msaa = 8");
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY);
    if (save(path, g) || there(part)) fail("read-only", "said to be saved, or its part file left");
    expect("read-only: the old settings stay", msaa(), "4");
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);

    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); // another program has it
    File held;
    if (load_for_change(path, &held)) fail("held open", "taken for a missing file");
    if (save(path, g)) fail("held open", "said to be saved");
    CloseHandle(h);
    expect("held open: the old settings stay", msaa(), "4");
    if (!save(path, g)) fail("free again", "not saved");
    expect("free again", msaa(), "8");

    fclose(_wfopen(path.c_str(), L"w"));
    if (!load_for_change(path, &f) || f.head != new_head()) fail("an empty file", "not a new one's head");
    DeleteFileW(path.c_str());
}

static void hayabusa_ini_tests()
{
    using namespace hini;
    // an old file (black.ini carried over, or a DOA 1.x hayabusa.ini): no sections
    const std::vector<std::string> old = {"# BLACK PC port settings", "language = 2", "aspect = 21:9", "msaa = 4",
                                          "move_flash = 0", "kb_a = J", "kp1_a = K", "online = 1", "online_upnp = 1"};
    File f = parse(old);
    expect("old file: Black reads its aspect", get(f, "black", "aspect"), "21:9");
    expect("old file: DOA2 reads the same starting values", get(f, "doa2u", "msaa"), "4");
    expect("old file: a global key", get(f, "doax", "language"), "2");
    if (lines(f) != old) fail("old file", "not written back as it was read");

    // the first write shares the old values out
    set_line(f, "doa2u", "msaa", "msaa = 8");
    expect("after the write: DOA2's own", get(f, "doa2u", "msaa"), "8");
    expect("after the write: Black keeps the old value", get(f, "black", "msaa"), "4");
    expect("after the write: 2004 too", get(f, "ng04", "msaa"), "4");
    expect("after the write: DOA3 too", get(f, "doa3", "msaa"), "4");
    expect("DOA has no 21:9: its default", get(f, "doa3", "aspect"), "");
    expect("Black keeps 21:9", get(f, "black", "aspect"), "21:9");
    expect("DOA has no screen-flash setting", get(f, "doa1u", "move_flash"), "");
    expect("Ninja Gaiden's keys stay Ninja Gaiden's", get(f, "doax", "kb_a"), "");
    expect("Ninja Gaiden has no second keyboard player", get(f, "black", "kp1_a"), "");
    expect("DOA keeps its player's keys", get(f, "doa2u", "kp1_a"), "K");
    expect("the online switch is each game's", get(f, "ng04", "online"), "1");
    expect("a global key after the split", get(f, "black", "online_upnp"), "1");
    expect("Tenchu 3 takes the old values it has", get(f, "tenchu3", "msaa"), "4");
    expect("Tenchu 3 has no picture shape (4:3 only)", get(f, "tenchu3", "aspect"), "");
    expect("Tenchu 3 has no screen-flash setting", get(f, "tenchu3", "move_flash"), "");
    expect("Tenchu 3: Ninja Gaiden's keys are not its", get(f, "tenchu3", "kb_a"), "");
    expect("Tenchu 3 has a player's keys as DOA", get(f, "tenchu3", "kp1_a"), "K");
    expect("Tenchu 3: a global key", get(f, "tenchu3", "language"), "2");
    if (f.sections.size() != game_sections().size()) fail("the split", std::to_string(f.sections.size()) + " sections");
    for (const std::string &l : f.head)
        if (!key_of(l).empty() && !is_global(key_of(l))) fail("the head keeps a game's key", l);
    if (f.head.empty() || f.head[0] != "# BLACK PC port settings") fail("the head", "lost its comment");

    // one game's change is not another's
    set_line(f, "black", "aspect", "aspect = 16:10");
    expect("Black changed", get(f, "black", "aspect"), "16:10");
    expect("2004 did not", get(f, "ng04", "aspect"), "21:9");
    // a global change is every game's, written once in the head
    set_line(f, "doa3", "language", "language = 5");
    expect("language from DOA3", get(f, "black", "language"), "5");
    int n = 0;
    for (const std::string &l : lines(f)) n += key_of(l) == "language";
    if (n != 1) fail("a global key", std::to_string(n) + " lines");

    // written and read again: the same
    File g = parse(lines(f));
    for (const char *s : game_sections())
        if (lines_for(g, s) != lines_for(f, s)) fail("read back", s);

    // a game with no section of its own in a file with sections: the global keys and its defaults, nobody else's
    File h = parse({"language = 3", "[black]", "aspect = 16:10"});
    expect("no section: no other game's value", get(h, "doa3", "aspect"), "");
    expect("no section: the global keys", get(h, "doa3", "language"), "3");
    set_line(h, "doa3", "aspect", "aspect = 4:3");
    expect("its section made", get(h, "doa3", "aspect"), "4:3");
    expect("Black's untouched", get(h, "black", "aspect"), "16:10");
    // a global key written by hand into a section is not that game's to change
    File k = parse({"language = 3", "[black]", "language = 7"});
    expect("a global key in a section", get(k, "black", "language"), "3");
    // a key twice (a hand edit): the later wins when read; one line once written
    File d = parse({"[black]", "fov = 80", "fov = 90"});
    expect("twice: the later", get(d, "black", "fov"), "90");
    set_line(d, "black", "fov", "fov = 95");
    n = 0;
    for (const std::string &l : lines(d)) n += key_of(l) == "fov";
    if (n != 1) fail("twice", std::to_string(n) + " lines after a write");
    // an old file with only global keys stays without sections until a game key is written
    File o = parse({"language = 4"});
    split_old_values(o);
    if (!o.sections.empty()) fail("only global keys", "sections made");

    // what a game does not have (shared/known_games.inc): each kind of pattern, taking a setting away and not
    auto applies_is = [](const char *what, const char *section, const char *key, const char *value, bool want) {
        if (applies(section, key, value) != want) fail(what, std::string(section) + " " + key + " = " + value);
    };
    applies_is("a key: Ninja Gaiden has no voice", "black", "voice", "1", false);
    applies_is("a key: Dead or Alive has voice", "doa2u", "voice", "1", true);
    applies_is("a key: Dead or Alive 3 has no voice", "doa3", "voice", "1", false);
    applies_is("Xtreme has ports", "doax", "pad_ports", "1", true);
    applies_is("a prefix: 2004 has no third pad", "ng04", "pad3_a", "B", false);
    applies_is("a prefix is a prefix: pad1 is not pad1_", "black", "pad1", "1", true);
    applies_is("a prefix: Dead or Alive has no Ninja Gaiden keys", "doa3", "kb_a", "J", false);
    applies_is("a prefix: Ninja Gaiden has them", "black", "kb_a", "J", true);
    applies_is("a value: Dead or Alive keeps 16:9", "doax", "aspect", "16:9", true);
    applies_is("a value: Dead or Alive has no 21:9", "doax", "aspect", "21:9", false);
    applies_is("a value: Ninja Gaiden has 21:9", "black", "aspect", "21:9", true);
    applies_is("not a game's section: everything", "nobody", "voice", "1", true);
    // Tenchu 3's list (LACKS_TENCHU), every pattern in it, and what it keeps
    for (const char *k : {"widescreen", "move_flash", "voice"})
        applies_is("a key: Tenchu 3 lacks it", "tenchu3", k, "1", false);
    applies_is("a key: Tenchu 3 has no 16:9", "tenchu3", "aspect", "16:9", false);
    applies_is("a key: Tenchu 3 has no 4:3 line either (its only shape)", "tenchu3", "aspect", "4:3", false);
    for (const char *k : {"kb_a", "padmap_a"})
        applies_is("a prefix: Tenchu 3 has two keyboard players and a remapping for each pad", "tenchu3", k, "B", false);
    for (const char *k : {"kp1_a", "kp2_a", "pad1_a", "pad2_a", "pad3_a", "pad4_a", "pad_ports", "pad_swap", "msaa", "scale", "shadow", "online"})
        applies_is("Tenchu 3 keeps it", "tenchu3", k, "1", true);

    // Tenchu 3's settings from before it had two keyboard players (1.2.3): what was changed stays the player's
    const std::vector<std::string> before = {"[black]", "kb_a = Space", "padmap_a = b",
                                             "[tenchu3]", "kb_a = Space", "kb_b = I", "kb_x = J,Num1", "padmap_a = b", "padmap_b = a", ""};
    File t = parse(before);
    carry_player_keys(t);
    expect("carried: a changed key is player 1's", get(t, "tenchu3", "kp1_a"), "Space");
    expect("carried: two keys", get(t, "tenchu3", "kp1_x"), "J,Num1");
    expect("carried: a key left as it was, the old default with it", get(t, "tenchu3", "kp1_lup"), "W");
    expect("carried: player 2 loses the key player 1 has", get(t, "tenchu3", "kp2_x"), keynames::ini_name(0xBC));
    expect("carried: and the arrows, player 1's right stick", get(t, "tenchu3", "kp2_lup"), "none");
    expect("carried: player 2's others are the defaults", get(t, "tenchu3", "kp2_a"), "");
    for (const char *k : {"pad1_a", "pad2_a", "pad3_a", "pad4_a"}) expect("carried: every pad's remapping", get(t, "tenchu3", k), "b");
    expect("carried: the old line stays", get(t, "tenchu3", "kb_a"), "Space");
    expect("carried: not Ninja Gaiden's", get(t, "black", "kp1_a"), "");
    const std::vector<std::string> once = lines(t);
    carry_player_keys(t);
    if (lines(t) != once) fail("carried", "a second time");
    File u = parse({"[tenchu3]", "kb_a = L", "kb_lup = W"}); // as the game writes them with nothing changed
    carry_player_keys(u);
    expect("carried: nothing changed, the new defaults", get(u, "tenchu3", "kp1_a"), "");
    File w = parse({"[tenchu3]", "kb_a = Space", "kp1_a = P"});
    carry_player_keys(w);
    expect("carried: not over the player's new keys", get(w, "tenchu3", "kp1_a") + get(w, "tenchu3", "kp1_b"), "P");
}

// command_line.h: what a program is started with is what it reads back, a folder with a backslash at its end included
static void quoted_tests()
{
    const std::vector<std::wstring> args = {L"--hdd", L"D:\\", L"D:\\my saves\\", L"C:\\a b\\c.xbe", L"", L"plain", L"a \"quoted\" word", L"back\\\"slash", L"\\\\server\\share\\\\"};
    std::wstring line = L"program.exe";
    for (const std::wstring &a : args) line += L" " + quoted(a);
    int n = 0;
    wchar_t **got = CommandLineToArgvW(line.c_str(), &n);
    bool same = got && n == (int)args.size() + 1;
    for (size_t i = 0; same && i < args.size(); i++) same = args[i] == got[i + 1];
    if (!same) fail("quoted", "a command line does not give back its arguments");
    LocalFree(got);
}

int main()
{
    // every key: name -> key -> the same name (the 256 virtual keys and the wheel)
    int keys = 0;
    for (unsigned k = 1; k <= keynames::KEY_WHEEL_DOWN; k++) {
        if (k > 0xFF && k < keynames::KEY_WHEEL_UP) continue;
        std::string n = keynames::ini_name((uint16_t)k);
        if (n.empty() || n == "none") fail("a key without a name", std::to_string(k));
        if (keynames::from_ini(n) != k) fail("a key read back as another", n + " " + std::to_string(k) + " -> " + std::to_string(keynames::from_ini(n)));
        if (keynames::from_ini(lower(n)) != k) fail("a name not read case-blind", lower(n));
        keys++;
    }
    // no key: written "none", read from "none", "NONE" and nothing; an unknown name is no key
    if (keynames::ini_name(0) != "none") fail("no key", keynames::ini_name(0));
    for (const char *s : {"none", "NONE", "", "NotAKey", "F25", "Num10"})
        if (keynames::from_ini(s)) fail("read as a key", s);
    // the mouse buttons and the wheel have words for names: players edit hayabusa.ini by hand, and "0x04" does not say
    // middle button (the loop above cannot tell: a hex name reads back too). From doa-native's keynames_test.
    for (unsigned k : {(unsigned)VK_LBUTTON, (unsigned)VK_RBUTTON, (unsigned)VK_MBUTTON, (unsigned)VK_XBUTTON1,
                       (unsigned)VK_XBUTTON2, (unsigned)keynames::KEY_WHEEL_UP, (unsigned)keynames::KEY_WHEEL_DOWN})
        if (keynames::ini_name((uint16_t)k).rfind("0x", 0) == 0)
            fail("a mouse button or the wheel without a word", keynames::ini_name((uint16_t)k));

    // the layout
    std::set<std::string> names;
    std::set<uint16_t> defaults;
    for (int i = 0; i < padlayout::kInputs; i++) {
        if (!names.insert(padlayout::kIni[i]).second) fail("an input named twice", padlayout::kIni[i]);
        for (uint16_t k : padlayout::kDefaults[i]) {
            if (!k) continue;
            if (!defaults.insert(k).second) fail("a default key on two inputs", keynames::ini_name(k));
            if (keynames::ini_name(k).rfind("0x", 0) == 0) fail("a default key without a name", keynames::ini_name(k));
        }
        if (!padlayout::kDefaults[i][0]) fail("an input without a default key", padlayout::kIni[i]);
    }

    // two players on one keyboard, each table: no key twice
    for (const auto *t : {&padlayout::kPlayerKeys, &padlayout::kPlayerKeysStick}) {
        std::set<uint16_t> used;
        for (const auto &player : *t)
            for (const auto &input : player)
                for (uint16_t k : input) {
                    if (!k) continue;
                    if (!used.insert(k).second) fail("a players' default key on two inputs", keynames::ini_name(k));
                }
    }
    // Tenchu 3's player 1 has the one player's keys, but for the camera (the right stick, the last four)
    for (int i = 0; i < padlayout::kInputs - 4; i++)
        if (memcmp(padlayout::kPlayerKeysStick[0][i], padlayout::kDefaults[i], sizeof padlayout::kDefaults[i]))
            fail("a key of Tenchu 3's player 1 is not 1.2.3's", padlayout::kIni[i]);
    if (&hini::player_keys("tenchu3") != &padlayout::kPlayerKeysStick || &hini::player_keys("doa2u") != &padlayout::kPlayerKeys)
        fail("the players' default keys", "Tenchu 3 walks with the stick, Dead or Alive with the D-pad");

    // SHA-256
    if (sha256_hex("abc", 3) != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") fail("sha256", "abc");
    if (sha256_hex("", 0) != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") fail("sha256", "empty");
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    GetTempPathW(MAX_PATH, dir);
    GetTempFileNameW(dir, L"sha", 0, path);
    if (FILE *f = _wfopen(path, L"wb")) {
        fwrite("abc", 1, 3, f);
        fclose(f);
    }
    if (sha256_file(path) != sha256_hex("abc", 3)) fail("sha256", "a file");
    DeleteFileW(path);
    if (!sha256_file(L"").empty()) fail("sha256", "no file");

    quoted_tests();
    xbe_identity_tests();
    hayabusa_ini_tests();
    hayabusa_ini_file_tests();

    if (g_failed) {
        printf("shared_tests: %d failed\n", g_failed);
        return 1;
    }
    printf("shared_tests: %d keys round-trip, %d inputs, all passed\n", keys, padlayout::kInputs);
    return 0;
}
