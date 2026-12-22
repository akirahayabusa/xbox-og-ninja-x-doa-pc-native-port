#include "kernel/pass.h"

#include "common.h"
#include "d3d/thunk.h"
#include "game_cpu.h"
#include "image.h"
#include "kernel/kexports.h"
#include "xthread.h"

#include <algorithm>
#include <intrin.h>
#include <tlhelp32.h>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace pass {

bool g_on;
volatile uint8_t g_switch_due;
DWORD_PTR g_aside_mask;
std::atomic<uint32_t> g_moves[kMoves];
static int g_top_level; // Windows' level for the thread on the game's CPU (0: each keeps the game's; start)

namespace {

CRITICAL_SECTION g_lock; // the rules' state; held for moments, never while waiting for anything
PassRules g_rules;
HANDLE g_clock_wake, g_preempt_wake;
int64_t g_clock_due; // when the clock thread looks next (under g_lock); 0: when it is woken
std::atomic<uint32_t> g_late;
int64_t g_standby_since;     // how long threads chosen to take over waited for that (under g_lock)
uint32_t g_standby_ms[5];    // up to 0.1, 0.5, 1, 4 ms, and longer
int64_t g_standby_longest;
PassThread *g_standby_holder; // --pass-trace: the one that ran when it began (under g_lock)
uint32_t g_standbys;          // --pass-trace: how many began (under g_lock)

int64_t now_100ns()
{
    static const int64_t f = [] {
        LARGE_INTEGER v;
        QueryPerformanceFrequency(&v);
        return v.QuadPart;
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / f * 10000000 + t.QuadPart % f * 10000000 / f + 1; // never 0
}

// The running thread's time (under g_lock). The console's clock takes 3 units off its quantum each millisecond
// (0x80031E20); here the time since the last look is taken off at each change, and the clock thread looks when it is over
constexpr int64_t kUnits = 3, kUnitTime = 10000; // 3 units in 10000 x 100 ns
int64_t g_charged;                               // the time is taken off up to here

// --pass-trace: how long the lock was waited for, when it was taken
struct LockWaits {
    uint32_t n[5]; // up to 10 us, 50, 100, 1000, longer
    int64_t time, longest;
} g_lock_waits;

XThread *thread_of(const PassThread *t) { return (XThread *)t->owner; }

// --pass-check: on the game's CPU g_lock is only for the thread that runs there at the top and for the interrupts above it.
// Any other that is held up in it there stops the scheduler with it: the clock and the preempt thread need the lock too
void check_lock_place()
{
    static std::atomic<int> told;
    const XThread *me = xthread_current_or_null();
    if (!g_rules.current || (me && !me->pass.foreign) || GetThreadPriority(GetCurrentThread()) == THREAD_PRIORITY_TIME_CRITICAL) return;
    if ((game_cpu::thread_affinity(GetCurrentThread()) & (uint32_t)g_game_cpu) && told++ < 20)
        logf("[pass] CHECK: thread %lu ('%s') takes the scheduler's lock and may be on the game's CPU", GetCurrentThreadId(),
             me ? me->name : "none of the game's");
}

void lock() // finish() leaves it
{
    if (g_cfg.pass_trace && !TryEnterCriticalSection(&g_lock)) {
        const int64_t from = now_100ns();
        EnterCriticalSection(&g_lock);
        const int64_t took = now_100ns() - from;
        g_lock_waits.n[took <= 100 ? 0 : took <= 500 ? 1 : took <= 1000 ? 2 : took <= 10000 ? 3 : 4]++;
        g_lock_waits.time += took;
        g_lock_waits.longest = std::max(g_lock_waits.longest, took);
    } else if (!g_cfg.pass_trace) {
        EnterCriticalSection(&g_lock);
    }
    if (g_cfg.pass_check && moves()) check_lock_place();
    const int64_t now = now_100ns(), units = (now - g_charged) * kUnits / kUnitTime;
    if (!g_rules.current) {
        g_charged = now;
    } else if (units > 0) {
        g_charged += units * kUnitTime / kUnits;
        g_rules.quantum_used((int)std::min<int64_t>(units, PassRules::kQuantum));
    }
}

bool holds(const XThread *t) { return t && g_rules.current == &t->pass; }

HANDLE go_event(XThread *t)
{
    if (!t->pass_go) {
        t->pass_go = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        t->pass.owner = t;
    }
    return t->pass_go;
}

// When the running thread's time is over; 0: nobody runs
int64_t time_over() { return g_rules.current ? g_charged + (int64_t)g_rules.current->quantum * kUnitTime / kUnits + 1 : 0; }

void tell_clock(int64_t due) // under g_lock
{
    if (!due || (g_clock_due && g_clock_due <= due)) return;
    g_clock_due = due;
    SetEvent(g_clock_wake);
}

// Who had the game's CPU (docs/49 12.9, 12.12): the CPU's idle cycles and each game thread's (on it alone), counted at two
// moments; the rest went to other threads (the port's beside the game, or other programs'). With --pass-trace while a thread
// chosen to take over waited over 4 ms; always in the 2 s line, over its second second (finish). Looked at with g_lock left:
// xthread_all takes the threads' list's lock
struct CpuLook {
    uint64_t tsc = 0, idle = 0;
    int64_t time = 0; // now_100ns
    std::vector<std::pair<XThread *, uint64_t>> threads;
    std::vector<std::pair<DWORD, uint64_t>> host; // this program's other threads that may use the game's CPU (by tid)
};
std::mutex g_look_mu;

// --pass-trace: this program's threads that are not the game's and whose affinity has the game's CPU (the driver's, the
// thread pool's: they take the process's mask), looked for every 250 ms beside the game's CPU
std::mutex g_host_mu;
std::vector<std::pair<DWORD, HANDLE>> g_host_threads; // (under g_host_mu) handles kept open: a tid is not reused meanwhile

void find_host_threads(std::vector<DWORD> &seen) // (seen: looked at already, whatever they were)
{
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap != INVALID_HANDLE_VALUE) {
            THREADENTRY32 te = {sizeof te};
            const DWORD me = GetCurrentProcessId();
            for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
                if (te.th32OwnerProcessID != me || std::find(seen.begin(), seen.end(), te.th32ThreadID) != seen.end()) continue;
                seen.push_back(te.th32ThreadID);
                bool game = false;
                for (XThread *t : xthread_all())
                    if (t->host_tid == te.th32ThreadID) game = !t->off_game_cpu;
                if (game) continue;
                HANDLE h = OpenThread(THREAD_QUERY_INFORMATION | THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
                if (!h) continue;
                if (!(game_cpu::thread_affinity(h) & (uint32_t)g_game_cpu)) {
                    CloseHandle(h);
                    continue;
                }
                std::lock_guard<std::mutex> g(g_host_mu);
                g_host_threads.emplace_back(te.th32ThreadID, h);
            }
            CloseHandle(snap);
        }
    }
}
CpuLook g_look;      // when the wait numbered g_look_n began (under g_look_mu)
uint32_t g_look_n;

