// The lock of the CRI middleware (ADX, Sofdec) in Dead or Alive 3 and Dead or Alive Xtreme Beach Volleyball.
//
// Theirs is made of scheduling (DOAX 0x189C40 / 0x189C80, DOA3 0x16A450 / 0x16A490): the first to enter keeps its priority
// in one global, goes to 16 and resumes a thread that only counts, at priority 2, so that nobody below runs while the
// holder sleeps; the last to leave suspends that thread and goes back to the priority kept. Here that fails in two ways:
//  - the one leaving has counted down to 0 and then waits for the host in NtSuspendThread: another thread enters and
//    overwrites the priority kept. In Xtreme the main thread was left with another's, -2, in 12 of 13 runs;
//  - the counting thread then starves the main thread, and any thread that holds a lock of the host's (its heap, the log)
//    the holder may need (run/r097_perf, r106_doax: the game stood still).
// So a lock with an owner instead. The holder still goes to 16, its own priority kept with it; the counting thread is never
// resumed.
//
// The library also takes the lock through wrappers with a count of their own (BuildProfile::cri_lock counted): "if
// (!count) lock(); count++" and "if (!--count) unlock()", one count for all threads. On the console a thread that sees
// the count above 0 cannot exist: the holder is at 16, and while it sleeps the counting thread keeps every thread at 2 or
// below (the CRI threads are at 1) off the CPU. Here, while the owner waits in a host call, another CRI thread could run,
// see the count above 0 and go into a ring buffer without the lock. So each wrapper takes the lock with an owner on every
// entry (it nests), and keeps its count as before. A hardening: a test probe found no such entry in 20 runs of Xtreme
// (branch cri-probe-TEST, run/cri_hunt2). Xtreme's freeze in a ring buffer (the stream joint's check, 0x1896DB, then the
// error callback's jmp $, 0x189310) had another cause, the game's threads run out of their priority order on the host
// (below). --cri-shared-counts: the wrappers as they were.
//
// Xtreme's sound server (thread 0x189D60, Xbox priority 1) runs a pass of the library's decoders each time it wakes,
// and the main thread (0) stops a stream without the lock (ADXT stop 0x1884E0 resets its ring: the library's own callers
// stop before they lock, 0x189B01, 0x189BD3). On the console that is safe: the main thread cannot run while the server
// is ready. On the host Windows raises the main thread for a while after its waits (NORMAL to 10, above the server's
// ABOVE_NORMAL 9), and it stopped a stream in the middle of a pass: the ring's check failed and the library stopped in
// its error callback (0x1896DB, then jmp $ at 0x189310; run/cri_hunt2 fix_r7, run/cri_hunt3 r6). So the pass runs at 16,
// like the lock's holder, and the thread goes back to its priority after it. Keeping Windows' boosts off the game's
// threads instead (as the game asks: kernel/k_thread.cpp KeSetDisableBoostThread) also stopped it, at a cost of 12 % of
// a frame (run/ab_thr). --cri-server-as-game: the pass at the server's priority.
//
// From the DOA port (doa-v1.1.0-final kernel/cri_lock.cpp); the two functions' addresses are the build's
// (BuildProfile::cri_lock).
#include "kernel/cri_lock.h"

#include "build_profile.h"
#include "common.h"
#include "kernel/kexports.h"
#include "kernel/nt.h"
#include "xthread.h"

#include <chrono>
#include <condition_variable>
#include <initializer_list>
#include <mutex>

namespace {

std::mutex g_m;
std::condition_variable g_free;
DWORD g_owner;
int g_depth;
int g_priority;              // the owner's, before it entered
thread_local int t_passed;   // entered without owning it (below)

void __cdecl cri_lock(void *)
{
    const DWORD me = GetCurrentThreadId();
    {
        std::unique_lock<std::mutex> lk(g_m);
        if (g_owner == me) {
            g_depth++;
            return;
        }
        // The original lets a thread in whenever it runs at all. One the holder waits for would hang here, so it passes too
        if (t_passed || !g_free.wait_for(lk, std::chrono::seconds(1), [] { return !g_owner; })) {
            if (!t_passed++) KNOTE_ONCE("CRI lock: held for a second by thread %lu, thread %lu goes on without it", g_owner, me);
            return;
        }
        g_owner = me;
        g_depth = 1;
    }
    XThread *t = xthread_current();
    g_priority = t->base_priority; // ours alone while we own it
    xk::KeSetBasePriorityThread(xthread_kthread(t), 16);
}

void __cdecl cri_unlock(void *)
{
    int priority;
    {
        std::lock_guard<std::mutex> lk(g_m);
        if (g_owner != GetCurrentThreadId()) {
            if (t_passed) t_passed--;
            else KNOTE_ONCE("CRI lock: left by thread %lu, which does not hold it", GetCurrentThreadId());
            return;
        }
        if (--g_depth) return;
        priority = g_priority;
        g_owner = 0;
    }
    g_free.notify_one();
    xk::KeSetBasePriorityThread(xthread_kthread(xthread_current()), priority);
}

uint32_t g_exec;          // the library's exec of one lane of decoders: int __cdecl exec(int lane)

int __cdecl server_pass()
{
    XThread *t = xthread_current();
    const int was = t->base_priority;
    xk::KeSetBasePriorityThread(xthread_kthread(t), 16);
    const int r = ((int(__cdecl *)(int))(uintptr_t)g_exec)(2);
    {
        std::lock_guard<std::mutex> lk(g_m);
        if (g_owner == GetCurrentThreadId()) // its unlock would put it back at 16
            KNOTE_ONCE("CRI server: a pass ended holding the CRI lock");
    }
    xk::KeSetBasePriorityThread(xthread_kthread(t), was);
    return r;
}

// The count wrappers (at most two a build): the lock on every entry, the game's count kept as it was and returned as
// the stream joints' wrapper returns it (no caller found reads it). The game's own enter locks through the library's
// callback slot (0x193A20 calls [0x3B7F70]), which the server's set-up and end leave empty (0x193E60): then it takes no
// lock at all; these always take the port's.
volatile int *g_count[2];

template <int I> int __cdecl counted_enter()
{
    cri_lock(nullptr);
    return ++*g_count[I];
}

template <int I> int __cdecl counted_leave()
{
    const int left = --*g_count[I];
    cri_unlock(nullptr);
    return left;
}

void jump_to(uint32_t at, void *to)
{
    uint8_t *p = (uint8_t *)(uintptr_t)at;
    DWORD old;
    VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old);
    p[0] = 0xE9;
    *(int32_t *)(p + 1) = (int32_t)((uintptr_t)to - (uintptr_t)(p + 5));
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
}

