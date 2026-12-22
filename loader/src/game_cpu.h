#pragma once
// The CPU the game's threads share, like the single-core Xbox (pin_to_one_cpu in main.cpp chooses it): which threads go
// on it and which stay off.
#include <windows.h>

#include <cstdint>
#include <string>

namespace game_cpu {
// The calling thread runs game code: on the game's CPU (or the performance cores, --multicore on a hybrid CPU).
void bind_game_thread();
// The calling thread is host code (the sound mixer, input, the perf sampler): off the game's CPU.
void leave();
// For a while (kernel/pass.cpp aside, irql.cpp DeviceInterrupt): off the game's CPU, to those in `mask` (host_mask), and
// back on it
void step_aside(DWORD_PTR mask);
void come_back();
DWORD_PTR host_mask(); // the CPUs beside the game's (0: there are none, or no game's CPU)
// The program's threads that have no CPUs of their own (the driver's, Direct3D's, the thread pools') go to the others too:
// what the thread that runs the game waits for must not need its CPU. Windows 10 and later; a preference, not a bound
void keep_others_off();
uint32_t thread_affinity(HANDLE thread); // 0: unknown
int thread_priority(HANDLE thread); // the one Windows runs it at now, 1 to 31 (0: unknown)
std::string thread_name(DWORD tid, bool *game); // a game thread's own, else its description or the module it started in
} // namespace game_cpu