CpuLook cpu_look()
{
    CpuLook l;
    ULONG64 idle[64];
    ULONG size = sizeof idle;
    unsigned long cpu;
    if (_BitScanForward(&cpu, (unsigned long)g_game_cpu) && QueryIdleProcessorCycleTime(&size, idle) && cpu < size / sizeof idle[0])
        l.idle = idle[cpu];
    for (XThread *t : xthread_all()) {
        ULONG64 c;
        if (!t->off_game_cpu && t->host_handle && QueryThreadCycleTime(t->host_handle, &c)) l.threads.emplace_back(t, c);
    }
    {
        std::lock_guard<std::mutex> g(g_host_mu);
        for (const auto &h : g_host_threads) {
            ULONG64 c;
            if (QueryThreadCycleTime(h.second, &c)) l.host.emplace_back(h.first, c);
        }
    }
    l.tsc = __rdtsc();
    l.time = now_100ns();
    return l;
}

// Where the game's CPU went from a to b
std::string cpu_text(const CpuLook &a, const CpuLook &b)
{
    const double all = double(b.tsc - a.tsc);
    if (all <= 0) return "?";
    char text[400];
    int at = sprintf_s(text, "idle %.0f%%", (b.idle - a.idle) * 100 / all);
    double game = 0;
    for (const auto &e : b.threads) {
        uint64_t before = 0;
        for (const auto &x : a.threads)
            if (x.first == e.first) before = x.second;
        const double c = double(e.second - before);
        game += c;
        if (c * 100 / all >= 1 && at < (int)sizeof text - 40) at += sprintf_s(text + at, sizeof text - at, ", '%s' %.0f%%", e.first->name, c * 100 / all);
    }
    double host = 0;
    for (const auto &e : b.host) {
        uint64_t before = 0;
        bool was = false;
        for (const auto &x : a.host)
            if (x.first == e.first) before = x.second, was = true;
        if (!was) continue; // found meanwhile: its cycles are not all of this time's
        const double c = double(e.second - before); // (all its cycles: on the game's CPU or beside it)
        host += c;
        if (c * 100 / all >= 1 && at < (int)sizeof text - 60) {
            bool g = false;
            at += sprintf_s(text + at, sizeof text - at, ", %s %lu %.0f%%", game_cpu::thread_name(e.first, &g).c_str(), e.first,
                            c * 100 / all);
        }
    }
    // (their cycles on every CPU: so what is left is at least what was outside this program on the game's CPU)
    const double outside = all - double(b.idle - a.idle) - game - host;
    char out[600];
    if (!g_cfg.pass_trace) // (this program's other threads are looked for only then)
        sprintf_s(out, "%s; not the game's threads %.0f%%", text, std::max(0.0, all - double(b.idle - a.idle) - game) * 100 / all);
    else
        sprintf_s(out, "%s; this program's other threads that may use it %.0f%% (on any CPU), so outside this program at least %.0f%%",
                  text, host * 100 / all, outside > 0 ? outside * 100 / all : 0.0);
    return out;
}

// --pass-trace: the threads at the interrupts' level (enter_interrupt_level). Windows' multimedia scheduler takes one that
// uses too much CPU down to 1-7 for a while, below every game thread: seen here, or not
struct InterruptThread {
    const XThread *thread;
    int lowest;
    uint32_t looks, down; // of them below the game's top level
    uint64_t cpu;         // 100 ns units
};

uint64_t cpu_time(const XThread *t)
{
    FILETIME made, ended;
    ULARGE_INTEGER kernel, user;
    if (!GetThreadTimes(t->host_handle, &made, &ended, (FILETIME *)&kernel, (FILETIME *)&user)) return 0;
    return kernel.QuadPart + user.QuadPart;
}

void look_at_interrupt_threads(std::vector<InterruptThread> &threads)
{
    for (const XThread *t : xthread_all()) {
        if (!t->pass.foreign || t->base_priority != 15 || !t->host_handle) continue;
        auto it = std::find_if(threads.begin(), threads.end(), [&](const InterruptThread &i) { return i.thread == t; });
        if (it == threads.end()) it = threads.insert(it, {t, 99, 0, 0, cpu_time(t)});
        const int now = game_cpu::thread_priority(t->host_handle);
        if (!now) continue;
        it->lowest = std::min(it->lowest, now);
        it->looks++;
        if (now < 15) it->down++;
    }
}

void report_interrupt_threads(std::vector<InterruptThread> &threads)
{
    for (InterruptThread &i : threads) {
        const uint64_t cpu = cpu_time(i.thread);
        logf("[pass] interrupts' thread '%s': %.2f%% of a CPU over 10 s, lowest priority seen %d, below 15 in %u of %u looks",
             i.thread->name, (cpu - i.cpu) / 1e6, i.lowest, i.down, i.looks);
        i = {i.thread, 99, 0, 0, cpu};
    }
}

DWORD WINAPI host_threads_thread(void *) // --pass-trace
{
    game_cpu::leave();
    std::vector<DWORD> seen;
    std::vector<InterruptThread> interrupts;
    uint32_t before[kMoves] = {}, most[kMoves] = {}, sum[kMoves] = {};
    for (uint32_t n = 1;; n++) {
        find_host_threads(seen);
        for (int i = 0; i < 25; i++) {
            look_at_interrupt_threads(interrupts);
            Sleep(10);
        }
        if (n % 4) continue;
        for (int i = 0; i < kMoves; i++) { // in this second
            const uint32_t all = g_moves[i], now = all - std::exchange(before[i], all);
            most[i] = std::max(most[i], now), sum[i] += now;
        }
        if (n % 40) continue;
        logf("[pass] off the game's CPU a second, on average (at most) over 10 s: host waits %u (%u), host work %u (%u), alertable "
             "waits %u (%u), device interrupts %u (%u)", sum[0] / 10, most[0], sum[1] / 10, most[1], sum[2] / 10, most[2], sum[3] / 10, most[3]);
        report_interrupt_threads(interrupts);
        std::fill_n(most, (int)kMoves, 0u);
        std::fill_n(sum, (int)kMoves, 0u);
    }
}

void look_began(uint32_t n)
{
    CpuLook l = cpu_look();
    std::lock_guard<std::mutex> g(g_look_mu);
    if (n > g_look_n) g_look = std::move(l), g_look_n = n;
}

void look_ended(uint32_t n, int64_t waited, const XThread *ready, const XThread *holder)
{
    const CpuLook l = cpu_look();
    std::lock_guard<std::mutex> g(g_look_mu);
    if (n != g_look_n) return; // another began meanwhile: not this one's counts
    logf("[pass] slow: '%s' was ready for %.2f ms beside '%s'; the game's CPU meanwhile: %s", ready->name, waited / 10000.0,
         holder ? holder->name : "?", cpu_text(g_look, l).c_str());
}