bool bytes_at(uint32_t at, std::initializer_list<int> want, uint32_t count) // -1 in want: the count's 4 bytes
{
    const uint8_t *p = (const uint8_t *)(uintptr_t)at;
    for (int w : want) {
        if (w < 0) {
            if (*(const uint32_t *)p != count) return false;
            p += 4;
        } else if (*p++ != (uint8_t)w) {
            return false;
        }
    }
    return true;
}

// "mov eax, [count]; test eax, eax; jnz +5; call lock" / "mov eax, [count]; dec eax; mov [count], eax; jnz +5; jmp
// unlock" or "dec [count]; jnz +5; jmp unlock"
bool counted_code(const CriCountedLock &c)
{
    return bytes_at(c.enter, {0xA1, -1, 0x85, 0xC0, 0x75, 0x05, 0xE8}, c.count) &&
           (bytes_at(c.leave, {0xA1, -1, 0x48, 0xA3, -1, 0x75, 0x05, 0xE9}, c.count) ||
            bytes_at(c.leave, {0xFF, 0x0D, -1, 0x75, 0x05, 0xE9}, c.count));
}

} // namespace

bool install_cri_lock(const BuildProfile &profile)
{
    const CriLockSites *sites = profile.cri_lock;
    if (!sites) return true;
    const struct {
        uint32_t at;
        uint8_t first[2];
        void *to;
    } hooks[] = {{sites->lock, {0xA1, 0}, (void *)&cri_lock}, {sites->unlock, {0xFF, 0x0D}, (void *)&cri_unlock}};
    for (const auto &h : hooks) {
        const uint8_t *p = (const uint8_t *)(uintptr_t)h.at;
        if (p[0] != h.first[0] || (h.first[1] && p[1] != h.first[1])) { // mov eax, [count] / dec [count]
            logf("kernel: the CRI lock's code is not at 0x%08x", h.at);
            return false;
        }
    }
    for (const CriCountedLock &c : sites->counted)
        if (c.enter && !counted_code(c)) {
            logf("kernel: the CRI lock's count wrapper is not at 0x%08x / 0x%08x (count 0x%08x)", c.enter, c.leave, c.count);
            return false;
        }
    // The pass "push 2; call exec", and the exec's start "push ebx; push ebp; push esi; mov esi, [esp+10h]; xor ebx, ebx;
    // shl esi, 2" (the same in every CRI build)
    const uint8_t *pass = (const uint8_t *)(uintptr_t)sites->server_pass;
    const uint32_t exec = pass ? sites->server_pass + 7 + *(const int32_t *)(pass + 3) : 0;
    if (pass && !(bytes_at(sites->server_pass, {0x6A, 0x02, 0xE8}, 0) &&
                  bytes_at(exec, {0x53, 0x55, 0x56, 0x8B, 0x74, 0x24, 0x10, 0x33, 0xDB, 0xC1, 0xE6, 0x02}, 0))) {
        logf("kernel: the CRI server's pass is not at 0x%08x", sites->server_pass);
        return false;
    }
    for (const auto &h : hooks) jump_to(h.at, h.to);
    if (pass && g_cfg.cri_server_raised) {
        g_exec = exec;
        jump_to(sites->server_pass, (void *)&server_pass);
        logf("kernel: the CRI server's pass (0x%08x, exec 0x%08x) runs above the game's threads", sites->server_pass, g_exec);
    }
    logf("kernel: the CRI library's lock (0x%08x, 0x%08x) is the port's", sites->lock, sites->unlock);
    if (g_cfg.cri_shared_counts) {
        logf("kernel: --cri-shared-counts: the CRI lock's count wrappers as the game has them (one count for all threads)");
        return true;
    }
    static_assert(sizeof sites->counted / sizeof sites->counted[0] == 2, "counted_enter<I> / counted_leave<I> below");
    void *const enters[2] = {(void *)&counted_enter<0>, (void *)&counted_enter<1>};
    void *const leaves[2] = {(void *)&counted_leave<0>, (void *)&counted_leave<1>};
    for (int i = 0; i < 2; i++) {
        const CriCountedLock &c = sites->counted[i];
        if (!c.enter) continue;
        g_count[i] = (volatile int *)(uintptr_t)c.count;
        jump_to(c.enter, enters[i]);
        jump_to(c.leave, leaves[i]);
        logf("kernel: the CRI lock's count wrapper 0x%08x / 0x%08x takes the lock on every entry (count 0x%08x kept)", c.enter,
             c.leave, c.count);
    }
    return true;
}
