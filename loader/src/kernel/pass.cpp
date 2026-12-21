#include "kernel/pass.h"

#include "common.h"
#include "d3d/thunk.h"
#include "game_cpu.h"
#include "kernel/kexports.h"
#include "xthread.h"

#include <algorithm>

namespace pass {

bool g_on;
volatile uint8_t g_switch_due;

namespace {

CRITICAL_SECTION g_lock; // the rules' state; held for moments, never while waiting for anything
PassRules g_rules;
HANDLE g_clock_wake;
int64_t g_clock_due; // when the clock thread looks next (under g_lock); 0: when it is woken
std::atomic<uint32_t> g_switches, g_late;

void lock() { EnterCriticalSection(&g_lock); } // finish() leaves it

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

XThread *thread_of(const PassThread *t) { return (XThread *)t->owner; }
bool holds(const XThread *t) { return t && g_rules.current == &t->pass; }

HANDLE go_event(XThread *t)
{
    if (!t->pass_go) {
        t->pass_go = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        t->pass.owner = t;
    }
    return t->pass_go;
}

// The end of every change: the lock is left, the threads that may go on are told, and `me` waits if it is none of them.
// Alertable: a file's completion routine may run meanwhile (apc_entry).
void finish(XThread *me, bool wait, bool alertable = false)
{
    PassThread *granted = g_rules.granted;
    g_rules.granted = nullptr;
    g_switch_due = g_rules.standby != nullptr;
    LeaveCriticalSection(&g_lock);
    while (granted) {
        PassThread *next = granted->grant_next; // read before the thread goes on
        if (granted == (me ? &me->pass : nullptr)) wait = false;
        else SetEvent(thread_of(granted)->pass_go);
        granted = next;
        g_switches.fetch_add(1, std::memory_order_relaxed);
    }
    if (!wait) return;
    for (;;) {
        const DWORD r = WaitForSingleObjectEx(me->pass_go, 2000, alertable);
        if (r == WAIT_OBJECT_0) return;
        if (r == WAIT_IO_COMPLETION && g_rules.current == &me->pass) return; // apc_entry took the pass
        if (r == WAIT_TIMEOUT && me->pass.state == PassThread::kReady && g_late++ < 8) {
            logf("[pass] thread '%s' (priority %d) has been ready for 2 s:", me->name, me->pass.priority);
            dump();
        }
    }
}

// The same for a thread that goes on if it still holds the pass, and hands it over first if another should run
void finish_call(XThread *me)
{
    const bool mine = holds(me);
    if (mine && me->irql < 2) g_rules.dispatch();
    finish(me, mine && !holds(me));
}

bool wait_allowed(const XThread *me)
{
    if (me->irql < 2) return true;
    KNOTE_ONCE("[pass] thread '%s' waits at IRQL %u, where the console's kernel stops", me->name, me->irql);
    return true;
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

void tell_clock(int64_t due) // under g_lock
{
    if (!due || (g_clock_due && g_clock_due <= due)) return;
    g_clock_due = due;
    SetEvent(g_clock_wake);
}

// Ends the waits whose time is over: beside the game's CPU, so that no game thread keeps it off
DWORD WINAPI clock_thread(void *)
{
    game_cpu::leave();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    const HANDLE both[2] = {g_clock_wake, timer};
    for (;;) {
        lock();
        g_clock_due = g_rules.expire(now_100ns());
        const int64_t due = g_clock_due;
        finish(nullptr, false);
        if (due) {
            LARGE_INTEGER left;
            left.QuadPart = -std::max<int64_t>(1, due - now_100ns());
            SetWaitableTimer(timer, &left, 0, nullptr, nullptr, FALSE);
        }
        WaitForMultipleObjects(due ? 2 : 1, both, FALSE, INFINITE);
    }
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
    {
        lock();
        const bool wait = !me->pass.foreign && !holds(me);
        if (wait && me->pass.state == PassThread::kWaiting) g_rules.wake(&me->pass, XSTATUS_USER_APC, 0);
        finish(me, wait);
    }
    a.routine(a.context, iosb, reserved);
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

bool start(const std::vector<uint32_t> &imports)
{
    // Handles of events, semaphores and mutants are Windows' objects still: who a signal wakes is not known here. Enough
    // for one event waited for alone; not for several objects at once, nor for semaphores and mutants (docs/49 phase 1)
    static const struct {
        uint32_t ordinal;
        const char *name;
    } later[] = {{235, "NtWaitForMultipleObjectsEx"}, {193, "NtCreateSemaphore"}, {192, "NtCreateMutant"}};
    for (const auto &l : later)
        if (std::find(imports.begin(), imports.end(), l.ordinal) != imports.end()) {
            logf("[pass] --pass-scheduler: not for this program yet (it imports %s): the threads run as without it", l.name);
            return false;
        }
    if (!g_game_cpu) {
        logf("[pass] --pass-scheduler needs the game's threads on one CPU: not with --multicore");
        return false;
    }
    InitializeCriticalSection(&g_lock);
    g_clock_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE h = CreateThread(nullptr, 0, clock_thread, nullptr, CREATE_SUSPENDED, nullptr);
    if (!g_clock_wake || !h) {
        logf("[pass] no thread for its clock (error %lu): the threads run as without it", GetLastError());
        return false;
    }
    g_on = true;
    xd3d::thunk_exit_check(&g_switch_due, &g_check_saved);
    ResumeThread(h);
    CloseHandle(h);
    logf("[pass] the game's threads run by the console's rules, one at a time (--pass-scheduler)");
    return true;
}

void created(XThread *t, bool suspended)
{
    XThread *me = xthread_current_or_null();
    go_event(t);
    lock();
    g_rules.create(&t->pass, suspended);
    ResumeThread(t->host_handle); // before the creator can lose the pass to it: Windows' part of its start, then wait_first
    finish_call(me);
}

void wait_first(XThread *t)
{
    if (t->pass.foreign) return;
    lock();
    // it may have been given the pass before it came here: the event says so
    finish(t, true);
}

void ended(XThread *t)
{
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

HostWait::HostWait(int inc) : increment(inc), me_(nullptr)
{
    if (!g_on) return;
    XThread *me = xthread_current_or_null();
    if (!holds(me) || me->irql >= 2) return;
    me_ = me;
    lock();
    g_rules.wait_host();
    finish(nullptr, false);
}

HostWait::~HostWait()
{
    if (!me_) return;
    lock();
    const bool wait = !holds(me_); // a completion routine may have brought the pass back (apc_entry)
    if (wait) g_rules.wake(&me_->pass, 0, increment);
    finish(me_, wait);
}

NTSTATUS wait_object(void *object, bool alertable, const LARGE_INTEGER *timeout)
{
    XThread *me = xthread_current();
    if (alertable && SleepEx(0, TRUE) == WAIT_IO_COMPLETION) return XSTATUS_USER_APC;
    int64_t due;
    const bool may_wait = due_time(timeout, due) && wait_allowed(me);
    go_event(me);
    lock();
    const bool mine = holds(me);
    if (!may_wait && *(const int32_t *)((const uint8_t *)object + 4) <= 0) {
        if (mine) g_rules.wait_done();
        finish_call(me);
        return XSTATUS_TIMEOUT;
    }
    if (g_rules.wait_object(&me->pass, object, due)) {
        finish_call(me);
        return XSTATUS_SUCCESS;
    }
    tell_clock(due);
    finish(me, true, alertable);
    return me->pass.status;
}

void wait_satisfied()
{
    XThread *me = xthread_current_or_null();
    if (!holds(me)) return;
    lock();
    g_rules.wait_done();
    finish_call(me);
}

NTSTATUS delay(bool alertable, const LARGE_INTEGER *interval)
{
    XThread *me = xthread_current();
    if (alertable && SleepEx(0, TRUE) == WAIT_IO_COMPLETION) return XSTATUS_USER_APC;
    int64_t due;
    const bool may_wait = due_time(interval, due) && wait_allowed(me);
    go_event(me);
    lock();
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
    lock();
    const bool moved = g_rules.yield();
    finish(me, moved);
    return moved ? XSTATUS_SUCCESS : 0x40000024;
}

int32_t set_event(void *object, int increment)
{
    XThread *me = xthread_current_or_null();
    lock();
    const int32_t before = g_rules.set_event(object, increment);
    finish_call(me);
    return before;
}

void timer_expired(void *object)
{
    lock();
    g_rules.timer_expired(object);
    finish_call(xthread_current_or_null());
}

int32_t release_semaphore(void *object, int increment, int32_t adjustment)
{
    XThread *me = xthread_current_or_null();
    lock();
    const int32_t before = g_rules.release_semaphore(object, increment, adjustment);
    finish_call(me);
    return before;
}

int set_base_priority(XThread *t, int increment)
{
    XThread *me = xthread_current_or_null();
    lock();
    const int before = g_rules.set_base(&t->pass, increment);
    finish_call(me);
    return before;
}

void set_boost_off(XThread *t, bool off)
{
    lock();
    t->pass.boost_off = off;
    LeaveCriticalSection(&g_lock);
}

NTSTATUS suspend(XThread *t, uint32_t *before)
{
    XThread *me = xthread_current_or_null();
    lock();
    if (t->pass.state == PassThread::kEnded) {
        LeaveCriticalSection(&g_lock);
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
    lock();
    const int count = g_rules.resume(&t->pass);
    finish_call(me);
    if (before) *before = count;
}

void wait_until(const void *key, bool (*done)(const void *), const void *what)
{
    XThread *me = xthread_current();
    go_event(me);
    for (;;) {
        lock();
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
    lock();
    g_rules.pulse(key, increment);
    finish_call(xthread_current_or_null());
}

void *apc_routine(void *routine, void *&context)
{
    if (!g_on || !routine) return routine;
    context = new Apc{(void(__stdcall *)(void *, void *, uint32_t))routine, context};
    return (void *)&apc_entry;
}

void stop_here()
{
    HostWait wait;
    for (;;) Sleep(INFINITE);
}

void dump()
{
    if (!g_on) return;
    static const char *const states[] = {"new", "ready", "next", "runs", "waits", "suspended", "ended"};
    logf("[pass] %u changes of the running thread; now:", g_switches.load());
    for (XThread *t : xthread_all()) { // a look without the lock: a thread that stands still keeps its place
        const PassThread &p = t->pass;
        if (!p.foreign)
            logf("[pass]   %-10s %-9s priority %d (base %d), suspended %d, waits for %p", t->name, states[p.state], p.priority, p.base,
                 p.suspended, p.object);
    }
}

} // namespace pass
