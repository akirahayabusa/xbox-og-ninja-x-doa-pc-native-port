#pragma once
// The game's process above ordinary programs while its window is in front (hayabusa.ini above_normal, the launcher's
// Graphics page; off by default). The console's CPU runs nothing but the game; here other programs' threads at the
// normal level can take the game CPU from the game's main thread for a while after it wakes. Above normal, the game's
// threads keep their order among themselves (kernel/k_thread.cpp host_priority: levels relative to the class) and stay
// below the desktop's compositor and the sound service; when another window comes to the front the process goes back to
// normal, so the program in front is not slowed down by the game behind it.
#include <windows.h>

namespace process_priority {
// The window's activation (WM_ACTIVATEAPP): in front, the class hayabusa.ini asks for; behind, normal
void on_activate(bool front);
} // namespace process_priority
