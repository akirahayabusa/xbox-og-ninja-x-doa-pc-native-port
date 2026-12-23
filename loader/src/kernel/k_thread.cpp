// Threads. Every Xbox thread is a real Windows thread with an XThread context bound to it.
#include "kernel/cri_lock.h"
#include "kernel/kexports.h"
#include "kernel/nt.h"
#include "kernel/pass.h"
#include "build_profile.h"
#include "game_cpu.h"
#include "image.h"
#include "xbe.h"
#include "xthread.h"

#include <optional>
#include <algorithm>
#include <avrt.h>
#include <intrin.h>
#include <mutex>
#include <vector>

namespace {

constexpr uint32_t MIN_HOST_STACK = 1u << 20; // Xbox stacks are small; host code called from them needs more

// ---- A new thread starts once its creator waits --------------------------------------------------------------------
// On the console a new thread of the same priority never takes the CPU from its creator: the kernel's KiReadyThread
// (5838 kernel 0x8001BF58, PsCreateSystemThreadEx's call 0x8001925C) preempts only for a strictly higher priority and
// otherwise puts the thread at the back of its priority's ready list, so the creator goes on until it waits (or its time
// is up). Games count on it: Tenchu 3's base class 0x2FF220 starts its thread (0x2FF300, which calls the object's
// [vtable + 4] at once) before the derived constructor has set its vtable (a player's 1.1.0 log: _purecall, int3 at
// 0x306926; project/docs/03). On Windows the creator can lose the CPU right there (its longer foreground time slice
// ending, another thread's boost), and the new thread then ran first; nor does a lower priority keep it back (tried:
// one at THREAD_PRIORITY_IDLE on the same CPU still ran while its creator was ready, run/t3_cf_diag).
// So a new game thread stays suspended until its creator next waits in a kernel call (kthread_creator_waits), or ends;
// if the creator has not waited after kHoldFallbackMs (one that spins until the thread runs: on the console its time
// would be up) it is let go anyway. --no-creator-first: let go at once, as before.
constexpr DWORD kHoldFallbackMs = 20;
std::mutex g_hold_mu;
std::vector<XThread *> g_held; // the threads kept back, under g_hold_mu

// Every thread let go is logged with how long it was kept back (project/docs/03: the reviews' count of the delays)
void let_go_locked(XThread *t, const char *why)
{
    if (t->held_by) InterlockedDecrement(&t->held_by->held);
    t->held_by = nullptr;
    g_held.erase(std::remove(g_held.begin(), g_held.end(), t), g_held.end());
    ResumeThread(t->host_handle);
    LARGE_INTEGER now, f;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&f);
    logf("[k] thread '%s' let go after %.3f ms: %s", t->name, (now.QuadPart - t->held_since.QuadPart) * 1000.0 / f.QuadPart, why);
}

void CALLBACK hold_fallback(void *param, BOOLEAN)
{
    XThread *t = (XThread *)param;
    HANDLE timer;
    {
        std::lock_guard<std::mutex> lk(g_hold_mu);
        if (t->held_by) let_go_locked(t, "its creator had not waited after 20 ms");
        timer = t->hold_timer;
        t->hold_timer = nullptr;
    }
    if (timer) DeleteTimerQueueTimer(nullptr, timer, nullptr); // from its own callback: does not wait for it
}

// The new thread t (created suspended) is kept back for its creator, the current thread; false: not kept (let it go)
bool hold_for_creator(XThread *t)
{
    XThread *c = xthread_current_or_null();
    if (!g_cfg.creator_first || !t || !c) return false;
    std::lock_guard<std::mutex> lk(g_hold_mu);
    if (!CreateTimerQueueTimer(&t->hold_timer, nullptr, hold_fallback, t, kHoldFallbackMs, 0, WT_EXECUTEONLYONCE)) {
        t->hold_timer = nullptr;
        return false;
    }
    t->held_by = c;
    QueryPerformanceCounter(&t->held_since);
    InterlockedIncrement(&c->held);
    g_held.push_back(t);
    return true;
}

