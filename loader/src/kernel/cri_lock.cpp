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
// Both games have two sound servers at Xbox priority 1 (Xtreme's threads 0x189D60 and 0x18A180, Dead or Alive 3's 0x16A570
// and 0x16A5E0) that run the library's decoders and streams each vblank, partly without the lock, and the main thread (0)
// stops a stream without it (Xtreme's ADXT stop 0x1884E0, stream stop 0x18AF60 and release 0x18B5B0, ring reset 0x1893D0).
// On the console the main thread cannot run in the middle of a server's pass. On the host Windows' boosts lifted it over
// the servers: it stopped a stream in such a pass, the ring's check failed and the library stopped in its error callback
// (Xtreme 0x1896DB, then jmp $ at 0x189310; run/cri_hunt2 fix_r7, run/cri_hunt3 r6). What keeps the order now is not here:
// the threads' host levels (host_priority, kernel/k_thread.cpp) and the port's own locks (lend_priority, xthread.h). With
// them the main thread ran in 8 of some 173000 passes of the servers (16 runs of 95 s, 1.2 ms at most), without the levels in
// 7 to 20 of 5200 of each server in one run, up to 8.9 ms (run/idle_probe/pass_*).
// The later library of Ninja Gaiden Black, Ninja Gaiden 2004 and Dead or Alive 1 and 2 (ADXT 9.03 to 9.50) holds a critical
// section round the server's whole pass (Black 0x333015 / 0x33301F), and the ring's reset takes the same lock itself (Black
// 0x330030, 2004 0x30CDA0, Dead or Alive 1 0x109410, 2 0x2FBC20).
//
// The library's idle thread (DOAX 0x189DD0, Xbox priority -2) decodes movies. To stop one, the main thread asks for one
// more pass (0x189CB0): flag = 1, then "idle to 16; resume it; until the flag is 0". The idle thread makes the pass,
// clears the flag and goes back to -2. On the console the main thread cannot read the flag between the raise and the
// clearing: the idle thread, at 16, has the CPU. Here the idle thread can wait in the host in the middle of the pass, the
// main thread reads the flag still 1, and its next "idle to 16" comes after the idle thread is done. Then the idle
// thread loops at 16 with the flag 0: its pass says "more to do" (the stopped movie is skipped) until the main thread
// goes on, which gets no CPU (run/prio_ab/r6 doax_on_r1: the game stood still at a movie's end; with that raise forced,
// run/idle_probe: about 2.4 s each time until Windows helps the starved thread, for good while --perf-at records). So before each
// pass the idle thread lowers itself if nobody waits for it (flag 0) and it is above its own priority. A new request never
// looks like that: the flag is set (DOAX 0x189CB1) before the first raise (0x189CCD). project/tools/cri_idle_scan.py counts
// the loop in each XBE given.
// --cri-idle-as-game: as before.
//
// From the DOA port (doa-v1.1.0-final kernel/cri_lock.cpp); the two functions' addresses are the build's
// (BuildProfile::cri_lock).
#include "kernel/cri_lock.h"

#include "build_profile.h"
#include "common.h"
#include "kernel/kexports.h"
#include "kernel/nt.h"
#include "kernel/pass.h"
#include "xthread.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <initializer_list>
#include <mutex>
#include <utility>