thread_local bool t_clock; // --pass-trace: this is the pass's clock
struct {
    int64_t time, longest;
    uint32_t n, over[4];
} g_clock_late;

// Under the scheduler the game's CPU is for the thread that has the pass, which may spin there at the top as long as its code
// does (docs/49 §12.14). A thread without it must never need that CPU to go on: it could neither do the host's work nor
// tell the rules that it is ready again. So a thread steps aside, to the other CPUs, for the host's work (HostWait,
// HostWork, Windows' part of its start and end) and for a wait Windows may end for a completion routine:
// - before it gives up the pass: after that it would need the game's CPU for the call that gets it off;
// - until it has the pass again: it takes g_lock, says that it is ready and waits aside, and comes back before any code
//   of the game's.
// pass_aside counts the nested ones, only the outermost moves. --pass-game-levels: they stay, as before.
void aside(XThread *me, Move why)
{
    if (!moves() || me->pass_aside++) return;
    count_move(why);
    game_cpu::step_aside(g_aside_mask);
}

// On the game's CPU a thread of the game's is at the top, where no other program's normal work and no thread of the port's
// but the interrupts' keeps it from running: the rules chose it. All others of the game's are asleep there, stopped, or
// aside. Beside it, once the pass is given up, it has the level the game gave it, as without the scheduler, so that the
// host's work does not press the port's other threads; but none below the normal one (level), as it may hold a lock of the
// host's there that the one with the pass needs. It is at the top again before it takes g_lock to say that it is ready.
// So whoever has g_lock, or the pass for the game's code, is at the top. Each thread sets its own level, never in g_lock.
void set_low(XThread *me, bool low)
{
    if (!g_top_level || me->pass_low == low) return;
    me->pass_low = low;
    restore_host_priority(me);
}

void back(XThread *me) // it has the pass
{
    if (!me->pass_aside || --me->pass_aside) return;
    game_cpu::come_back();
    check_game_cpu(me, "came back");
}

// The end of every change: leaves g_lock and tells the threads that go on; `wait`: until this one has the pass (alertable: a
// file's completion routine may run meanwhile, apc_entry). One in a plain wait here is asleep on the game's CPU until then,
// but for a look at its state each second (below; the first 8 of 2 s without the pass are logged there too, which takes the
// running thread's time)
void finish(XThread *me, bool wait, bool alertable = false)
{
    // A call that waits in the middle of a HostWork: until it has the pass it is none, or its grant would be left out here
    const bool work = wait && std::exchange(me->pass_host_work, false);
    for (PassThread **g = &g_rules.granted; *g;) // one in a HostWork looks for itself at its end
        if (thread_of(*g)->pass_host_work) *g = (*g)->grant_next;
        else g = &(*g)->grant_next;
    PassThread *granted = g_rules.granted, *const runs = g_rules.current;
    g_rules.granted = nullptr;
    bool thaw = false;
    if (runs) {
        thaw = thread_of(runs)->pass_frozen && std::exchange(thread_of(runs)->pass_frozen, false);
        tell_clock(time_over());
    }
    uint32_t look_began_n = 0, look_ended_n = 0; // --pass-trace
    int64_t waited = 0;
    const XThread *ready = nullptr, *holder = nullptr;
    if (g_switch_due && !g_rules.standby) { // it took over
        waited = now_100ns() - g_standby_since;
        g_standby_ms[waited <= 1000 ? 0 : waited <= 5000 ? 1 : waited <= 10000 ? 2 : waited <= 40000 ? 3 : 4]++;
        if (g_cfg.pass_trace && waited > 10000 && runs) { // `runs` is the one that took over
            look_ended_n = g_standbys;
            ready = thread_of(runs);
            holder = g_standby_holder ? thread_of(g_standby_holder) : nullptr;
        }
        g_standby_longest = std::max(g_standby_longest, waited);
    } else if (!g_switch_due && g_rules.standby) {
        g_standby_since = now_100ns();
        if (g_cfg.pass_trace) g_standby_holder = runs, look_began_n = ++g_standbys;
    }
    g_switch_due = g_rules.standby != nullptr;
    // Whoever it came from: one that has the pass and is not at IRQL 2 did it already, where its call ends (finish_call)
    const bool interrupt = g_switch_due && !(holds(me) && me->irql >= 2); // (there xthread_lower_irql does it)
    LeaveCriticalSection(&g_lock);
    // apc_entry needs a CPU to begin. (Such a wait does last: only the one that runs is let go below, and this one does not)
    const bool away = wait && alertable && !me->pass.foreign && runs != &me->pass;
    if (away) aside(me, kMoveAlertable);
    const auto go = [&](PassThread *t) {
        if (g_cfg.pass_trace) {
            thread_of(t)->pass_given = now_100ns();
            thread_of(t)->pass_given_by = me && !me->pass.foreign ? 1 : t_clock ? 2 : 0;
        }
        SetEvent(thread_of(t)->pass_go);
    };
    bool runs_goes = false;
    while (granted) {
        PassThread *next = granted->grant_next; // read before the thread goes on
        if (granted == (me ? &me->pass : nullptr)) wait = false;
        else if (granted == runs) runs_goes = true;
        else go(granted);
        granted = next;
    }
    if (interrupt) SetEvent(g_preempt_wake);
    // The one that has the pass now last: on this CPU it may take over right here, and the others would wait for it
    if (runs_goes && thaw) ResumeThread(thread_of(runs)->host_handle);
    else if (runs_goes) go(runs);
    if (look_began_n) look_began(look_began_n);
    if (look_ended_n) {
        if (waited > 40000) look_ended(look_ended_n, waited, ready, holder);
        else logf("[pass] slow: '%s' was ready for %.2f ms beside '%s'", ready->name, waited / 10000.0, holder ? holder->name : "?");
    }
    if (!wait) {
        if (work) me->pass_host_work = true;
        return;
    }
    me->pass_owed = true;
    // The 2 s line: did others run in those 2 s (a look without the lock), and where the game's CPU went in the second one
    // (looked at when the first timed out: nothing is done while nothing waits so long)
    uint32_t runs_before = g_rules.runs, seconds = 0;
    CpuLook half;
    DispatchAside aside; // (an interrupt's stand-in at its IRQL, irql.cpp)
    for (;;) {
        const DWORD r = WaitForSingleObjectEx(me->pass_go, 1000, alertable);
        if (r == WAIT_OBJECT_0) {
            me->pass_owed = false;
            if (g_cfg.pass_trace && me->pass_given) { // only it writes these
                const int64_t took = now_100ns() - me->pass_given;
                const int by = me->pass_given_by;
                me->pass_handoff_time[by] += took;
                me->pass_handoff_longest[by] = std::max(me->pass_handoff_longest[by], took);
                me->pass_handoffs[by]++;
            }
        }
        if (!me->pass_owed) { // or apc_entry took it
            if (away) back(me);
            if (work) me->pass_host_work = true;
            return;
        }
        if (r != WAIT_TIMEOUT) continue;
        if (++seconds % 2) {
            if (me->pass.state == PassThread::kReady && g_late < 8) half = cpu_look();
            continue;
        }
        if (me->pass.state == PassThread::kReady && g_late++ < 8) {
            logf("[pass] thread '%s' (priority %d) has been ready for 2 s, %u changes of the running thread meanwhile:", me->name,
                 me->pass.priority, g_rules.runs - runs_before);
            if (half.time) {
                const CpuLook now = cpu_look();
                logf("[pass]   the game's CPU over the last %.2f s: %s", (now.time - half.time) / 1e7, cpu_text(half, now).c_str());
            }
            dump();
        }
        runs_before = g_rules.runs;
        half = CpuLook();
    }
}

