// An XBE's identity among the builds the port knows (known_xbes.inc), for the loader and the launcher.
//
// extract-xiso, the usual tool for trimmed images, changes one byte of each program it copies by default: the XDK
// start-up's media check (XapiInitProcess: call the drive check, test eax,eax, jge) becomes a jmp. Its pattern
// XISO_MEDIA_ENABLE is E8 CA FD FF FF 85 C0 7D; byte 7 becomes EB. Only programs built with the XDK whose code matches
// it are touched (Ninja Gaiden 2004's disc, its shop demo, its SNES programs; Black and DOA are not). A Redump image
// and an extract-xiso image of one disc are one build: the byte is put back before the program is hashed, and
// known_xbes.inc lists each program once, as the disc holds it. Nothing runs from the restored copy (the loader runs
// the file as it is: the check it skips is one the port never makes).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Puts extract-xiso's media patch back (every place its pattern matches with EB); returns how many bytes it put back
size_t undo_xiso_media_patch(std::vector<uint8_t> &xbe);
// The program's identity: the SHA-256 of its bytes with the patch put back (sha256.h's form; "" when unreadable);
// put_back, when given, says how many bytes were (0: the file is as the disc holds it)
std::string xbe_sha256(const std::vector<uint8_t> &xbe, size_t *put_back = nullptr);
std::string xbe_sha256_file(const std::wstring &path);