// ---- Windows' part of a thread's life: its start and its end ----------------------------------------------------------
// Windows starts and ends a thread under locks of its own (the loader's, for every DLL's thread attach and detach), which the
// console does not have. At the game's priorities a thread below 0 could lose the CPU to the busy main thread while it held
// one, and a thread above 0 the main thread was waiting for could not start: Ninja Gaiden 2004 stood still for 2.8 and 19 s
// at its start (run/guard_long/strict/ng04, blk_strict_1/ng04; in 2000 forced rounds up to 23 s at the levels of 1.2.1 too,
// run/idle_probe/start_*: the thread at -2 had the loader's lock). Windows' help for a starved thread came after up to 22 s.
// So a thread is at the top until just before the game's first instruction and from just after its last one; the priority
// the game gives it meanwhile is kept and counts from there (host_level). --thread-start-own-level: as before.
void host_part(XThread *t, bool begins)
{
    if (!g_cfg.thread_start_raised || !g_game_cpu) return;
    t->in_host = begins;
    restore_host_priority(t);
    // Into the game: behind the ready threads of its level, its creator for one, as if it had only been made ready now. One
    // above 0 goes on at once, as on the console (Sleep(0) can let a lower one run); so do the loader's own.
    if (!begins && in_xbe_image(t->start_routine) && t->base_priority <= 0 && !pass::on()) Sleep(0);
}

DWORD WINAPI xbox_thread_main(void *param)
{
    XThread *t = (XThread *)param;
    xthread_bind(t);
    logf("thread '%s' start: routine 0x%08x context 0x%08x system 0x%08x tls %u", t->name, t->start_routine, t->start_context,
         t->system_routine, t->tls_size); // (the log has a lock too: still at the top)
    if (pass::on()) pass::wait_first(t);
    host_part(t, false);
    if (t->system_routine)
        ((XPKSYSTEM_ROUTINE)(uintptr_t)t->system_routine)((XPKSTART_ROUTINE)(uintptr_t)t->start_routine,
                                                          (void *)(uintptr_t)t->start_context);
    else if (t->cdecl_entry) // boot thread: the XBE entry point is cdecl with no arguments
        ((void(__cdecl *)())(uintptr_t)t->start_routine)();
    else
        ((XPKSTART_ROUTINE)(uintptr_t)t->start_routine)((void *)(uintptr_t)t->start_context);
    host_part(t, true);
    if (pass::on()) { // ended for the others before one of them runs
        xthread_mark_terminated(t, 0);
        pass::ended(t);
    }
    logf("thread '%s' returned", t->name);
    KernelWait waits;
    xthread_mark_terminated(t, 0);
    return 0;
}

} // namespace

// The console runs the highest of the game's threads and no other, and the CRI library of Dead or Alive 3 and Xtreme relies
// on that: its lock is a priority and its sound servers' passes are partly without one (kernel/cri_lock.cpp). Windows adds
// boosts of its own (a satisfied wait, the foreground program) that lift a thread over one the game set above it: Xtreme's
// main thread, at 0, ran in the middle of a server's pass, at 1. Boosts cannot be turned off for the main thread, which would
// lose the CPU to other programs (Ninja Gaiden 2004 on the Iris Xe: 2.21 -> 2.94 ms a frame, run/boost_ab). So they cannot
// matter instead: what these games put above 0 gets Windows' one level no boost reaches. Levels above 0 are then equal among
// themselves: none interrupts another, they take turns. (The library's thread at 2 never runs: the port's lock replaces it.
// The servers began 24 of some 86000 passes while the idle thread was at 16: each time that one was still in the middle of
// raising itself, without the lock, as if they had woken just before; run/idle_probe/pass_*_strict_g*.) What the console
// does in an interrupt is above them all (enter_interrupt_level). The other games' library has real locks there and no strict
// order here: read in their code, not measured (project/docs/47). --loose-thread-order: nowhere.
bool strict_thread_order() // (xthread.h)
{
    return g_cfg.strict_order && g_game_cpu && g_cfg.profile && g_cfg.profile->cri_lock && !pass::on(); // there: by its rules
}

int host_priority(int32_t xbox_increment) // (xthread.h)
{
    if (xbox_increment > 0 && strict_thread_order()) return THREAD_PRIORITY_TIME_CRITICAL;
    if (xbox_increment >= 15) return THREAD_PRIORITY_TIME_CRITICAL;
    if (xbox_increment <= -15) return THREAD_PRIORITY_IDLE;
    if (xbox_increment > 2) return THREAD_PRIORITY_HIGHEST;
    if (xbox_increment < -2) return THREAD_PRIORITY_LOWEST;
    return xbox_increment; // -2..2 map 1:1 (THREAD_PRIORITY_LOWEST..HIGHEST)
}

