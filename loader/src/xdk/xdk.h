// The XDK layers (docs/35 §5b D). The loader's replacements are written for the libraries of XDK 5849 (Ninja Gaiden
// Black's, BLACK's, Dead or Alive Ultimate's) and hold for the later ones of the builds it runs; a program built with an
// older XDK numbers its states, shapes some calls, keeps its device fields or names its mix bins otherwise. Its layer is
// chosen by the builds of the libraries it links (the XBE's library table), never by the game:
//   D3D8 before 4361 (3925, 4134: Dead or Alive 3): xdk/oldxdk.cpp, the states translated, some calls reshaped;
//   D3D8 4361 to 4999 (4928: Dead or Alive Xtreme Beach Volleyball): xdk/x4928.cpp, three functions that read device fields;
//   DSOUND 3936 and before (Dead or Alive 3's American disc): mix bins as a bit mask (xdk_hooks.h).
// A layer's replacements are registered under its prefix ("oldxdk.", "x4928.") while it is installed only, so a table
// naming one for a program without that layer does not start (d3d/dispatch.cpp). What the shared code calls of a layer is
// in xdk_hooks.h.
#pragma once

#include "xdk_hooks.h"

#include <cstdint>

class Xbe;

namespace xd3d {

// The build of a library the program links (its name in the XBE's library table, e.g. "D3D8", "DSOUND"); 0: not linked
uint32_t xbe_library_build(const Xbe *xbe, const char *name);

// install_d3d_hooks: after g_layout is the program's, before its tables' replacements are looked up
void xdk_install(const Xbe *xbe);

// The layers' own (xdk/oldxdk.cpp, xdk/x4928.cpp)
void oldxdk_install(uint32_t d3d8_build);
void x4928_install();

} // namespace xd3d