// The same for a thread that goes on if it still holds the pass, and hands it over first if another should run
void finish_call(XThread *me)
{
    const bool mine = holds(me);
    if (mine && me->irql < 2) g_rules.dispatch();
    finish(me, mine && !holds(me));
}

// The start of a thread's own call. A switch that is due comes first: on the console the interrupt that made another thread
// ready switched at once, before this call. Done after it, a thread that raises itself would come back in the middle of
// the other's work (Xtreme's sound partitions: main at 15 inside the server's pass, docs/49 12.3)
void enter(XThread *me)
{
    lock();
    while (holds(me) && me->irql < 2 && g_rules.dispatch()) {
        finish(me, true);
        lock();
    }
}

void note_wait_at_irql(const XThread *me)
{
    if (me->irql >= 2) KNOTE_ONCE("[pass] thread '%s' waits at IRQL %u, where the console's kernel stops", me->name, me->irql);
}

// The due time of a wait, 0: none; false: it is over already
bool due_time(const LARGE_INTEGER *timeout, int64_t &due)
{
    due = 0;
    if (!timeout) return true;
    const int64_t t = timeout->QuadPart, left = t < 0 ? -t : t - ktime_now_100ns();
    if (left <= 0) return false;
    due = now_100ns() + left;
    return true;
}

HANDLE make_timer()
{
    HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    return t ? t : CreateWaitableTimerW(nullptr, FALSE, nullptr);
}

void set_timer(HANDLE timer, int64_t left)
{
    LARGE_INTEGER at;
    at.QuadPart = -std::max<int64_t>(1, left);
    SetWaitableTimer(timer, &at, 0, nullptr, nullptr, FALSE);
}

// Ends the waits whose time is over, and the running thread's time: beside the game's CPU, so that no game thread keeps it off
DWORD WINAPI clock_thread(void *)
{
    if (!g_on) return 0; // (start failed)
    t_clock = true;
    game_cpu::leave();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE timer = make_timer();
    const HANDLE both[2] = {g_clock_wake, timer};
    for (;;) {
        lock();
        int64_t due = g_rules.expire(now_100ns());
        if (const int64_t over = time_over()) due = due ? std::min(due, over) : over;
        g_clock_due = due;
        finish(nullptr, false);
        if (due) set_timer(timer, due - now_100ns());
        const DWORD why = WaitForMultipleObjects(due ? 2 : 1, both, FALSE, INFINITE);
        if (g_cfg.pass_trace && why == WAIT_OBJECT_0 + 1) { // --pass-trace: how late Windows woke the clock
            const int64_t late = now_100ns() - due;
            g_clock_late.time += late;
            g_clock_late.longest = std::max(g_clock_late.longest, late);
            g_clock_late.n++;
            g_clock_late.over[late < 1000 ? 0 : late < 5000 ? 1 : late < 10000 ? 2 : 3]++;
        }
    }
}

struct Stops { // since the start, for dump()
    uint32_t done, in_work, in_host, at_irql, late;
    int64_t time, longest; // from the suspend to the proof that it stands, of those done
} g_stops;

// Is the suspended thread in the game's own code, where it can stay as it is? In the port's or Windows' code it may hold a
// lock the others need (the heap's, the log's); at IRQL 2 the console does not switch threads. False too in the middle of
// a system call or an exception, whose start a 32-bit thread's registers do not tell.
bool in_game_code(const XThread *t, CONTEXT &c)
{
    constexpr DWORD kReporting = 0x80000000, kService = 0x10000000, kException = 0x08000000; // winnt.h CONTEXT_*
    c.ContextFlags = CONTEXT_CONTROL | 0x40000000 /* CONTEXT_EXCEPTION_REQUEST */;
    if (!GetThreadContext(t->host_handle, &c)) return false; // (returns only once the thread stands)
    if ((c.ContextFlags & kReporting) && (c.ContextFlags & (kService | kException))) return false;
    return in_xbe_image(c.Eip);
}

uint32_t g_code_from, g_code_to; // this DLL's code
bool in_this_dll(uint32_t a)
{
    if (!g_code_to) {
        MEMORY_BASIC_INFORMATION m;
        VirtualQuery((void *)&in_this_dll, &m, sizeof m); // BaseAddress is only the page asked about: ask for the section
        const uint32_t dll = (uint32_t)(uintptr_t)m.AllocationBase;
        VirtualQuery((void *)(uintptr_t)(dll + 0x1000), &m, sizeof m);
        g_code_from = dll + 0x1000;
        g_code_to = g_code_from + (uint32_t)m.RegionSize;
    }
    return a >= g_code_from && a < g_code_to;
}

// Is this right after a call: E8 rel32, or FF /2 with a register, or an address with no, a byte or a dword displacement
bool after_call(const uint8_t *r)
{
    auto indirect = [&](int n) { return r[-n] == 0xFF && (r[1 - n] & 0x38) == 0x10; };
    if (r[-5] == 0xE8) return in_this_dll((uint32_t)(uintptr_t)r + *(const uint32_t *)(r - 4));
    return indirect(2) || indirect(3) || indirect(4) || indirect(6) || indirect(7);
}

bool after_call_any(const uint8_t *r) { return r[-5] == 0xE8 || after_call(r); }

// --pass-check: a thread stopped in the game's code that a host function called would keep what that one holds. Only
// calls known to hold nothing are allowed (docs/49 Q3); every other return address into this DLL is logged once
void check_stack(const XThread *t, const CONTEXT &c)
{
    static uint32_t seen[32];
    static size_t count;
    if (t->pass_floor <= c.Esp || t->pass_floor - c.Esp > 0x100000) return; // on a fiber's stack
    for (const uint32_t *p = (const uint32_t *)(uintptr_t)(c.Esp & ~3u); (uint32_t)(uintptr_t)p < t->pass_floor; p++) {
        if (!in_this_dll(*p) || !after_call((const uint8_t *)(uintptr_t)*p)) continue;
        if (std::find(seen, seen + count, *p) != seen + count || count == 32) continue;
        seen[count++] = *p;
        logf("[pass] CHECK: thread '%s' stopped at %08x under host code at the dll + 0x%x", t->name, (uint32_t)c.Eip,
             *p - g_code_from + 0x1000);
    }
}