// On the console the vertical blank and the DPCs interrupt whatever thread runs. With the strict order the threads above 0
// are at the level these had, and they would wait for the running one's time slice to end: with the order in every game
// Black's thread at 2 opened its archives for 36 ms at the start, and the tick came 15-28 ms late in 20 starts of 20
// (run/idle_probe/boot_strict_*). The levels over it are Windows' multimedia scheduler's, the ones audio threads use; no
// administrator needed. Where it cannot be had: equal, as said. On Wine the call succeeds and does nothing (a stub, its
// dlls/avrt/main.c), so there they stay equal too, and nothing logs it.
void enter_interrupt_level() // (xthread.h)
{
    xthread_current()->base_priority = 15;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    if (!strict_thread_order() && !pass::on()) return; // only a game thread at 16 is at this level, as before
    DWORD task = 0; // (the registration lasts as long as the thread)
    if (!AvSetMmThreadCharacteristicsW(L"Pro Audio", &task))
        logf("[k] thread '%s': no multimedia scheduling (error %lu); a game thread above 0 can hold it up",
             xthread_current()->name, GetLastError());
}

// The registration raises a thread at once: from 15 to 24, measured on Windows 11 26300 (docs/49 §12.15)
bool interrupt_level_above() // (xthread.h)
{
    const auto look = [](void *) -> DWORD {
        DWORD task = 0;
        HANDLE mm = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
        const int priority = game_cpu::thread_priority(GetCurrentThread());
        if (mm) AvRevertMmThreadCharacteristics(mm);
        return priority > 15; // THREAD_PRIORITY_TIME_CRITICAL in every class but the real-time one
    };
    DWORD above = 0;
    if (HANDLE h = CreateThread(nullptr, 0, look, nullptr, 0, nullptr)) { // on one of its own: this one keeps its level
        if (WaitForSingleObject(h, 2000) == WAIT_OBJECT_0) GetExitCodeThread(h, &above);
        else logf("[k] the multimedia scheduler did not answer in 2 s: taken as absent");
        CloseHandle(h);
    }
    return above != 0;
}

// The port's threads that stand in for a device's interrupt (the network controller, USB, the display registers, the
// communicator): as before they run on the game's CPU at a level of their own. Under the scheduler the one with the pass is
// above every game thread there and spins as long as its code does, so these would wait for it: they are off the game's
// CPU for their own work, which waits in each turn of its loop (a timer, a socket's event, a sleep), and come onto it,
// above the game's threads, for each call of the game's routine (DeviceInterrupt). --pass-game-levels: as before.
void device_interrupt_thread() // (xthread.h)
{
    if (!pass::moves()) return;
    xthread_current()->device_interrupts = true;
    game_cpu::step_aside(pass::g_aside_mask);
    enter_interrupt_level();
}

// The level a thread should have now: the top while it starts or ends (host_part) and while a thread at the top waits for a
// lock it holds (lend_priority), else the game's; under the scheduler by where it is (pass::level)
static int host_level(const XThread *t)
{
    return t->in_host || t->lent.load() ? THREAD_PRIORITY_TIME_CRITICAL : pass::level(t, host_priority(t->base_priority));
}

void restore_host_priority(XThread *t) // (xthread.h)
{
    // What the level depends on is always written before this is called. So if it changes meanwhile, whoever puts a level last
    // sees that here and puts it right. (An XThread and its host_handle are never freed.)
    int level;
    do {
        level = host_level(t);
        SetThreadPriority(t->host_handle, level);
    } while (level != host_level(t));
}

void lend_priority(XThread *holder, Lent lock) // (xthread.h)
{
    // Only between threads of the game's CPU: one beside it (the mixer) keeps none of them off it, and what it lends could
    // reach a holder that has left the lock and runs on
    if (!holder || holder->off_game_cpu || !holder->host_handle || !strict_thread_order()) return;
    const XThread *me = xthread_current_or_null();
    if (!me || me->off_game_cpu || host_priority(me->base_priority) != THREAD_PRIORITY_TIME_CRITICAL ||
        host_priority(holder->base_priority) == THREAD_PRIORITY_TIME_CRITICAL)
        return;
    holder->lent.fetch_or(lock);
    restore_host_priority(holder);
}

