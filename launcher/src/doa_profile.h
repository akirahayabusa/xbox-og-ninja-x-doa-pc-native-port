#pragma once
// Dead or Alive Ultimate's profiles (ups.dat): encrypted with the address of the console that wrote them, so a profile
// from another Xbox or from xemu reads as damaged here even with the port's signature (saves.h resign). Both games of the
// disc and their title update read and write them alike (DOA2.xbe 0x216E0 reads, 0x21590 writes; Doa1.xbe 0xA4BC0 writes):
//   [20-byte signature][seed, 4 bytes][body]
//   key words = { seed, the address' bytes 0-3, bytes 4-5 } (little-endian), MT19937 init_by_array with them;
//   its first 14 numbers are a 56-byte Blowfish key, the next ones XOR the body's 32-bit words; then Blowfish (ECB,
//   little-endian words) over the body. The plain body's first byte counts the padding at its end (the bytes at 0x3C298C),
//   and the body ends with "Lightning Offering Guy" (0x20610). The address comes from XNetGetTitleXnAddr (XNADDR +10);
//   the port gives the saves 00:50:F2:00:00:01 (loader games/doa/doa.cpp save_title_xnaddr).
#include <atomic>
#include <cstdint>
#include <vector>

namespace doa_profile {

extern const uint8_t kPortAddress[6]; // the port's own (never change it: every profile made here would read as damaged)

// Whether the file opens with this console address (the end of its plain body is the game's)
bool opens(const std::vector<uint8_t> &file, const uint8_t address[6]);

// The address of the console the file was made on, among Xbox consoles' (Microsoft's 00:50:F2:xx:xx:xx), on all but two
// of the CPU's threads. progress: 0..1000 while it looks; cancel: stop (false then). Up to a minute or two.
bool find_address(const std::vector<uint8_t> &file, uint8_t address[6], std::atomic<int> *progress,
                  const std::atomic<bool> *cancel);

// The file made again with `to` in place of `from` (its signature is the caller's: saves.cpp signs it after)
bool encrypt_again(std::vector<uint8_t> &file, const uint8_t from[6], const uint8_t to[6]);

// file's body from a plain one (a multiple of 8 bytes), with file's seed (bytes 20-23) and that address, as the game
// writes it (the signature not touched)
void encrypt(std::vector<uint8_t> &file, const std::vector<uint8_t> &plain, const uint8_t address[6]);

} // namespace doa_profile