// --pass-check: what keeps a thread that should take over waiting: the call the game made, read off the suspended thread's
// stack into `text` (logged once the thread goes on: it may hold the log's lock)
void describe_call(const XThread *t, const CONTEXT &c, char (&text)[256])
{
    uint32_t game = 0, host[4] = {}, end = t->pass_floor;
    int n = 0;
    if (end <= c.Esp || end - c.Esp >= 0x100000) { // on another stack (a fiber's): to the end of that one
        MEMORY_BASIC_INFORMATION m;
        end = VirtualQuery((void *)(uintptr_t)c.Esp, &m, sizeof m) ? (uint32_t)(uintptr_t)m.BaseAddress + (uint32_t)m.RegionSize : 0;
    }
    if (end > c.Esp)
        for (const uint32_t *p = (const uint32_t *)(uintptr_t)(c.Esp & ~3u); (uint32_t)(uintptr_t)p < end && !game; p++) {
            if (in_xbe_image(*p) && in_xbe_image(*p - 7) && after_call_any((const uint8_t *)(uintptr_t)*p)) game = *p;
            else if (in_this_dll(*p) && in_this_dll(*p - 7) && after_call_any((const uint8_t *)(uintptr_t)*p) && n < 4) host[n++] = *p - g_code_from + 0x1000;
        }
    sprintf_s(text, "thread '%s' at %08x (IRQL %u, stack %08x of %08x), called from the game at %08x through the dll + 0x%x 0x%x 0x%x 0x%x", t->name,
              (uint32_t)c.Eip, t->irql, (uint32_t)c.Esp, t->pass_floor, game, host[0], host[1], host[2], host[3]);
}

// Where the preempt thread is, for dump(): a higher thread ready for 2 s says whether it was asked, and where it stopped
struct {
    const char *volatile at = "not started";
    volatile int64_t since, woken;
    volatile uint32_t wakes, looks;
} g_preempt;

void preempt_at(const char *at)
{
    g_preempt.at = at;
    g_preempt.since = now_100ns();
}

// Interrupts the thread that has the pass when another should run and no call of its own ends soon. It waits for the thread
// to stand (tens of microseconds; milliseconds on a full machine) with no lock held, so nothing else waits for that.
DWORD WINAPI preempt_thread(void *)
{
    if (!g_on) return 0; // (start failed)
    game_cpu::leave();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE timer = make_timer();
    const HANDLE both[2] = {g_preempt_wake, timer};
    int64_t told_since = 0;
    for (;;) {
        preempt_at("waits to be woken");
        WaitForSingleObject(g_preempt_wake, INFINITE);
        g_preempt.woken = now_100ns();
        g_preempt.wakes++;
        preempt_at("woken, no switch due: left");
        while (g_switch_due) {
            preempt_at("waits for the lock");
            lock();
            g_preempt.looks++;
            XThread *t = g_rules.current && g_rules.standby ? thread_of(g_rules.current) : nullptr;
            const uint32_t runs = g_rules.runs;
            const int64_t since = g_standby_since;
            if (t && t->pass_host_work) {
                g_rules.dispatch();
                finish(nullptr, false);
                g_stops.in_work++;
                preempt_at("left: the running one was in the host's work, switched");
                break;
            }
            LeaveCriticalSection(&g_lock); // only a look
            if (!t) {
                preempt_at(g_rules.current ? "left: a switch due but none chosen" : "left: a switch due but none runs");
                break;
            }
            const int64_t from = now_100ns();
            CONTEXT c = {};
            preempt_at("suspends the running one");
            if (SuspendThread(t->host_handle) == (DWORD)-1) {
                preempt_at("left: it could not be suspended");
                break;
            }
            preempt_at("waits for it to stand");
            const bool game = in_game_code(t, c), low = t->irql < 2;
            preempt_at("looked where it stood");
            const int64_t took = now_100ns() - from;
            bool stopped = false;
            if (game && low) { // so it does not hold g_lock
                if (g_cfg.pass_check) check_stack(t, c);
                lock();
                stopped = g_rules.current == &t->pass && g_rules.runs == runs && g_rules.standby;
                if (stopped) {
                    t->pass_frozen = true;
                    stopped = g_rules.dispatch();
                    if (!stopped) t->pass_frozen = false;
                }
                finish(nullptr, false);
            }
            // Logged once the thread goes on, or stands in the game's code: suspended, it may hold the log's lock
            if (g_cfg.pass_trace && stopped)
                logf("[pass] try: '%s' stood after %lld us at %08x (game): stopped", t->name, took / 10, (uint32_t)c.Eip);
            if (stopped) {
                g_stops.done++;
                g_stops.time += took;
                g_stops.longest = std::max(g_stops.longest, took);
                if (took > 10000) g_stops.late++;
                preempt_at("left: stopped it");
                break;
            }
            static uint32_t told;
            char text[256];
            const bool tell = g_cfg.pass_check && since != told_since && from - since > 40000 && told < 40;
            if (tell) describe_call(t, c, text);
            ResumeThread(t->host_handle);
            if (g_cfg.pass_trace)
                logf("[pass] try: '%s' stood after %lld us at %08x (%s)", t->name, took / 10, (uint32_t)c.Eip,
                     !game ? (in_this_dll(c.Eip) ? "this dll" : "elsewhere") : low ? "game" : "game, IRQL 2");
            if (tell) {
                told++, told_since = since;
                logf("[pass] CHECK: %.1f ms already for a higher thread to take over from %s", (from - since) / 10000.0, text);
            }
            if (!game) g_stops.in_host++;
            else if (!low) g_stops.at_irql++;
            set_timer(timer, 5000); // again in half a millisecond, or when something changes
            preempt_at("waits to try again");
            WaitForMultipleObjects(2, both, FALSE, INFINITE);
            preempt_at("tried again: no switch due any more, left");
        }
    }
}