void give_back_priority(XThread *holder, Lent lock)
{
    if (!holder || !(holder->lent.load(std::memory_order_relaxed) & lock)) return;
    if (holder->lent.fetch_and((uint8_t)~lock) == lock) restore_host_priority(holder); // and nobody waits for its other one
}
namespace {

std::atomic<int> g_thread_counter;

// A TLS block for one of the loader's own threads that calls the game's code (the sound mixer's stream and buffer
// callbacks, DPC routines, vblank and swap callbacks). On the console those run as DPCs on whichever thread they
// interrupt, so the game's TLS (fs:[4], NtTib.StackBase) is a game thread's; Tenchu 3's stream callback reads and writes
// it (SetLastError at 0x305A0B through ReadFile in its WMA player; run/t3_jp7: a read of 0xFFFFFF6C on 'dsound').
// Laid out as XAPI's thread startup lays a game thread's out (0x305E0C in Tenchu 3 Japan): a pointer to the block's
// own +4 first, the image's TLS data after it, then the zero fill; the size XAPI's threads get, which its start-up
// works out once (0x3072A8 there): the data and the zero fill rounded up to 16, plus 4 (Tenchu 3 0x94, Ninja Gaiden
// Black 0xB4, Dead or Alive 3 0x24, as their PsCreateSystemThreadEx calls show); _tls_index is that size / -4, so the
// array (fs:[4], the block's end) must be exactly that far past the block's start.
// --no-callback-tls: none, as before.
uint32_t callback_tls_size()
{
    const Xbe *x = image_xbe();
    if (!g_cfg.callback_tls || !x || !x->has_tls) return 0;
    return ((x->tls.data_end - x->tls.data_start + x->tls.zero_fill + 15) & ~15u) + 4;
}

void fill_callback_tls(XThread *t)
{
    uint8_t *p = t->tls_data;
    *(uint32_t *)p = (uint32_t)(uintptr_t)(p + 4);
    const XbeTls &tls = image_xbe()->tls;
    if (uint32_t n = tls.data_end - tls.data_start)
        memcpy(p + 4, (const void *)(uintptr_t)tls.data_start, n); // the mapped image's own copy, as XAPI reads it
}

} // namespace

void kthread_creator_waits()
{
    XThread *c = xthread_current_or_null();
    if (!c || !c->held) return;
    std::lock_guard<std::mutex> lk(g_hold_mu);
    // (from the end: let_go_locked takes the thread out of g_held)
    for (size_t i = g_held.size(); i-- > 0;)
        if (i < g_held.size() && g_held[i]->held_by == c) let_go_locked(g_held[i], "its creator waited (or ended)");
}

void kthread_waits()
{
    kthread_creator_waits();
    kfile_thread_waits();
}

// A thread made suspended goes on. With the pass scheduler a game thread's own start (Windows' part, xbox_thread_main) is
// done at once and it stops before the game's first instruction, until the rules let it run; suspended: until it is resumed.
static void kthread_start(XThread *t, bool suspended)
{
    if (pass::on() && in_xbe_image(t->start_routine)) pass::created(t, suspended);
    else if (!suspended) ResumeThread(t->host_handle);
}

