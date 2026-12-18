// The player's music as the console's soundtracks (project/docs/42). The games that let the player choose music from
// the hard disk (Dead or Alive Xtreme's radio, among many) do it with the XDK's soundtrack functions, which are the
// game's own code: they read TDATA\FFFE0000\MUSIC\ST.DB and play its WMA songs with the game's own WMA decoder. Without
// a music folder (g_cfg.music_dir) nothing here runs and they read the saves' own MUSIC folder as before. With one, the
// ST.DB they open is made here: the saves' own soundtracks, the folder's own ST.DB's (copied from a console, as it is),
// and the folder's music files (MP3, AAC, FLAC, WAV, WMA...) as more soundtracks, one a folder. A WMA the console's decoder
// plays is used as it is; the rest are converted to one by Windows' Media Foundation on a thread of its own, away from
// the game's CPU and below its priority, into the port's cache\music folder (once: kept for the next runs; a file whose
// music left the folder deleted). A folder's soundtrack shows once all its songs are ready, whole (the games keep what they read of one: it must not
// change after), its id and its songs' the same each run.
#pragma once

#include <string>

namespace soundtrack {

// For a game whose own code lists the soundtracks (games.h GameHooks::soundtracks, set by its game), with the hard disk's folder known,
// before the game runs; the other games never call it (with a music folder set, main.cpp logs that it is not used)
void start(const std::wstring &hdd);
// A path on the hard disk's partition 1 (lower case, from its root: "\tdata\fffe0000\music\..."): the host file to open
// instead; false: as it is
bool redirect(const std::string &rest, std::wstring &host);

} // namespace soundtrack
