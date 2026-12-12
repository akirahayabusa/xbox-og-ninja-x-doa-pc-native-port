/*
 * The game programs' stub: address-space owner for the Xbox image. Built once per game (loader/CMakeLists.txt):
 * Ninja Gaiden Black.exe with NGB_GAME=1, Ninja Gaiden.exe (2004) with NGB_GAME=2 and Dead or Alive's four with 4-7
 * (games/doa/programs.cpp); started without a game on the command line, each looks for its own game (hayabusa.dll,
 * BlackMainFor). Without NGB_GAME it calls BlackMain, as the
 * old Ninja Gaiden Black Any.exe did.
 *
 * Linked at base 0x10000 (/FIXED, no CRT). The uninitialized array below makes this image span
 * 0x10000 up to about 0x800000, which covers the XBE (0x10000-0x587a40). Windows maps the exe before
 * it creates the process heap, the main stack or anything else, so the range is guaranteed free.
 * Ninja Gaiden Black: image 0x10000-0xE17000 (size_of_image 0xE07000); Ninja Gaiden (2004) title update 1.06.04:
 * 0x10000-0xE9D000 (size_of_image 0xE8C020); its European disc 1.10.05: 0x10000-0xECEC20 (size_of_image 0xEBEC20),
 * Dead or Alive 2 Ultimate's DOA2.xbe: 0x10000-0x106DAE0. So the reserve is 0x1080000 (only address space: the
 * pages are committed when touched; 0xF00000 before Dead or Alive). A game whose image is larger gives its program its
 * own size (loader/CMakeLists.txt ngb_game_program ... RESERVE), so the others' stay as they are; hayabusa.dll
 * refuses an XBE that reaches past the program's image (image.cpp). tools/check_xdk.py fails a program that ends
 * less than 64 KB before the reserve's end.
 * hayabusa.dll (loaded through the import table) copies the XBE over this whole image, including these
 * PE headers and this code, so nothing here may run after BlackMain is entered. BlackMain never returns.
 */
#include <windows.h>

#ifndef XBOX_RESERVE_SIZE
#define XBOX_RESERVE_SIZE 0x01080000u
#endif

static unsigned char g_xbox_image_reserve[XBOX_RESERVE_SIZE];

#ifdef NGB_GAME
__declspec(dllimport) int __cdecl BlackMainFor(void *reserve, unsigned reserve_size, int game);

void __cdecl StubEntry(void)
{
    ExitProcess((UINT)BlackMainFor(g_xbox_image_reserve, XBOX_RESERVE_SIZE, NGB_GAME));
}
#else
__declspec(dllimport) int __cdecl BlackMain(void *reserve, unsigned reserve_size);

void __cdecl StubEntry(void)
{
    ExitProcess((UINT)BlackMain(g_xbox_image_reserve, XBOX_RESERVE_SIZE));
}
#endif