// --pass-check: every millisecond the threads without the pass are looked at: none may be in the game's code, but where it
// was interrupted. A thread that got or lost the pass meanwhile is not judged
DWORD WINAPI check_thread(void *)
{
    game_cpu::leave();
    HANDLE timer = make_timer();
    uint32_t looks = 0, wrong = 0;
    for (;;) {
        set_timer(timer, 10000);
        WaitForSingleObject(timer, INFINITE);
        for (XThread *t : xthread_all()) {
            if (t->pass.foreign || t->pass.state == PassThread::kEnded || t->pass_frozen) continue;
            const uint32_t runs = g_rules.runs;
            if (g_rules.current == &t->pass || SuspendThread(t->host_handle) == (DWORD)-1) continue;
            CONTEXT c = {};
            const bool game = in_game_code(t, c);
            const bool same = g_rules.runs == runs && g_rules.current != &t->pass && !t->pass_frozen;
            ResumeThread(t->host_handle);
            looks++;
            if (game && same && wrong++ < 20)
                logf("[pass] CHECK: thread '%s' (state %d) runs at %08x without the pass", t->name, t->pass.state, (uint32_t)c.Eip);
        }
        if (looks >= 100000) {
            logf("[pass] check: %u looks at threads without the pass, %u in the game's code", looks, wrong);
            looks = wrong = 0;
        }
    }
}

// Into the host's work, in g_lock, which it leaves: whoever should run now does
void go_to_work(XThread *me)
{
    me->pass_host_work = true;
    if (holds(me)) g_rules.dispatch();
    finish(nullptr, false);
    set_low(me, true);
}

struct Apc {
    void(__stdcall *routine)(void *, void *, uint32_t);
    void *context;
};

void __stdcall apc_entry(void *context, void *iosb, uint32_t reserved)
{
    const Apc a = *(Apc *)context;
    delete (Apc *)context;
    XThread *me = xthread_current();
    uint8_t aside_n = 0; // its wait is beside the game's CPU (aside): the routine is the game's code
    bool work = false;   // it is in a HostWork, which needs no pass; the routine does
    if (!me->pass.foreign) {
        set_low(me, false);
        // In a wait of finish() the event is owed even where the rules gave it the pass already: Windows can end the wait
        // for this routine long before the thread has the CPU. Left set, it would end a later wait without the pass
        lock();
        const bool wait = me->pass_owed || !holds(me);
        me->pass_owed = false;
        // In a HostWork it still has the pass (nobody took over, or one is chosen and does at check, below), or it is ready
        // or chosen again and waits for its grant, which finish() leaves out only for one in a HostWork
        work = std::exchange(me->pass_host_work, false);
        if (me->pass.state == PassThread::kWaiting) g_rules.wake(&me->pass, XSTATUS_USER_APC, 0);
        finish(me, wait);
        if ((aside_n = me->pass_aside) != 0) {
            me->pass_aside = 1;
            back(me);
        }
        check(); // a switch that came due while it had the pass and not yet the CPU
    }
    const int32_t status = me->pass.status; // the wait's, which the routine's own waits write too
    a.routine(a.context, iosb, reserved);
    me->pass.status = status;
    if (aside_n) { // back to its wait, which is over (a routine ends it): it keeps the pass, and with it the level
        aside(me, kMoveAlertable);
        me->pass_aside = aside_n;
    }
    if (work) {
        lock();
        go_to_work(me);
    }
}

// The end of a library call's thunk (d3d/thunk.cpp): every register the caller may still use is kept
__declspec(naked) void check_saved()
{
    __asm {
        push eax
        push ecx
        push edx
        push ebp
        mov ebp, esp
        sub esp, 528
        and esp, -16
        fxsave [esp]
        call check_slow
        fxrstor [esp]
        mov esp, ebp
        pop ebp
        pop edx
        pop ecx
        pop eax
        ret
    }
}
void *const g_check_saved = (void *)&check_saved;

} // namespace

bool start()
{
    if (!g_game_cpu) {
        logf("[pass] --pass-scheduler needs the game's threads on one CPU: not with --multicore");
        return false;
    }
    InitializeCriticalSection(&g_lock);
    g_clock_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_preempt_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE h = CreateThread(nullptr, 0, clock_thread, nullptr, CREATE_SUSPENDED, nullptr);
    HANDLE p = CreateThread(nullptr, 0, preempt_thread, nullptr, CREATE_SUSPENDED, nullptr);
    if (!g_clock_wake || !g_preempt_wake || !h || !p) {
        logf("[pass] no threads for its clock (error %lu): the game's threads run as without it", GetLastError());
        for (HANDLE x : {h, p})
            if (x) ResumeThread(x), CloseHandle(x);
        return false;
    }
    if (g_cfg.pass_trace) g_rules.clock = now_100ns;
    if (!g_cfg.pass_game_levels) g_aside_mask = game_cpu::host_mask();
    // Under the interrupts' level, which is over TIME_CRITICAL only with the multimedia scheduler (enter_interrupt_level).
    // Without it (Wine) they are at TIME_CRITICAL, 15, and HIGHEST is below: 10, or 12 "ahead of other programs"
    if (g_aside_mask) {
        game_cpu::keep_others_off();
        g_top_level = interrupt_level_above() ? THREAD_PRIORITY_TIME_CRITICAL : THREAD_PRIORITY_HIGHEST;
    }
    g_charged = now_100ns();
    g_on = true;
    xd3d::thunk_exit_check(&g_switch_due, &g_check_saved);
    ResumeThread(h);
    ResumeThread(p);
    CloseHandle(h);
    CloseHandle(p);
    if (g_cfg.pass_check) CloseHandle(CreateThread(nullptr, 0, check_thread, nullptr, 0, nullptr));
    if (g_cfg.pass_trace) CloseHandle(CreateThread(nullptr, 0, host_threads_thread, nullptr, 0, nullptr));
    logf("[pass] the game's threads run by the console's rules, one at a time (--pass-scheduler), %s",
         !g_top_level ? "at the game's levels"
         : g_top_level == THREAD_PRIORITY_TIME_CRITICAL ? "the one that runs at the top, below the interrupts"
                                                        : "the one that runs at HIGHEST (no level above TIME_CRITICAL here)");
    return true;
}

int level(const XThread *t, int games)
{
    if (!g_top_level || t->pass.foreign) return games;
    return t->pass_low ? std::max(games, THREAD_PRIORITY_NORMAL) : g_top_level; // (set_low)
}

bool starts_aside(XThread *t)
{
    if (!moves()) return false;
    t->pass_aside = 1; // (wait_first brings it back)
    return true;
}

void created(XThread *t, bool suspended)
{
    XThread *me = xthread_current_or_null();
    go_event(t);
    if (g_top_level == THREAD_PRIORITY_HIGHEST) SetThreadPriorityBoost(t->host_handle, TRUE); // else up to the interrupts' level
    enter(me);
    g_rules.create(&t->pass, suspended);
    ResumeThread(t->host_handle); // before the creator can lose the pass to it: Windows' part of its start, then wait_first
    finish_call(me);
}

void wait_first(XThread *t)
{
    if (t->pass.foreign) return;
    t->pass_floor = (uint32_t)(uintptr_t)_AddressOfReturnAddress();
    if (g_top_level) restore_host_priority(t); // (with --thread-start-own-level nothing has yet: host_part)
    lock();
    // it may have been given the pass before it came here: the event says so
    finish(t, true);
    back(t);
}

