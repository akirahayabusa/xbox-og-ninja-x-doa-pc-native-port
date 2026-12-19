// A guard for every game against one kind of standstill: a thread at the game's highest priority that never waits.
//
// The games' threads share one CPU and rely on the console's strict order: what a thread at 16 does, nobody below sees half
// done. Windows keeps that order except while the thread at 16 waits in the host, where the console would not; a game that
// then changes a priority or a flag at the wrong moment can leave a thread looping at 16 for something only a lower thread
// can do, and nothing else of the game runs again (the CRI idle thread, kernel/cri_lock.cpp: that one is fixed at its
// cause). On the console such a thread ends its work in milliseconds. So one that used the CPU for two whole seconds is
// taken as stuck: it goes to the lowest priority for a moment, the others run and can finish what it waits for, and it gets
// its priority back. A game that runs never comes here; the log says when one did, and where the thread was.
#include "kernel/starve_guard.h"

#include "common.h"
#include "game_cpu.h"
#include "xthread.h"

#include <map>

namespace {

constexpr DWORD kEveryMs = 500;  // a look at the threads' CPU times
constexpr int kStuckLooks = 4;   // this many looks in a row on the CPU all the time: stuck
constexpr DWORD kOthersMs = 30;  // what the others get

uint64_t cpu_time(HANDLE thread)
{
    FILETIME made, ended, kernel, user;
    if (!GetThreadTimes(thread, &made, &ended, &kernel, &user)) return 0;
    return ((uint64_t)kernel.dwHighDateTime << 32 | kernel.dwLowDateTime) + ((uint64_t)user.dwHighDateTime << 32 | user.dwLowDateTime);
}

void let_others_run(XThread *t)
{
    CONTEXT c = {};
    c.ContextFlags = CONTEXT_CONTROL;
    if (SuspendThread(t->host_handle) != (DWORD)-1) { // resumed before the log, whose lock it may hold
        GetThreadContext(t->host_handle, &c);
        ResumeThread(t->host_handle);
    }
    SetThreadPriority(t->host_handle, THREAD_PRIORITY_LOWEST);
    Sleep(kOthersMs);
    int given;
    // The game may give it another one meanwhile: KeSetBasePriorityThread writes base_priority before the host's level, so
    // a level this puts over a newer one is seen here and put right. (An XThread and its host_handle are never freed.)
    do {
        given = t->base_priority;
        SetThreadPriority(t->host_handle, host_priority(given));
    } while (given != t->base_priority);
    logf("[k] thread '%s' kept the game's CPU for %d ms at priority 16 (at 0x%08lx): the others ran for a moment, now %d", t->name,
         (int)(kEveryMs * kStuckLooks), c.Eip, given);
}

DWORD WINAPI guard(void *)
{
    game_cpu::leave();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    struct Seen {
        uint64_t cpu;
        int looks;
    };
    std::map<DWORD, Seen> seen; // by host thread id
    int most = 0; // the longest any thread came to, logged: how near a game that runs gets
    ULONGLONG last = GetTickCount64();
    for (;;) {
        Sleep(kEveryMs);
        const ULONGLONG now = GetTickCount64(), passed = now - last;
        last = now;
        for (XThread *t : xthread_all()) {
            if (host_priority(t->base_priority) != THREAD_PRIORITY_TIME_CRITICAL || !t->host_handle) {
                seen.erase(t->host_tid);
                continue;
            }
            const uint64_t cpu = cpu_time(t->host_handle);
            auto it = seen.find(t->host_tid);
            if (it == seen.end()) {
                seen[t->host_tid] = {cpu, 0};
                continue;
            }
            const bool all_of_it = cpu - it->second.cpu >= passed * 9000; // 90 %, in 100 ns
            it->second = {cpu, all_of_it ? it->second.looks + 1 : 0};
            if (it->second.looks > most) {
                most = it->second.looks;
                logf("[k] thread '%s' had the CPU for %d ms at priority %d", t->name, (int)(kEveryMs * most), t->base_priority);
            }
            if (it->second.looks < kStuckLooks) continue;
            it->second.looks = 0;
            let_others_run(t);
        }
    }
}

} // namespace

void starve_guard_start()
{
    if (!g_cfg.starve_guard) return;
    if (HANDLE h = CreateThread(nullptr, 0, guard, nullptr, 0, nullptr)) CloseHandle(h);
}
