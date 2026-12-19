#include "game_cpu.h"

#include "common.h"
#include "xthread.h"

namespace game_cpu {
void bind_game_thread()
{
    if (DWORD_PTR m = g_game_cpu ? g_game_cpu : g_game_threads_mask) SetThreadAffinityMask(GetCurrentThread(), m);
}

void leave()
{
    if (XThread *t = xthread_current_or_null()) t->off_game_cpu = true;
    DWORD_PTR proc = 0, sys = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
    if (g_game_cpu && (proc & ~g_game_cpu)) SetThreadAffinityMask(GetCurrentThread(), proc & ~g_game_cpu);
}
} // namespace game_cpu