void ended(XThread *t) // (on t itself)
{
    aside(t, kMoveEnd); // for Windows' part of its end, for good
    lock();
    if (holds(t)) g_rules.end();
    finish(nullptr, false);
}

void check_slow()
{
    XThread *me = xthread_current_or_null();
    if (!g_on || !me || me->irql >= 2 || !holds(me)) return;
    lock();
    finish_call(me);
}

HostWork::HostWork() : me_(nullptr)
{
    if (!g_on) return;
    XThread *me = xthread_current_or_null();
    if (!holds(me) || me->irql >= 2 || me->pass_host_work) return;
    me_ = me;
    aside(me, kMoveWork);
    lock();
    go_to_work(me);
}

HostWork::~HostWork()
{
    if (!me_) return;
    set_low(me_, false);
    lock();
    me_->pass_host_work = false;
    if (holds(me_)) finish_call(me_);
    else finish(me_, true);
    back(me_);
}

HostWait::HostWait(int inc) : increment(inc), me_(nullptr)
{
    if (!g_on) return;
    XThread *me = xthread_current_or_null();
    if (!holds(me) || me->irql >= 2 || me->pass_host_work) return; // (in a HostWork: a part of that)
    me_ = me;
    aside(me, kMoveWait);
    lock();
    g_rules.wait_host();
    finish(nullptr, false);
    set_low(me, true);
}

HostWait::~HostWait()
{
    if (!me_) return;
    set_low(me_, false);
    lock();
    const bool has = holds(me_); // a completion routine may have brought the pass back (apc_entry)
    if (!has) g_rules.wake(&me_->pass, 0, increment);
    if (has) finish_call(me_);
    else finish(me_, true);
    back(me_);
}

NTSTATUS wait_objects(void *const *objects, size_t count, bool all, bool alertable, const LARGE_INTEGER *timeout)
{
    XThread *me = xthread_current();
    if (alertable && SleepEx(0, TRUE) == WAIT_IO_COMPLETION) return XSTATUS_USER_APC;
    int64_t due;
    const bool may_wait = due_time(timeout, due);
    if (may_wait) note_wait_at_irql(me);
    go_event(me);
    enter(me);
    const bool mine = holds(me);
    if (!may_wait) {
        const bool got = g_rules.satisfied(&me->pass, objects, count, all);
        const NTSTATUS status = got ? me->pass.status : XSTATUS_TIMEOUT;
        if (!got && mine) g_rules.wait_done();
        finish_call(me);
        return status;
    }
    if (g_rules.wait_objects(&me->pass, objects, count, all, due)) {
        const NTSTATUS status = me->pass.status;
        finish_call(me);
        return status;
    }
    tell_clock(due);
    finish(me, true, alertable);
    return me->pass.status;
}

void wait_satisfied()
{
    XThread *me = xthread_current_or_null();
    if (!holds(me)) return;
    enter(me);
    if (holds(me)) g_rules.wait_done();
    finish_call(me);
}

NTSTATUS delay(bool alertable, const LARGE_INTEGER *interval)
{
    XThread *me = xthread_current();
    if (alertable && SleepEx(0, TRUE) == WAIT_IO_COMPLETION) return XSTATUS_USER_APC;
    int64_t due;
    const bool may_wait = due_time(interval, due);
    if (may_wait) note_wait_at_irql(me);
    go_event(me);
    enter(me);
    const bool mine = holds(me);
    if (!may_wait) {
        const bool moved = mine && me->irql < 2 && g_rules.delay_zero();
        finish(me, moved && !holds(me));
        return XSTATUS_SUCCESS;
    }
    g_rules.wait_time(&me->pass, due);
    tell_clock(due);
    finish(me, true, alertable);
    return me->pass.status;
}

NTSTATUS yield()
{
    XThread *me = xthread_current_or_null();
    if (!holds(me) || me->irql >= 2) return 0x40000024; // STATUS_NO_YIELD_PERFORMED
    enter(me);
    const bool moved = g_rules.yield();
    finish(me, moved);
    return moved ? XSTATUS_SUCCESS : 0x40000024;
}

int32_t set_event(void *object, int increment)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    const int32_t before = g_rules.set_event(object, increment);
    finish_call(me);
    return before;
}

void mutant_gone(void *object)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    g_rules.mutant_gone(object);
    finish_call(me);
}

void timer_expired(void *object)
{
    enter(xthread_current_or_null());
    g_rules.timer_expired(object);
    finish_call(xthread_current_or_null());
}

int32_t pulse_event(void *object, int increment)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    const int32_t before = g_rules.pulse_event(object, increment);
    finish_call(me);
    return before;
}

NTSTATUS release_semaphore(void *object, int increment, int32_t adjustment, int32_t &before)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    const NTSTATUS status = g_rules.release_semaphore(object, increment, adjustment, before);
    finish_call(me);
    return status;
}

NTSTATUS release_mutant(void *object, int32_t &before)
{
    XThread *me = xthread_current();
    enter(me);
    const NTSTATUS status = g_rules.release_mutant(&me->pass, object, before);
    finish_call(me);
    return status;
}

void own_mutant(void *object)
{
    XThread *me = xthread_current();
    enter(me);
    g_rules.own_mutant(&me->pass, object);
    finish_call(me);
}

int set_base_priority(XThread *t, int increment)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    const int before = g_rules.set_base(&t->pass, increment);
    finish_call(me);
    return before;
}

void set_boost_off(XThread *t, bool off)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    t->pass.boost_off = off;
    finish_call(me);
}

NTSTATUS suspend(XThread *t, uint32_t *before)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    if (t->pass.state == PassThread::kEnded) {
        finish_call(me);
        return (NTSTATUS)0xC000004B; // STATUS_THREAD_IS_TERMINATING (NtSuspendThread 0x80021ACA)
    }
    const int count = g_rules.suspend(&t->pass);
    finish(me, me == t && count == 0);
    if (count < 0) return (NTSTATUS)0xC000004A; // STATUS_SUSPEND_COUNT_EXCEEDED: raised, and caught by NtSuspendThread
    if (before) *before = count;
    return XSTATUS_SUCCESS;
}

void resume(XThread *t, uint32_t *before)
{
    XThread *me = xthread_current_or_null();
    enter(me);
    const int count = g_rules.resume(&t->pass);
    finish_call(me);
    if (before) *before = count;
}

void wait_until(const void *key, bool (*done)(const void *), const void *what)
{
    XThread *me = xthread_current();
    go_event(me);
    for (;;) {
        enter(me);
        if (done(what)) {
            finish_call(me);
            return;
        }
        g_rules.wait_key(&me->pass, key);
        finish(me, true);
    }
}

void pulse(const void *key, int increment)
{
    enter(xthread_current_or_null());
    g_rules.pulse(key, increment);
    finish_call(xthread_current_or_null());
}