NTSTATUS kthread_create(HANDLE *out_handle, DWORD *out_tid, uint32_t stack_size, uint32_t tls_size, uint32_t start_routine,
                        uint32_t start_context, uint32_t system_routine, bool suspended, const char *name, bool cdecl_entry)
{
    const bool host_code = !in_xbe_image(start_routine); // one of the loader's threads
    if (host_code && !tls_size) tls_size = callback_tls_size();
    XThread *t = xthread_create_context(tls_size);
    if (host_code && t->tls_data) fill_callback_tls(t);
    t->cdecl_entry = cdecl_entry;
    t->start_routine = start_routine;
    t->start_context = start_context;
    t->system_routine = system_routine;
    if (name)
        snprintf(t->name, sizeof t->name, "%s", name);
    else
        snprintf(t->name, sizeof t->name, "xbox-%d", ++g_thread_counter);
    DWORD tid = 0;
    SIZE_T stack = stack_size < MIN_HOST_STACK ? MIN_HOST_STACK : stack_size;
    HANDLE h = CreateThread(nullptr, stack, xbox_thread_main, t, CREATE_SUSPENDED | STACK_SIZE_PARAM_IS_A_RESERVATION, &tid);
    if (!h) {
        logf("[k] CreateThread for '%s' (stack 0x%lx) failed: error %lu", t->name, (unsigned long)stack, GetLastError());
        return XSTATUS_NO_MEMORY;
    }
    t->host_handle = h;
    t->host_tid = tid;
    host_part(t, true); // until xbox_thread_main
    // On the game's CPU from its first instruction (xthread_bind sets the same mask once it runs): never beside its
    // creator on another core, as on the single-CPU console (--thread-resume-first: as before, set by the thread itself)
    // Under the scheduler Windows' part of its start is beside the game's CPU: the game's first instruction comes after
    // pass::wait_first, which brings it there (kernel/pass.cpp aside)
    DWORD_PTR m = g_game_cpu ? g_game_cpu : g_game_threads_mask;
    if (in_xbe_image(start_routine) && pass::starts_aside(t)) m = pass::g_aside_mask;
    if (m && !g_cfg.thread_resume_first) SetThreadAffinityMask(h, m);
    xthread_register(t);
    HANDLE dup = nullptr;
    DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (out_handle) *out_handle = dup;
    else CloseHandle(dup);
    if (out_tid) *out_tid = tid;
    if (!suspended) kthread_start(t, false);
    return XSTATUS_SUCCESS;
}

namespace xk {

NTSTATUS __stdcall PsCreateSystemThreadEx(HANDLE *ThreadHandle, uint32_t ThreadExtensionSize, uint32_t KernelStackSize,
                                          uint32_t TlsDataSize, uint32_t *ThreadId, void *StartRoutine, void *StartContext,
                                          BOOLEAN CreateSuspended, BOOLEAN DebuggerThread, void *SystemRoutine)
{
    // The new thread is let go last, after the log line: on the console the creator goes on running until it waits or
    // its time is up (one CPU, the same priority), and games count on it. Tenchu 3's base class 0x2FF220 starts its
    // thread (0x2FF300, which calls the object's [vtable + 4] at once) before the derived constructor has set its vtable:
    // with the log's file write between the resume and the return the creator could block, the new thread (on the same
    // CPU) ran first and hit the base class's pure virtual function (_purecall 0x312CBC, int3 at 0x306926; 1 start in
    // about 86, run altenter_fs/old1). --thread-resume-first: resumed before the log line, as before (and on any CPU until
    // it sets the game's itself, kthread_create).
    // That was not enough (a player's 1.1.0 log, the same crash): the thread is now also kept suspended until its creator
    // waits (hold_for_creator above).
    const bool resume_first = g_cfg.thread_resume_first;
    DWORD tid = 0;
    NTSTATUS s = kthread_create(ThreadHandle, &tid, KernelStackSize, TlsDataSize, (uint32_t)(uintptr_t)StartRoutine,
                                (uint32_t)(uintptr_t)StartContext, (uint32_t)(uintptr_t)SystemRoutine,
                                CreateSuspended != 0 || !resume_first || pass::on(), nullptr);
    if (ThreadId) *ThreadId = tid;
    if (XThread *t = NT_OK(s) && CreateSuspended ? xthread_by_tid(tid) : nullptr) t->suspended = true;
    logf("[k] PsCreateSystemThreadEx(ext 0x%x, stack 0x%x, tls 0x%x, start %s, ctx %p, suspended %u, system %s) -> 0x%08x tid %lu "
         "handle %p",
         ThreadExtensionSize, KernelStackSize, TlsDataSize, sym_name((uint32_t)(uintptr_t)StartRoutine).c_str(), StartContext,
         CreateSuspended, sym_name((uint32_t)(uintptr_t)SystemRoutine).c_str(), s, tid, ThreadHandle ? *ThreadHandle : nullptr);
    if (pass::on()) {
        if (NT_OK(s)) kthread_start(xthread_by_tid(tid), CreateSuspended != 0);
        return s;
    }
    if (NT_OK(s) && !CreateSuspended && !resume_first) {
        HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_QUERY_LIMITED_INFORMATION, FALSE, tid);
        if (h) {
            if (!hold_for_creator(xthread_from_handle(h))) ResumeThread(h);
            CloseHandle(h);
        } else {
            logf("[k] PsCreateSystemThreadEx: cannot open thread %lu to start it (error %lu)", tid, GetLastError());
        }
    }
    // tests: the creator's time ends once the thread may run (either way), which creator_first must survive
    if (g_cfg.thread_yield_test && NT_OK(s) && !CreateSuspended) Sleep(0);
    return s;
}

