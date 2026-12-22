#pragma once
// The game's saves (project/docs/08 phase 3): Ninja Gaiden Black keeps them in the Xbox hard disk's UDATA\5443000d
// (one folder per slot, SaveMeta.xbx names it) and TDATA\5443000d (system.dat). Our hard disk has them under
// <hdd>\Partition1, xRevive under <its folder>\SaveData\Ninja Gaiden_ Black\HddData: both standard Xbox layout.
// Nothing here deletes a save: what a restore, import or export replaces is first moved into a dated backup.
#include <cstdint>
#include <atomic>
#include <string>
#include <vector>

namespace saves {

struct Slot {
    std::wstring name;   // SaveMeta.xbx "Name=": "18. CHAPTER 15 009:56" (slot, chapter, play time)
    long long time;      // last written, seconds since 1970
    std::wstring folder; // its folder in UDATA\<title> (12 hex digits: the game's hash of the whole name)
    bool here = true;    // signed for this port (signed_here; filled only where it is shown)
};

struct Backup {
    std::wstring dir;  // the backup's folder (UDATA, TDATA inside)
    std::wstring note; // what made it: "" by hand, "before-restore", "before-import", "xrevive-before-export"
    long long time;    // when it was made
    int slots;
};

// The game whose saves these are: its title id folder name ("5443000d" Ninja Gaiden Black, the default; "54430003"
// Ninja Gaiden 2004). Downloadable content in TDATA ($u, $c) is no save: nothing here copies or moves it.
// The title the functions below work on; tdata_saves: its files in TDATA are saves too (Dead or Alive: 3 keeps its one
// save there), else TDATA holds the system save (Ninja Gaiden: system.dat)
void set_title(const std::wstring &title, bool tdata_saves);
// That title as set, for a thread of its own to keep (the re-sign's: the window may show another game meanwhile)
struct Title {
    std::wstring id;
    bool tdata_saves = false;
};
Title title();
// While it lives, this thread's functions below work on that title, whatever set_title does on another thread
class TitleOnThisThread {
public:
    explicit TitleOnThisThread(const Title &t);
    ~TitleOnThisThread();
    TitleOnThisThread(const TitleOnThisThread &) = delete;
    TitleOnThisThread &operator=(const TitleOnThisThread &) = delete;
};
std::wstring our_root(const std::wstring &hdd);           // <hdd>\Partition1
std::wstring xrevive_root(const std::wstring &folder);    // <xRevive folder>\SaveData\Ninja Gaiden_ Black\HddData
bool has_saves(const std::wstring &root);                 // a slot or the system save there (not just icons)
std::wstring find_root(const std::wstring &folder);       // where the title's saves are in a chosen folder: it, its Partition1 ...; "" none
std::vector<Slot> slots(const std::wstring &root);        // newest first
std::vector<Backup> backups(const std::wstring &backup_root); // newest first

// Ninja Gaiden Black's slots that claim the same slot number, each group oldest first. The game files a slot under
// the number its name starts with (x2.1 0x1DA220: wcstol(name) - 1 into a 30-entry table), a later one with the same
// number replacing the earlier in the table, so only one of them is shown; overwriting it deletes only that one. The
// game itself never makes two (a new save takes the first free number, 0x1DA0B0; an overwrite deletes the old first,
// 0x1DA1B0); they come from copying another save folder's slots in by hand: a slot's folder is a hash of its whole
// name (0x328CCB), so two names with the same number but another chapter or time never collide as folders.
std::vector<std::vector<Slot>> same_number(const std::vector<Slot> &slots);

// Whether a slot's save000.dat is signed for this port (resign below): false for one from another Xbox, xemu or player
bool signed_here(const std::wstring &root, const std::wstring &folder);

// Removes one of those: the slot folder `folder` of root's UDATA\<title>, after checking, on the disk as it is now,
// that the name is one the game makes (12 hex digits), that it is a real folder straight under UDATA\<title> (not a
// link), that it still holds the save named `name`, and that its number still has another save, so a number's last
// save is never removed; then the folder goes to the Recycle Bin (no backup: the user found those backups clutter, the
// bin keeps it to take back). *changed: the check failed (nothing was touched; read the saves again).
bool remove_duplicate(const std::wstring &root, const std::wstring &folder, const std::wstring &name, std::wstring *error,
                      bool *changed);

// A copy of root's saves in backup_root\<date>[_note]; *made = its folder
bool backup(const std::wstring &root, const std::wstring &backup_root, const std::wstring &note, std::wstring *made,
            std::wstring *error);
// to's saves moved into a backup (note), then from's copied to `to` (restore a backup, import, export)
bool replace(const std::wstring &from, const std::wstring &to, const std::wstring &backup_root, const std::wstring &note,
             std::wstring *made, std::wstring *error);

// Saves signed for this port. A game signs a save with XAPI's XCalculateSignature: roamable, HMAC-SHA1(title key, the
// data), or bound to the console, HMAC-SHA1(console key, that). The title key (kernel XboxSignatureKey) is the title's
// own on an Xbox and in xemu; the port's keys are 16 zero bytes both (loader kernel/k_misc.cpp, kernel/ktable.cpp: the
// console key whatever online play does). So a save made on another Xbox, in xemu or by another player, or with
// online play on before 1.2.1, has another signature here, roamable or not, and reads as damaged. Which files a game
// signs, how and where is its own (games.cpp, each from the game's code, checked on files the game wrote).
struct SignedPart {
    uint32_t sig;  // where the 20 bytes are
    uint32_t data; // what they sign: from here
    uint32_t len;  // this long; 0: to the end of the file
};
struct Signing {             // one kind of file; a game's list ends with files == nullptr
    const wchar_t *files;    // the names, space-separated, * a wildcard, in TDATA and in each slot
    uint32_t size;           // files of another size are left alone; 0: any size
    bool console;            // bound to the console (two HMACs), else roamable (one)
    const SignedPart *parts;
    int part_count;
    bool doa_profile = false; // also encrypted with the console's address (doa_profile.h): made again with the port's first
};
extern const SignedPart kSignedFirst20; // the signature in the first 20 bytes, over the rest of the file
// resign signs every file of the list's kinds again; when any is to change, the title's saves are first copied into a
// backup ("before-resign", *made). *count: files signed again (0: all were right). A Dead or Alive Ultimate profile from
// another console is first made again with the port's address, once the address it was made with is found (up to a
// minute or two each; progress 0..1000 meanwhile); *not_opened: the profiles none of an Xbox's addresses opens, left as
// they were. cancel: nothing written (false, *error empty).
bool resign(const std::wstring &root, const std::wstring &backup_root, const Signing *kinds, int *count,
            std::wstring *made, std::wstring *error, std::vector<std::wstring> *not_opened = nullptr,
            std::atomic<int> *progress = nullptr, const std::atomic<bool> *cancel = nullptr);

} // namespace saves