void *apc_routine(void *routine, void *&context)
{
    if (!g_on || !routine) return routine;
    context = new Apc{(void(__stdcall *)(void *, void *, uint32_t))routine, context};
    return (void *)&apc_entry;
}

void apc_not_queued(void *routine, void *context)
{
    if (routine == (void *)&apc_entry) delete (Apc *)context;
}

// --pass-check: before the game's code goes on after the host's, its thread must be on the game's CPU (aside, back)
void check_game_cpu(const XThread *t, const char *when)
{
    static std::atomic<int> told;
    if (!g_cfg.pass_check || !g_on || !g_game_cpu || !t || t->pass.foreign || t->pass_aside || !t->host_handle) return;
    const uint32_t m = game_cpu::thread_affinity(t->host_handle);
    if (m && m != g_game_cpu && told++ < 20)
        logf("[pass] CHECK: '%s' %s off the game's CPU (affinity 0x%x, the game's 0x%x)", t->name, when, m,
             (unsigned)g_game_cpu);
}

void stop_here()
{
    DispatchAside aside; // (stopped at DISPATCH_LEVEL: the others still go on to the exit)
    HostWait wait;
    for (;;) Sleep(INFINITE);
}

// Where a thread stands: its place if that is in the game's code, and the last calls the game's code made on its stack
// (what lies on the stack from before may be among them)
struct Calls {
    char text[128];
};
Calls game_calls(const XThread *t)
{
    Calls r = {};
    if (t == xthread_current_or_null() || !t->host_handle || SuspendThread(t->host_handle) == (DWORD)-1) return r;
    CONTEXT c = {};
    c.ContextFlags = CONTEXT_CONTROL;
    uint32_t at[8];
    int n = 0;
    if (GetThreadContext(t->host_handle, &c)) {
        if (in_xbe_image(c.Eip)) at[n++] = c.Eip;
        MEMORY_BASIC_INFORMATION m;
        const uint32_t from = c.Esp & ~3u;
        if (VirtualQuery((void *)(uintptr_t)from, &m, sizeof m) && m.State == MEM_COMMIT && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
            for (uint32_t a = from, end = (uint32_t)(uintptr_t)m.BaseAddress + (uint32_t)m.RegionSize; a < end && n < 8; a += 4) {
                const uint32_t v = *(const uint32_t *)(uintptr_t)a;
                if (in_xbe_image(v - 7) && in_xbe_image(v) && after_call_any((const uint8_t *)(uintptr_t)v)) at[n++] = v;
            }
    }
    ResumeThread(t->host_handle);
    for (int i = 0; i < n; i++) sprintf_s(r.text + i * 9, sizeof r.text - i * 9, " %08x", at[i]);
    return r;
}

void dump()
{
    if (g_cfg.pass_trace) // with the pass or without
        for (XThread *t : xthread_all())
            if (t->delays)
                logf("[pass]   %-10s %u delays of %.1f us on average took %.1f us longer than asked", t->name, t->delays,
                     t->delay_asked / 10.0 / t->delays, t->delay_over_time / 10.0 / t->delays);
    if (!g_on) return;
    static const char *const states[] = {"new", "ready", "next", "runs", "waits", "suspended", "ended"};
    const Stops s = g_stops;
    logf("[pass] %u changes of the running thread; %u interrupted (%.1f us each to stop, %.2f ms at most, %u over 1 ms), %u in the host's "
         "own work; tried in vain: %u in host code, %u at IRQL 2; now:", g_rules.runs, s.done, s.done ? s.time / 10.0 / s.done : 0.0, s.longest / 10000.0,
         s.late, s.in_work, s.in_host, s.at_irql);
    const int64_t now = now_100ns();
    const PassThread *const cur = g_rules.current, *const next = g_rules.standby; // a look without the lock
    logf("[pass]   runs '%s', takes over '%s', a switch %sdue; the preempt thread %s (%.1f ms), woken %u times, last %.1f ms ago, "
         "%u looks; the clock looks in %.1f ms", cur ? thread_of(cur)->name : "-", next ? thread_of(next)->name : "-",
         g_switch_due ? "" : "not ", g_preempt.at, (now - g_preempt.since) / 10000.0, g_preempt.wakes,
         g_preempt.woken ? (now - g_preempt.woken) / 10000.0 : -1.0, g_preempt.looks, g_clock_due ? (g_clock_due - now) / 10000.0 : -1.0);
    logf("[pass]   a higher thread that became ready beside the running one's calls had to wait: up to 0.1 ms %u times, 0.5 %u, 1 %u, "
         "4 %u, longer %u; %.2f ms at most", g_standby_ms[0], g_standby_ms[1], g_standby_ms[2], g_standby_ms[3], g_standby_ms[4],
         g_standby_longest / 10000.0);
    if (g_cfg.pass_trace) {
        logf("[pass]   its clock woke %u times for a due time, %.1f us late on average, %.2f ms at most; under 0.1 ms %u, 0.5 %u, "
             "1 %u, longer %u", g_clock_late.n, g_clock_late.n ? g_clock_late.time / 10.0 / g_clock_late.n : 0.0,
             g_clock_late.longest / 10000.0, g_clock_late.over[0], g_clock_late.over[1], g_clock_late.over[2], g_clock_late.over[3]);
        const LockWaits &w = g_lock_waits;
        logf("[pass]   the lock was waited for: up to 10 us %u times, 50 %u, 100 %u, 1000 %u, longer %u; %.1f ms in all, %.2f ms at most",
             w.n[0], w.n[1], w.n[2], w.n[3], w.n[4], w.time / 10000.0, w.longest / 10000.0);
        for (XThread *t : xthread_all())
            for (int by = 0; by < 3; by++)
                if (t->pass_handoffs[by])
                    logf("[pass]   %-10s given the pass by %s: ran %u times, %.1f us later on average, %.2f ms at most (%.1f ms in all)",
                         t->name, by == 1 ? "a game thread " : by == 2 ? "its clock     " : "another thread", t->pass_handoffs[by],
                         t->pass_handoff_time[by] / 10.0 / t->pass_handoffs[by], t->pass_handoff_longest[by] / 10000.0,
                         t->pass_handoff_time[by] / 10000.0);
    }
    for (XThread *t : xthread_all()) { // a look without the lock: a thread that stands still keeps its place
        const PassThread &p = t->pass;
        if (!p.foreign)
            logf("[pass]   %-10s %-9s priority %d (base %d), suspended %d, waits for %p%s%s%s; in the game at%s", t->name, states[p.state],
                 p.priority, p.base, p.suspended, p.object, cur == &p ? ", the rules' current" : "", next == &p ? ", the rules' next" : "",
                 t->pass_frozen ? ", frozen" : "", game_calls(t).text);
    }
}

} // namespace pass