void __stdcall PsTerminateSystemThread(NTSTATUS ExitStatus)
{
    XThread *t = xthread_current();
    host_part(t, true);
    logf("[k] PsTerminateSystemThread(0x%08x) thread '%s'", ExitStatus, t->name);
    if (t->holds_dispatch_lock) xthread_lower_irql(0);
    KernelWait waits;
    xthread_mark_terminated(t, ExitStatus);
    if (pass::on()) pass::ended(t);
    ExitThread((DWORD)ExitStatus);
}

int32_t __stdcall KeQueryBasePriorityThread(void *Thread)
{
    KTRACE("%p", Thread);
    XThread *t = xthread_from_kthread(Thread);
    return t ? t->base_priority : 0;
}

// The console's kernel raises a thread for a while when its wait is satisfied, unless the game turned that off for it
// (XAPI SetThreadPriorityBoost). Black, Ninja Gaiden 2004 and Dead or Alive 3 / Xtreme do it for their main thread and
// most others (run/boostlist). On the host the thread keeps Windows' boosts all the same: they lift the game's threads
// over other programs' on the shared CPU, which the console does not have, and without them Ninja Gaiden 2004 took 2.33
// -> 2.92 ms a frame on the Iris Xe, Dead or Alive 3 4.6 -> 5.2 (run/ab_thr split4, doa3x). The order
// the console gives the game's threads is kept by their host levels where a game relies on it (strict_thread_order). The
// call is kept and logged; --honour-boost-off: the host thread gets no boosts either, as on the console.
uint32_t __stdcall KeSetDisableBoostThread(void *Thread, BOOLEAN Disable)
{
    KTRACE("%p, %u", Thread, Disable);
    XThread *t = xthread_from_kthread(Thread);
    if (!t) {
        logf("[k] KeSetDisableBoostThread: unknown thread object %p", Thread);
        return 0;
    }
    const bool old = t->boost_disabled;
    t->boost_disabled = Disable != 0;
    if (pass::on()) pass::set_boost_off(t, t->boost_disabled);
    if (old != t->boost_disabled)
        logf("[k] thread '%s' (base priority %d): priority boosts %s, from %08x", t->name, t->base_priority,
             t->boost_disabled ? "off" : "on", (uint32_t)(uintptr_t)_ReturnAddress());
    if (t->host_handle && g_cfg.honour_boost_off && !pass::moves()) SetThreadPriorityBoost(t->host_handle, t->boost_disabled);
    return old;
}

int32_t __stdcall KeSetBasePriorityThread(void *Thread, int32_t Increment)
{
    KTRACE("%p, %d", Thread, Increment);
    XThread *t = xthread_from_kthread(Thread);
    if (!t) {
        logf("[k] KeSetBasePriorityThread: unknown thread object %p", Thread);
        return 0;
    }
    int32_t old = t->base_priority;
    if (g_cfg.cri_idle_late_test && cri_idle_late_test(false, Increment)) return old;
    // which priorities the game asks for (docs/07 #7): each thread and value once
    // (no lock here or below that a thread of a low priority could hold: the sound servers come here in their passes)
    static std::atomic<int> logged{0};
    const uint64_t bit = 1ull << (std::clamp(Increment, -31, 31) + 31);
    if (!(t->priorities_logged.load(std::memory_order_relaxed) & bit) && !(t->priorities_logged.fetch_or(bit) & bit) && logged++ < 64)
        logf("[k] thread '%s' base priority %d -> %d (host %d), from %08x", t->name, old, Increment, host_priority(Increment),
             (uint32_t)(uintptr_t)_ReturnAddress());
    if (g_cfg.stall_test && t == xthread_current_or_null() && (old > 0 || Increment > 0)) {
        // which change after that time is by chance: else it is always the first after a thread's wake
        static std::atomic<uint32_t> last{0}, count{0};
        static std::atomic<int> skip{0};
        uint32_t was = last, now = GetTickCount();
        if (now - was >= (uint32_t)g_cfg.stall_test && --skip < 0 && last.compare_exchange_strong(was, now)) {
            LARGE_INTEGER chance;
            QueryPerformanceCounter(&chance);
            skip = (int)((uint32_t)chance.QuadPart * 2654435761u >> 28);
            // As a wait of the host's own there, which the console does not have. Not Sleep(3): up to 15.6 ms at the start
            static thread_local HANDLE timer = precise_timer();
            LARGE_INTEGER left;
            left.QuadPart = -30000;
            SetWaitableTimer(timer, &left, 0, nullptr, nullptr, FALSE);
            WaitForSingleObject(timer, INFINITE);
            if (const uint32_t n = ++count; n <= 200 || !(n & (n - 1)))
                logf("[k] note: stall test: stall %u over, thread '%s', priority %d -> %d", n, t->name, old, Increment);
        }
    }
    t->base_priority = Increment;
    if (t->host_handle) restore_host_priority(t);
    if (t->held_by) {
        // a thread kept back given a higher priority than its creator's: on the console it takes the CPU now
        std::lock_guard<std::mutex> lk(g_hold_mu);
        if (t->held_by && Increment > t->held_by->base_priority) let_go_locked(t, "given a priority above its creator's");
    }
    if (pass::on() && !t->pass.foreign) return pass::set_base_priority(t, Increment);
    return old;
}