namespace {

XKEVENT g_left = {{XOBJ_EVENT_SYNCHRONIZATION}}; // the pass scheduler's way to wait for it
std::mutex g_m;
std::condition_variable g_free;
std::atomic<DWORD> g_owner; // set and cleared under g_m
int g_depth;                 // only the owner touches it
int g_priority;              // the owner's, before it entered
thread_local int t_passed;   // entered without owning it (below)

// The lock is free now, or `me` has waited a second for it. With the pass scheduler only the thread that holds the pass comes
// here, and only one that waits in the middle of it leaves it taken
bool take_lock(DWORD me)
{
    if (pass::on()) {
        LARGE_INTEGER second;
        second.QuadPart = -10000000;
        while (g_owner)
            if (pass::wait_object(&g_left, false, &second) == XSTATUS_TIMEOUT) return false;
        g_owner = me;
        return true;
    }
    std::unique_lock<std::mutex> lk(g_m);
    if (!g_free.wait_for(lk, std::chrono::seconds(1), [] { return !g_owner; })) return false;
    g_owner = me;
    return true;
}

// As the library's own: first above every other thread, then the lock. The other way round a thread of the lowest priority
// could have the lock and not yet the priority, lose the CPU to the main thread, and leave the sound servers waiting here
// in the middle of their passes while the main thread ran (run/idle_probe/pass_doa3_strictw: 9 such passes of 5270).
void __cdecl cri_lock(void *)
{
    const DWORD me = GetCurrentThreadId();
    if (g_owner == me) { // only this thread makes it so, or ends it
        g_depth++;
        return;
    }
    if (t_passed) {
        t_passed++;
        return;
    }
    XThread *t = xthread_current();
    const int was = t->base_priority;
    xk::KeSetBasePriorityThread(xthread_kthread(t), 16);
    if (take_lock(me)) {
        g_depth = 1;
        g_priority = was;
        return;
    }
    // The original lets a thread in whenever it runs at all. One the holder waits for would hang here, so it passes too
    t_passed = 1;
    KNOTE_ONCE("CRI lock: held for a second by thread %lu, thread %lu goes on without it", g_owner.load(), me);
    xk::KeSetBasePriorityThread(xthread_kthread(t), was);
}

void __cdecl cri_unlock(void *)
{
    if (g_owner != GetCurrentThreadId()) {
        if (t_passed) t_passed--;
        else KNOTE_ONCE("CRI lock: left by thread %lu, which does not hold it", GetCurrentThreadId());
        return;
    }
    if (--g_depth) return;
    const int priority = g_priority;
    {
        std::lock_guard<std::mutex> lk(g_m);
        g_owner = 0;
    }
    if (pass::on()) pass::set_event(&g_left, 0);
    else g_free.notify_one();
    xk::KeSetBasePriorityThread(xthread_kthread(xthread_current()), priority);
    // --cri-unlock-stall-test: what a thread does right after it left the lock may then come after a sound server's pass.
    // On the console the main thread can lose the CPU there too (a server woken by the vblank), but a read it started is
    // not done for milliseconds (docs/50). With the pass scheduler the stall gives up the pass (a host Sleep keeps it, and
    // no other game thread would run meanwhile: the window stayed shut, 2026-12-22, 7 runs of 2048 stalls)
    static const uint32_t started = GetTickCount();
    if (g_cfg.cri_unlock_stall && priority <= 0 && GetTickCount() - started >= (uint32_t)g_cfg.cri_unlock_stall_from * 1000) {
        static std::atomic<uint32_t> last{0}, count{0};
        uint32_t was = last, now = GetTickCount();
        if (now - was >= (uint32_t)g_cfg.cri_unlock_stall && last.compare_exchange_strong(was, now)) {
            pass::HostWait away(0); // (nothing without the scheduler)
            Sleep(g_cfg.cri_unlock_stall_ms);
            if (const uint32_t n = ++count; n <= 20 || !(n & (n - 1))) logf("[k] note: CRI unlock stall test: stall %u", n);
        }
    }
}

const volatile uint32_t *g_idle_flag;   // 1: a thread waits for a pass
const volatile int32_t *g_idle_priority; // the thread's own
int(__cdecl *g_idle_pass)();

// --cri-idle-late-test (tests): the main thread's raise comes late once, as it did on the host (above): "idle to 16; resume
// it" after the idle thread was done. Forced in the idle thread itself: once it has served a request (the flag cleared),
// its own lowering (DOAX 0x189E1C) and its own suspend (0x189E3D) are skipped once, so it goes on at 16 with the flag 0
XThread *g_idle_thread;
bool g_late_done, g_late_skip_suspend;
int __cdecl idle_pass()
{
    XThread *t = xthread_current();
    const int own = *g_idle_priority;
    g_idle_thread = t;
    if (g_cfg.pass_trace && pass::on() && *g_idle_flag) { // --pass-trace: did a pass asked for lose the CPU in its middle?
        // Both ways back count: a wait's (the hand-offs) and a stop's in the game's code (the rules' ready time: thawed,
        // not handed off)
        const auto given = [t] {
            return (int64_t)t->pass_handoffs[0] + t->pass_handoffs[1] + t->pass_handoffs[2] + t->pass.ready_time;
        };
        const int64_t before = given();
        const int more = g_idle_pass();
        static uint32_t asked, lost;
        asked++;
        if (given() != before) lost++;
        if (given() != before || asked % 100 == 1)
            logf("[pass] CRI idle thread: %u passes asked for, %u lost the CPU in the middle%s", asked, lost,
                 given() != before ? " (this one)" : "");
        return more;
    }
    if (g_cfg.cri_idle_lowered && !*g_idle_flag && t->base_priority > own) {
        KNOTE_ONCE("CRI idle thread: raised to %d after it was done, back to %d", t->base_priority, own);
        xk::KeSetBasePriorityThread(xthread_kthread(t), own);
    }
    return g_idle_pass();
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

void patch_rel32(uint32_t at, uint8_t op, void *to) // a jmp (E9) or a call (E8)
{
    uint8_t *p = (uint8_t *)(uintptr_t)at;
    DWORD old;
    VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old);
    p[0] = op;
    *(int32_t *)(p + 1) = (int32_t)((uintptr_t)to - (uintptr_t)(p + 5));
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
}

void jump_to(uint32_t at, void *to) { patch_rel32(at, 0xE9, to); }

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
    for (const auto &h : hooks) jump_to(h.at, h.to);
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

// The idle thread's loop, found by its bytes: the same in every CRI build of the games (Ninja Gaiden Black and 2004, Dead
// or Alive 1 to 3, Xtreme), in two compilers' registers: "call pass; test eax, eax; je +8; cmp [flag], r; jne; cmp [flag],
// r; jne", then, in either order, "mov [flag], 0" and "mov ecx, [its priority]; mov edx, [its handle]; push ecx; push edx"
void install_cri_idle(uint32_t text, uint32_t size)
{
    if ((!g_cfg.cri_idle_lowered && !g_cfg.cri_idle_late_test) || size < 128) return;
    const uint8_t *const code = (const uint8_t *)(uintptr_t)text, *const end = code + size - 64;
    const uint8_t *found = nullptr;
    int hits = 0;
    for (const uint8_t *p = code; p < end; p++) {
        if (p[0] != 0xE8 || p[5] != 0x85 || p[6] != 0xC0 || p[7] != 0x74 || p[8] != 0x08 || p[9] != 0x39 || p[15] != 0x75 ||
            memcmp(p + 17, p + 9, 6) || p[23] != 0x75) // 3D / 35: edi, esi
            continue;
        uint8_t clear[10] = {0xC7, 0x05};
        memcpy(clear + 2, p + 11, 4);
        const uint8_t *q = p + 25;
        const bool first = !memcmp(q, clear, 10);
        if (first) q += 10;
        if (q[0] != 0x8B || q[1] != 0x0D || q[6] != 0x8B || q[7] != 0x15 || q[12] != 0x51 || q[13] != 0x52) continue;
        if (!first && memcmp(q + 14, clear, 10)) continue;
        const uint8_t *pass = p + 5 + *(const int32_t *)(p + 1);
        if (pass < code || pass >= end || pass[0] != 0x6A || pass[2] != 0xE8) continue; // "push its lane; call exec"
        hits++;
        found = p;
        g_idle_pass = (int(__cdecl *)())pass;
        g_idle_flag = *(const volatile uint32_t *const *)(p + 11);
        g_idle_priority = *(const volatile int32_t *const *)(q + 2);
    }
    if (hits != 1) {
        logf(hits ? "kernel: the CRI idle thread's loop found %d times: left alone" : "kernel: no CRI idle thread's loop in this program", hits);
        return;
    }
    patch_rel32((uint32_t)(uintptr_t)found, 0xE8, (void *)&idle_pass);
    logf(g_cfg.cri_idle_lowered ? "kernel: the CRI idle thread (its pass called at 0x%08x) gives back a priority given too late"
                                : "kernel: the CRI idle thread's pass (called at 0x%08x) hooked for --cri-idle-late-test only",
         (uint32_t)(uintptr_t)found);
}

bool cri_idle_late_test(bool suspend, int priority)
{
    if (!g_cfg.cri_idle_late_test) return false;
    XThread *const me = xthread_current_or_null();
    if (!me || me != g_idle_thread) return false;
    if (suspend) return std::exchange(g_late_skip_suspend, false);
    if (g_late_done || priority != *g_idle_priority || me->base_priority != 16 || *g_idle_flag) return false;
    g_late_done = g_late_skip_suspend = true;
    logf("TEST: the CRI idle thread stays at 16 and goes on after it was done, the flag 0 (--cri-idle-late-test)");
    return true;
}