NTSTATUS __stdcall KeDelayExecutionThread(uint8_t WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Interval)
{
    KTRACE("%u, %u, %lld", WaitMode, Alertable, Interval ? Interval->QuadPart : 0LL);
    KernelWait waits;
    if (g_cfg.pass_trace && Interval && Interval->QuadPart < 0) { // --pass-trace: how much longer than asked a delay took
        LARGE_INTEGER f, a, z;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a);
        const NTSTATUS s = pass::on() ? pass::delay(Alertable != 0, Interval) : host::NtDelayExecution(Alertable, Interval);
        QueryPerformanceCounter(&z);
        if (XThread *t = xthread_current_or_null()) {
            const int64_t over = (z.QuadPart - a.QuadPart) * 10000000 / f.QuadPart + Interval->QuadPart;
            t->delay_over_time += over;
            t->delay_asked += -Interval->QuadPart;
            t->delays++;
        }
        return s;
    }
    if (pass::on()) return pass::delay(Alertable != 0, Interval);
    return host::NtDelayExecution(Alertable, Interval);
}

void __stdcall KeStallExecutionProcessor(uint32_t MicroSeconds)
{
    KTRACE("%u", MicroSeconds);
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    int64_t ticks = (int64_t)MicroSeconds * f.QuadPart / 1000000;
    do {
        YieldProcessor();
        QueryPerformanceCounter(&b);
    } while (b.QuadPart - a.QuadPart < ticks);
}

// The game thread of a handle, where its suspends are counted by the pass scheduler; else null
static XThread *passed_thread(HANDLE h)
{
    XThread *t = pass::on() ? xthread_from_handle(h) : nullptr;
    return t && !t->pass.foreign ? t : nullptr;
}

NTSTATUS __stdcall NtResumeThread(HANDLE ThreadHandle, uint32_t *PreviousSuspendCount)
{
    KTRACE("%p", ThreadHandle);
    XThread *const target = xthread_from_handle(ThreadHandle);
    uint32_t count = 0;
    if (XThread *t = passed_thread(ThreadHandle)) {
        pass::resume(t, &count);
        if (count <= 1) t->suspended = false;
        if (PreviousSuspendCount) *PreviousSuspendCount = count;
        return XSTATUS_SUCCESS;
    }
    ULONG prev = 0;
    NTSTATUS s = host::NtResumeThread(ThreadHandle, &prev);
    if (target && NT_OK(s) && prev <= 1) target->suspended = false;
    if (PreviousSuspendCount) *PreviousSuspendCount = prev;
    return s;
}

// Where a suspended thread may stay: in the program's own code, or asleep in a wait of the kernel calls (they hold no lock).
// Anywhere else it can hold a lock of Windows' or the loader's, the heap's for one, and everybody stops at that.
static bool safe_to_hold(HANDLE thread)
{
    CONTEXT c = {};
    c.ContextFlags = CONTEXT_CONTROL;
    if (!GetThreadContext(thread, &c)) return true;
    const Xbe *x = image_xbe();
    if (x && c.Eip >= x->base && c.Eip < x->base + x->size_of_image) return true;
    static const uint32_t waits[] = {
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtDelayExecution"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtWaitForSingleObject"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtWaitForMultipleObjects"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSuspendThread")};
    for (uint32_t w : waits)
        if (w && c.Eip >= w && c.Eip < w + 16) return true; // the system call's stub
    return false;
}

// CRI's library (Dead or Alive 3) suspends its other threads at any moment. One was caught in the heap as it started: the
// vertical blank thread then waited for the heap's lock and the game for a vertical blank (run/r072_doa3). So a thread found
// in the middle of host code goes on and is tried again. The caller may run at a higher priority on the same processor:
// it sleeps in between.
NTSTATUS __stdcall NtSuspendThread(HANDLE ThreadHandle, uint32_t *PreviousSuspendCount)
{
    KTRACE("%p", ThreadHandle);
    std::optional<ThreadAway> away;
    XThread *const other = [&]() -> XThread * {
        XThread *t = xthread_from_handle(ThreadHandle);
        return t == xthread_current_or_null() ? nullptr : t;
    }();
    if (ThreadHandle == (HANDLE)(LONG_PTR)-2 || GetThreadId(ThreadHandle) == GetCurrentThreadId()) {
        away.emplace();
        kfile_thread_waits(); // suspending itself, it waits: its reads that are done are told (CRI's idle thread, 0x189E3D)
    }
    if (g_cfg.cri_idle_late_test && GetThreadId(ThreadHandle) == GetCurrentThreadId() && cri_idle_late_test(true, 0)) {
        if (PreviousSuspendCount) *PreviousSuspendCount = 0;
        return XSTATUS_SUCCESS;
    }
    if (XThread *t = passed_thread(ThreadHandle)) {
        if (other) other->suspended = true;
        return pass::suspend(t, PreviousSuspendCount);
    }
    ULONG prev = 0;
    NTSTATUS s = host::NtSuspendThread(ThreadHandle, &prev);
    if (NT_OK(s) && prev == 0 && GetThreadId(ThreadHandle) != GetCurrentThreadId()) {
        int tries = 0;
        while (!safe_to_hold(ThreadHandle)) {
            if (++tries > 200) {
                KNOTE_ONCE("NtSuspendThread: the thread stayed in host code for 200 tries, held there");
                break;
            }
            ULONG count = 0;
            host::NtResumeThread(ThreadHandle, &count);
            Sleep(tries < 4 ? 0 : 1);
            s = host::NtSuspendThread(ThreadHandle, &prev);
            if (!NT_OK(s) || prev) break; // ended, or suspended by another meanwhile
        }
        if (tries) KNOTE_ONCE("NtSuspendThread: the thread was in host code, held after %d more tries", tries);
    }
    if (other && NT_OK(s)) other->suspended = true;
    if (PreviousSuspendCount) *PreviousSuspendCount = prev;
    return s;
}

NTSTATUS __stdcall NtYieldExecution()
{
    KTRACE("");
    KernelWait waits; // its threads were behind it in the ready list
    if (pass::on()) return pass::yield();
    return host::NtYieldExecution();
}

NTSTATUS __stdcall ObReferenceObjectByHandle(HANDLE Handle, void *ObjectType, void **ReturnedObject)
{
    KTRACE("%p, %p, %p", Handle, ObjectType, ReturnedObject);
    if (ObjectType == PsThreadObjectType || ObjectType == nullptr) {
        if (XThread *t = xthread_from_handle(Handle)) {
            *ReturnedObject = xthread_kthread(t);
            return XSTATUS_SUCCESS;
        }
        if (ObjectType) {
            logf("[k] ObReferenceObjectByHandle(%p): not a known thread handle", Handle);
            return XSTATUS_INVALID_HANDLE;
        }
    }
    if (ObjectType == ExEventObjectType) {
        if (void *e = ksync_event_object(Handle)) {
            *ReturnedObject = e;
            return XSTATUS_SUCCESS;
        }
    }
    logf("[k] ObReferenceObjectByHandle(%p, type %p): object type not supported yet", Handle, ObjectType);
    *ReturnedObject = nullptr;
    return XSTATUS_OBJECT_TYPE_MISMATCH;
}

void __fastcall ObfDereferenceObject(void *Object) { KTRACE("%p", Object); }

} // namespace xk
