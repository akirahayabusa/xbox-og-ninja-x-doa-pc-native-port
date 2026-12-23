// The pass scheduler's host side (kernel/pass.cpp) with real threads and no game: a file's completion routine that comes
// while its thread waits (docs/49 §12.6), the objects a program has handles of (kernel/handles.h, §12.7), a wait of an
// interrupt's stand-in while a game thread raises the IRQL (irql.cpp, §12.13), and what goes on beside a thread that spins
// at the top of the game's CPU (§12.14), and each call the game makes (§12.19). Run by every build, also with
// --pass-game-levels, where nothing leaves that CPU, and with --no-level-above, where the top is HIGHEST (Wine). CPU 0 is
// the game's here, CPU 1 the others'.
//
// Both threads are on one CPU, and the one that has the pass is Windows' higher one there: what is a rare moment in a game
// (Windows has ended the wait for the routine, but its thread has no CPU yet, and the pass comes to it) is sure here.
#include "common.h"
#include "d3d/thunk.h"
#include "game_cpu.h"
#include "image.h"
#include "kernel/handles.h"
#include "kernel/kexports.h"
#include "kernel/pass.h"
#include "xthread.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>

// What pass.cpp takes from the rest of the runtime
Config g_cfg;
DWORD_PTR g_game_cpu = 1;
// Handles: h_event (one thread at a time), h_all (notification), h_mutant, h_semaphore; h_file: a pipe's end, whose read
// Windows ends later; h_done: a thread's handle, which Windows signals when it ends
HANDLE h_event, h_all, h_mutant, h_semaphore, h_done, h_pipe, h_write;

static thread_local XThread *t_me;
static std::vector<XThread *> g_threads;
XThread *xthread_current() { return t_me; }
XThread *xthread_current_or_null() { return t_me; }
XThread *xthread_from_handle(HANDLE h)
{
    static XThread ended; // the one that ends at once is no game thread here, only a thread's handle
    return h == h_done ? &ended : nullptr;
}
std::vector<XThread *> xthread_all() { return g_threads; }
static uint32_t g_game_code; // the only code of a game's here (game_spin)
bool in_xbe_image(uint32_t a) { return g_game_code && a - g_game_code < 9; }
void game_cpu::leave() { SetThreadAffinityMask(GetCurrentThread(), 2); }
static thread_local bool t_aside; // where the thread is: beside the game's CPU, or on it
void game_cpu::step_aside(DWORD_PTR mask)
{
    t_aside = true;
    SetThreadAffinityMask(GetCurrentThread(), mask);
}
void game_cpu::come_back()
{
    t_aside = false;
    SetThreadAffinityMask(GetCurrentThread(), 1);
}
DWORD_PTR game_cpu::host_mask() { return 2; }
void game_cpu::keep_others_off() {}
uint32_t game_cpu::thread_affinity(HANDLE) { return 0; } // (--pass-trace only: the host threads that may use the game's CPU)
int game_cpu::thread_priority(HANDLE) { return 0; } // (--pass-trace only: the interrupts' threads)
std::string game_cpu::thread_name(DWORD, bool *game)
{
    *game = false;
    return "host thread";
}
void xthread_set_irql_slot(uint8_t) {}
void lend_priority(XThread *, Lent) {}
void give_back_priority(XThread *, Lent) {}
static bool g_level_above = true;
bool interrupt_level_above() { return g_level_above; }
void restore_host_priority(XThread *t) { SetThreadPriority(t->host_handle, pass::level(t, 0)); } // (each game priority: 0)
static bool at_the_top() { return GetThreadPriority(GetCurrentThread()) == (g_level_above ? THREAD_PRIORITY_TIME_CRITICAL : THREAD_PRIORITY_HIGHEST); }
namespace xd3d {
void thunk_exit_check(const volatile uint8_t *, void *const *) {}
} // namespace xd3d
void logf(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vprintf(fmt, a);
    va_end(a);
    puts("");
}

[[noreturn]] void fatal(const char *fmt, ...)
{
    puts(fmt);
    exit(1);
}

namespace {

int g_wrong;
bool g_again; // another try is left (tries, below)
int g_tried;  // how often one was needed
void check(bool ok, const char *what)
{
    if (!ok) g_wrong++, printf(g_again ? "  again: %s\n" : "  WRONG: %s\n", what);
}
[[noreturn]] void stands_still(const char *what)
{
    g_again = false;
    check(false, what);
    pass::dump();
    printf("pass host test: %d wrong\n", g_wrong);
    fflush(stdout);
    ExitProcess(1); // (threads stand still, some with locks)
}

XKEVENT event() { return {{XOBJ_EVENT_SYNCHRONIZATION}}; }
XKEVENT g_first = event(), g_never = event(), g_third = event();
XThread *g_waiter;
volatile LONG g_step; // how far the waiter is: the holder goes on when it waits there (never after a time: a full machine takes longer)
int g_routines;

void spin(int ms)
{
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    do QueryPerformanceCounter(&b);
    while ((b.QuadPart - a.QuadPart) * 1000 < ms * f.QuadPart);
}

void __stdcall routine(void *, void *, uint32_t) { g_routines++; }
volatile LONG g_in_host_wait;
bool g_routine_on_cpu;
void __stdcall routine_on_cpu(void *, void *, uint32_t) { g_routine_on_cpu = !t_aside && at_the_top(); }
void __stdcall routine_that_waits(void *, void *, uint32_t)
{
    g_routines++;
    pass::HostWait disk; // as an open of a file
    Sleep(5);
}

void queue(XThread *t, void(__stdcall *r)(void *, void *, uint32_t)) // as Windows does when a read of the thread's ends
{
    void *context = nullptr;
    void *entry = pass::apc_routine((void *)r, context);
    static const auto to = (NTSTATUS(__stdcall *)(HANDLE, void *, void *, void *, void *))GetProcAddress(
        GetModuleHandleW(L"ntdll.dll"), "NtQueueApcThread");
    to(t->host_handle, entry, context, nullptr, nullptr);
}

void holder_until(LONG step)
{
    LARGE_INTEGER t;
    t.QuadPart = -10000;
    do pass::delay(false, &t);
    while (g_step < step || g_waiter->pass.state != PassThread::kWaiting);
}

void make_handles()
{
    using namespace handles;
    check(!create(&h_event, XOBJ_EVENT_SYNCHRONIZATION, 0, 0, false, "xbox_a"), "an event");
    check(!create(&h_all, XOBJ_EVENT_NOTIFICATION, 0, 0, false, ""), "a notification event");
    check(!create(&h_semaphore, XOBJ_SEMAPHORE, 0, 2, false, ""), "a semaphore");
    HANDLE again, other;
    check(create(&again, XOBJ_EVENT_SYNCHRONIZATION, 1, 0, false, "xbox_a") == 0x40000000, "the same name again");
    check(find(again) == find(h_event) && !find(again)->header()->SignalState, "is the same event, as it was");
    check(create(&other, XOBJ_SEMAPHORE, 1, 1, false, "xbox_a") == (NTSTATUS)0xC0000024, "a name of another kind");
    closed(again);
    CloseHandle(again);
    std::shared_ptr<Object> o;
    check(!get(h_event, XOBJ_EVENT_NOTIFICATION, o), "still there with its other handle");
    check(get(h_event, XOBJ_MUTANT, o) == (NTSTATUS)0xC0000024, "not a mutant");
    check(get((HANDLE)0x12344, XOBJ_MUTANT, o) == XSTATUS_INVALID_HANDLE, "no handle at all");
    h_done = CreateThread(nullptr, 0, [](void *) -> DWORD { return 0; }, nullptr, CREATE_SUSPENDED, nullptr);
    const std::wstring pipe = L"\\\\.\\pipe\\pass_host_test_" + std::to_wstring(GetCurrentProcessId()); // (two of these tests may run at once)
    h_pipe = CreateNamedPipeW(pipe.c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, 0, 1, 64, 64, 0, nullptr);
    h_write = CreateFileW(pipe.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    check(h_pipe != INVALID_HANDLE_VALUE && h_write != INVALID_HANDLE_VALUE, "a pipe");
}

NTSTATUS wait(std::initializer_list<HANDLE> list, bool all, int ms)
{
    LARGE_INTEGER t;
    t.QuadPart = -10000LL * ms;
    NTSTATUS s = -1;
    check(handles::wait(list.begin(), (uint32_t)list.size(), all, false, ms < 0 ? nullptr : &t, s), "a wait of these");
    return s;
}

void waiter_handles()
{
    make_handles();
    check(wait({h_event, h_all}, false, 0) == XSTATUS_TIMEOUT, "nothing set: no time, no wait");
    g_step = 2;
    check(wait({h_event, h_semaphore}, false, -1) == 1, "the holder's semaphore");
    check(wait({h_event, h_all}, true, -1) >= 0, "both of the holder's events");
    check(!handles::find(h_event)->header()->SignalState && handles::find(h_all)->header()->SignalState == 1, "one is used up");
    check(wait({h_event, h_done}, false, -1) == 1, "a thread's handle beside an own");
    check(wait({h_semaphore, h_done}, true, 50) == XSTATUS_TIMEOUT, "all, with one missing");
    check(wait({h_semaphore, h_pipe}, false, 0) == XSTATUS_INVALID_HANDLE, "a file's handle beside an own: refused");
    check(wait({h_semaphore, h_semaphore}, true, 0) == (NTSTATUS)0xC0000030, "twice the same in a wait for all");
    // a read that ends later, its event an own one
    static char byte;
    OVERLAPPED o = {};
    handles::find(h_event)->header()->SignalState = 1;
    {
        handles::IoEvent done(h_event);
        check(!handles::find(h_event)->header()->SignalState, "a read begins with its event unset");
        o.hEvent = done.host;
        check(!ReadFile(h_pipe, &byte, 1, nullptr, &o) && GetLastError() == ERROR_IO_PENDING, "a read that waits");
        done.returned(XSTATUS_PENDING);
    }
    g_step = 3;
    check(wait({h_event}, false, -1) == 0 && byte == 'x', "and sets its event when it is done");
    {
        handles::IoEvent done(h_event);
        done.returned((NTSTATUS)0xC0000011);
    }
    check(wait({h_event}, false, 0) == XSTATUS_TIMEOUT, "a read that fails at once does not");
    // a mutant its owner leaves by ending
    check(wait({h_mutant}, false, 0) == XSTATUS_TIMEOUT, "the holder's mutant");
    g_step = 4;
    check(wait({h_mutant}, false, -1) == 0x80, "left by the holder's end");
    int32_t before;
    check(!pass::release_mutant(handles::find(h_mutant)->body, before) && before == 0, "released");
    check(wait({h_mutant}, false, 0) == 0, "taken again");
    handles::closed(h_mutant); // with its owner still there
    check(g_waiter->pass.mutants.empty(), "a mutant that is gone has no owner");
}

void holder_handles()
{
    auto body = [](HANDLE h) { return handles::find(h)->body; };
    int32_t before;
    check(!handles::create(&h_mutant, XOBJ_MUTANT, 0, 0, true, ""), "a mutant with an owner");
    pass::release_semaphore(body(h_semaphore), 1, 1, before);
    pass::set_event(body(h_event), 1);
    pass::set_event(body(h_all), 1);
    ResumeThread(h_done); // it ends
    holder_until(3);
    DWORD n;
    WriteFile(h_write, "x", 1, &n, nullptr);
    holder_until(4);
}

// 3. A routine that comes in a host wait beside the game's CPU: it runs on it, and the rest of the wait is beside it
void waiter_aside()
{
    restore_host_priority(t_me); // (as host_part does at a thread's start)
    check(!t_aside && at_the_top(), "on the game's CPU with the pass, at the top");
    {
        pass::HostWait disk;
        check(t_aside && !at_the_top(), "beside it in a host wait, at the game's level");
        InterlockedExchange(&g_in_host_wait, 1);
        check(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION, "the routine came in the host wait");
        check(g_routine_on_cpu, "the routine ran on the game's CPU, at the top");
        check(t_aside && at_the_top(), "beside it again after the routine, still at the top: it has the pass");
        {
            pass::HostWork work; // (one in the other)
            check(t_aside && !at_the_top(), "in host work in the host wait: at the game's level");
        }
        check(t_aside && at_the_top(), "after that work it has the pass again, at the top");
    }
    check(!t_aside && at_the_top(), "back on the game's CPU after the host wait, at the top");
    { // the same one level deeper
        pass::HostWork work;
        pass::HostWait disk;
        g_routine_on_cpu = false;
        // (from a thread of the host's: in host work this one keeps its turn, and the holder, a lower one, does not run)
        CloseHandle(CreateThread(nullptr, 0, [](void *) -> DWORD {
            Sleep(20);
            queue(g_waiter, &routine_on_cpu);
            return 0;
        }, nullptr, 0, nullptr));
        check(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION, "the routine came in the host wait in host work");
        check(g_routine_on_cpu, "that routine ran on the game's CPU, at the top");
        check(t_aside && !at_the_top(), "beside it again after that routine, at the game's level: in host work");
    }
    check(!t_aside && at_the_top(), "back on the game's CPU after both, at the top");
    InterlockedExchange(&g_in_host_wait, 1); // the holder may go on
}

void waiter()
{
    // 1. The routine and the signal both come before this thread has the CPU
    // (beside the game's CPU it has one: the routine ends the wait, and the signal is there for the next)
    NTSTATUS s = pass::wait_object(&g_first, true, nullptr);
    check(g_routines == 1, "the routine has run once");
    check(!pass::moves() || s == XSTATUS_USER_APC, "the wait ended by the routine says so");
    if (s == XSTATUS_USER_APC) s = pass::wait_object(&g_first, false, nullptr); // (on one CPU: only where the holder had to wait for Windows,
    // and the signal came after the wait had ended; this one has no time limit, so a signal that was lost would show)
    check(s == XSTATUS_SUCCESS, "the wait ended by the signal says so");
    LARGE_INTEGER left;
    left.QuadPart = -2000000; // 200 ms
    const uint64_t from = GetTickCount64();
    s = pass::wait_object(&g_never, false, &left);
    check(s == XSTATUS_TIMEOUT, "the next wait runs into its time");
    check(GetTickCount64() - from >= 150, "the next wait lasts: no go is left over from the wait before");
    // 2. A routine that waits itself, in a wait that nothing else ends
    g_step = 1;
    s = pass::wait_object(&g_third, true, nullptr);
    check(g_routines == 2, "the second routine has run");
    check(s == XSTATUS_USER_APC, "the wait still tells of the routine after it waited itself");
    if (pass::moves()) waiter_aside();
    waiter_handles();
}

void holder()
{
    queue(g_waiter, &routine);
    spin(20);                       // Windows has woken the waiter for it, which has no CPU
    pass::set_event(&g_first, 0);   // the pass goes to it
    spin(100);                      // (it waits again: this thread goes on, alone)
    holder_until(1);                // past the waiter's 200 ms
    queue(g_waiter, &routine_that_waits);
    LARGE_INTEGER left;
    left.QuadPart = -10000;
    for (int i = 0; i < 2 && pass::moves(); i++) { // the first host wait of waiter_aside, and its end
        while (!InterlockedExchange(&g_in_host_wait, 0)) pass::delay(false, &left);
        if (i == 0) queue(g_waiter, &routine_on_cpu);
    }
    holder_until(2);
    holder_handles();
}

// 4. Nobody waits with the IRQL lock (irql.cpp): an interrupt's stand-in (a thread of the port's, as the mixer running a
// stream's callback) raised the IRQL, twice, and waits for an event (as Tenchu's callback for a critical section its game
// thread owns); a game thread with the pass must raise the IRQL before it sets that event (as the owner can there).
XKEVENT g_irq_event = event();
volatile LONG g_stand_in_raised;

DWORD WINAPI stand_in(void *p)
{
    t_me = (XThread *)p;
    const uint8_t old = xthread_raise_irql(2), mid = xthread_raise_irql(26);
    InterlockedExchange(&g_stand_in_raised, 1);
    check(pass::wait_object(&g_irq_event, false, nullptr) == XSTATUS_SUCCESS, "the stand-in's wait ends");
    check(t_me->holds_dispatch_lock && t_me->irql == 26, "the stand-in has the IRQL lock again, at its IRQL");
    xthread_lower_irql(mid);
    check(t_me->holds_dispatch_lock && t_me->irql == 2, "still at 2: the lock is held once however far it raised");
    xthread_lower_irql(old);
    check(!t_me->holds_dispatch_lock && t_me->irql == 0, "and leaves it at 0");
    return 0;
}

DWORD WINAPI raiser(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    while (!g_stand_in_raised) Sleep(1);
    const uint8_t old = xthread_raise_irql(2); // the stand-in has raised: it waits for the lock, keeping the pass
    pass::set_event(&g_irq_event, 0);
    xthread_lower_irql(old);
    pass::ended(t_me);
    return 0;
}

// 5. A thread with the pass spins in the game's code, at the top of the game's CPU for Windows, and makes no call. One
// above it by the console's rules has the pass soon all the same: when its host wait ends (0), when a completion routine
// comes in its wait (1), and when it is new (2)
volatile LONG g_ask = -1, g_spinning, g_stop;
int64_t g_from[3];          // when what the rules need to know happened
volatile LONG g_took[3];    // ... and how long it took until the thread had the pass

int64_t now()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

double ms_since(int64_t from)
{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return (now() - from) * 1000.0 / f.QuadPart;
}

void has_it(int i) // on the thread, with the pass
{
    check(!t_aside, "on the game's CPU once it has the pass");
    g_took[i] = std::max(1L, (LONG)(now() - g_from[i]));
    InterlockedExchange(&g_stop, 1);
}

__declspec(naked) void game_spin()
{
    __asm {
        mov g_game_code, offset again
        mov g_spinning, 1
    again:
        cmp g_stop, 0
        je again
        ret
    }
}

DWORD WINAPI spinner(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    LARGE_INTEGER ms;
    ms.QuadPart = -10000;
    for (int i = 0; i < 3; i++) {
        while (g_ask < i) pass::delay(false, &ms);
        g_stop = 0;
        game_spin();
        g_spinning = 0;
    }
    pass::ended(t_me);
    return 0;
}

void __stdcall routine_above(void *, void *, uint32_t) { has_it(1); }

DWORD WINAPI above(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    LARGE_INTEGER ms;
    ms.QuadPart = -10000;
    {
        pass::HostWait disk;
        g_ask = 0;
        while (!g_spinning) Sleep(1);
        Sleep(5);
        g_from[0] = now();
    }
    has_it(0);
    while (g_spinning) pass::delay(false, &ms);
    g_ask = 1;
    pass::wait_object(&g_never, true, nullptr);
    while (g_spinning) pass::delay(false, &ms);
    g_ask = 2;
    pass::ended(t_me);
    return 0;
}

DWORD WINAPI new_one(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    has_it(2);
    pass::ended(t_me);
    return 0;
}

HANDLE game_thread(LPTHREAD_START_ROUTINE main, const char *name, int priority, int windows) // as kthread_create makes one
{
    auto *t = new XThread();
    sprintf_s(t->name, "%s", name);
    t->host_handle = CreateThread(nullptr, 0, main, t, CREATE_SUSPENDED, &t->host_tid);
    SetThreadAffinityMask(t->host_handle, pass::starts_aside(t) ? pass::g_aside_mask : g_game_cpu);
    SetThreadPriority(t->host_handle, windows);
    g_threads.push_back(t);
    pass::created(t, true);
    pass::set_base_priority(t, priority);
    return t->host_handle;
}

bool beside_a_spinning_thread() // false: late (a full machine can do that once)
{
    g_ask = -1;
    std::fill_n(g_took, 3, 0);
    bool soon = true;
    static const char *const what[3] = {"its host wait's end", "a completion routine", "its start"};
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    HANDLE h[3] = {game_thread(spinner, "spinner", 0, THREAD_PRIORITY_TIME_CRITICAL), game_thread(above, "above", 1, 0),
                   game_thread(new_one, "new", 2, 0)};
    XThread *t[3];
    std::copy(g_threads.end() - 3, g_threads.end(), t);
    pass::resume(t[1], nullptr);
    pass::resume(t[0], nullptr);
    for (int i = 0; i < 3; i++) {
        while (!g_took[i] && (g_ask != i || !g_spinning)) Sleep(1);
        Sleep(20); // the one above is in its wait
        if (i) g_from[i] = now();
        if (i == 1) queue(t[1], &routine_above);
        if (i == 2) pass::resume(t[2], nullptr);
        for (int n = 0; !g_took[i]; n++)
            if (Sleep(1), n == 5000) stands_still("one above a spinning thread has the pass");
        const double ms = g_took[i] * 1000.0 / f.QuadPart;
        printf("  beside a spinning thread: the pass %.2f ms after %s\n", ms, what[i]);
        soon &= ms < 20;
    }
    if (WaitForMultipleObjects(3, h, TRUE, 20000) != WAIT_OBJECT_0) stands_still("these three end");
    return soon;
}

// 6. A completion routine that comes in host work: its thread has the pass (0), another one took over (1), or that one is
// chosen in the same moment (2). The routine is the game's code: with the pass, and never beside the other
XKEVENT g_over = event();
volatile LONG g_work_n, g_over_n, g_over_runs, g_work_routines;
constexpr int kWorks = 300;

void __stdcall routine_in_work(void *, void *, uint32_t)
{
    g_work_routines++;
    check(!g_over_runs, "a routine in host work does not run beside the thread that took over");
    check(!t_me->pass_host_work, "the routine is not the host's work");
    check(t_me->pass.state == PassThread::kRunning && (!pass::moves() || (at_the_top() && !t_aside)), "it has the pass, on the game's CPU");
}

DWORD WINAPI works(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    for (int i = 0; i < kWorks; i++) {
        {
            pass::HostWork work;
            InterlockedIncrement(&g_work_n);
            check(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION, "the routine came in the host work");
            check(!pass::moves() || (t_aside && !at_the_top()), "after it the host's work goes on aside, at the game's level");
            LARGE_INTEGER short_time;
            short_time.QuadPart = -100;
            if (i % 50 == 0) check(!pass::delay(false, &short_time), "a wait of the game's in host work ends");
        }
        check(!g_over_runs && t_me->pass.state == PassThread::kRunning, "the pass after the host work");
    }
    pass::ended(t_me);
    return 0;
}

DWORD WINAPI takes_over(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    for (int i = 0; i < kWorks / 3 * 2; i++) {
        pass::wait_object(&g_over, false, nullptr);
        g_over_runs = 1;
        InterlockedIncrement(&g_over_n);
        spin(1);
        g_over_runs = 0;
    }
    pass::ended(t_me);
    return 0;
}

void routines_in_host_work()
{
    HANDLE h[2] = {game_thread(takes_over, "takes over", 1, 0), game_thread(works, "works", 0, 0)};
    XThread *const over = *(g_threads.end() - 2), *const worker = g_threads.back();
    pass::resume(over, nullptr);
    pass::resume(worker, nullptr);
    int late = 0;
    for (int i = 0; i < kWorks; i++) {
        for (int n = 0; g_work_n != i + 1; n++)
            if (Sleep(1), n == 5000) stands_still("the one at work goes on");
        while (over->pass.state != PassThread::kWaiting && over->pass.state != PassThread::kEnded) Sleep(0);
        const LONG before = g_over_n;
        if (i % 3) pass::set_event(&g_over, 0);
        const int64_t set = now();
        for (const uint64_t from = GetTickCount64(); i % 3 == 1 && g_over_n == before; YieldProcessor())
            if (GetTickCount64() - from > 5000) stands_still("another takes over beside the host's work");
        late += i % 3 == 1 && ms_since(set) > 3;
        queue(worker, &routine_in_work);
    }
    if (WaitForMultipleObjects(2, h, TRUE, 20000) != WAIT_OBJECT_0) stands_still("the one at work and the one that takes over end");
    check(g_work_routines == kWorks, "each routine ran once");
    check(late < kWorks / 6, "another takes over beside the host's work soon, not only when the time slice ends"); // (half of them)
}

// 7. The calls a game makes, one after another, by a thread with the pass (low) beside one of a higher priority (high) that
// waits for what the call does: the call returns after the higher one ran, and with the pass. `outside`: done by the main
// thread, none of the game's, while the low one runs on
XThread *g_low, *g_high;
void (*g_job)(); // what the high one does next; null: it ends
XKEVENT g_go = event(), g_sig = event();
volatile LONG g_high_n;
LONG g_high_before;
void *volatile g_outside;
int g_key;
int g_key_looks; // how often the high one looked whether it is done
bool g_key_done;

bool mine() { return t_me->pass.state == PassThread::kRunning; }
bool high_ran() { return g_high_n == g_high_before + 1 && mine(); }
bool high_did_not() { return g_high_n == g_high_before && mine(); }
void asked_is_done()
{
    while (g_outside) YieldProcessor();
}
void ask(void (*f)())
{
    asked_is_done(); // (what was asked before)
    InterlockedExchangePointer(&g_outside, (void *)f);
}
void outside(void (*f)())
{
    ask(f);
    asked_is_done();
}
LARGE_INTEGER after_ms(double ms)
{
    LARGE_INTEGER t;
    t.QuadPart = (LONGLONG)(ms * -10000);
    return t;
}
void wait_for_sig() { pass::wait_object(&g_sig, false, nullptr); }
void set_sig() { pass::set_event(&g_sig, 0); }
void stop_spin() { g_stop = 1; }

void high_does(void (*job)())
{
    g_job = job;
    g_high_before = g_high_n;
    pass::set_event(&g_go, 0);
    check(mine() && (!job || g_high->pass.state == PassThread::kWaiting), "a higher thread's event: it ran to its next wait before the call returned");
}
// Once more when it goes wrong: a time slice counts what another program's thread takes of the CPU too, and where it ends in
// the middle of these calls, another order is right. Once in a run at most, so that a fault does not pass by luck
void tries(void (*f)())
{
    const int before = g_wrong;
    for (;;) {
        g_again = !g_tried;
        f();
        if (g_wrong == before || !g_again) break;
        g_wrong = before;
        g_tried++;
        pass::set_base_priority(g_high, 2), pass::set_base_priority(t_me, 0);
        LARGE_INTEGER t = after_ms(1);
        while (g_high_n != g_high_before + 1 || g_high->pass.state != PassThread::kWaiting) { // to where it waits for a job
            if (g_high->pass.object == &g_sig) set_sig();
            pass::delay(false, &t);
        }
    }
    g_again = false;
}
// ... and then has the low one's priority (0), or one below it
void high_waits_at(int priority)
{
    high_does(&wait_for_sig);
    pass::set_base_priority(g_high, priority);
    pass::set_base_priority(g_low, 1); // (a new time slice, so that none ends in the middle)
    pass::set_base_priority(g_low, 0);
}

DWORD WINAPI high_main(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    if (pass::moves()) check(!t_aside && at_the_top(), "a new thread begins on the game's CPU, at the top");
    for (;;) {
        pass::wait_object(&g_go, false, nullptr);
        if (!g_job) break;
        g_job();
        check(mine(), "the high one goes on with the pass");
        InterlockedIncrement(&g_high_n);
    }
    pass::ended(t_me);
    check(!pass::moves() || t_aside, "Windows' part of its end is beside the game's CPU");
    return 0;
}

void calls_that_wake()
{
    high_does(&wait_for_sig);
    pass::set_event(&g_sig, 0);
    check(high_ran(), "set_event");
    high_does(&wait_for_sig);
    pass::pulse_event(&g_sig, 0);
    check(high_ran(), "pulse_event");
    high_does(&wait_for_sig);
    pass::timer_expired(&g_sig);
    check(high_ran(), "timer_expired");
    static HANDLE semaphore, mutant;
    int32_t before;
    check(!handles::create(&semaphore, XOBJ_SEMAPHORE, 0, 1, false, "") && !handles::create(&mutant, XOBJ_MUTANT, 0, 0, true, ""), "two objects");
    high_does([] { check(wait({semaphore}, false, -1) == 0, "its semaphore"); });
    check(!pass::release_semaphore(handles::find(semaphore)->body, 0, 1, before) && high_ran(), "release_semaphore");
    high_does([] {
        int32_t was;
        check(wait({mutant}, false, -1) == 0 && !pass::release_mutant(handles::find(mutant)->body, was), "its mutant");
    });
    check(!pass::release_mutant(handles::find(mutant)->body, before) && high_ran(), "release_mutant");
    for (HANDLE h : {semaphore, mutant}) handles::closed(h), CloseHandle(h);
    g_key_done = false;
    high_does([] { pass::wait_until(&g_key, [](const void *done) { g_key_looks++; return *(const bool *)done; }, &g_key_done); });
    g_key_looks = 0;
    pass::pulse(&g_key, 0);
    check(high_did_not() && g_key_looks == 1, "a pulse before what is waited for: it looked before the call returned, and waits on");
    g_key_done = true;
    pass::pulse(&g_key, 0);
    check(high_ran(), "pulse");
}

void suspend_and_resume()
{
    uint32_t before = 99;
    high_does(&wait_for_sig);
    check(!pass::suspend(g_high, &before) && before == 0 && mine(), "suspend another: this one goes on");
    check(!pass::suspend(g_high, &before) && before == 1, "suspend it again");
    pass::set_event(&g_sig, 0);
    check(high_did_not(), "suspended: its event does not let it run");
    pass::resume(g_high, &before);
    check(before == 2 && high_did_not(), "resumed once of two");
    pass::resume(g_high, &before);
    check(before == 1 && high_ran(), "resumed: it runs before the call returns");
    int n = 0;
    while (n < 200 && !pass::suspend(g_high, nullptr)) n++;
    check(n == 127 && pass::suspend(g_high, nullptr) == (NTSTATUS)0xC000004A, "127 times at most (0x7F)");
    while (n--) pass::resume(g_high, nullptr);
    check(pass::suspend(g_waiter, nullptr) == (NTSTATUS)0xC000004B, "one that has ended");
    const int64_t from = now();
    ask([] {
        while (g_low->pass.state != PassThread::kSuspended) Sleep(1);
        Sleep(20), pass::resume(g_low, nullptr);
    });
    check(!pass::suspend(t_me, &before) && before == 0 && mine() && ms_since(from) > 15, "suspends itself: until it is resumed");
}

void priorities_and_turns()
{
    LARGE_INTEGER none = {};
    high_waits_at(-1);
    pass::set_event(&g_sig, 0);
    check(high_did_not(), "a lower thread's event");
    check(pass::wait_object(&g_never, false, &none) == XSTATUS_TIMEOUT && high_did_not(), "a wait without time gives no turn away");
    int left = t_me->pass.quantum;
    pass::wait_object(&g_never, false, &none);
    check(left - t_me->pass.quantum >= PassRules::kWaitCharge, "... but costs of the time slice");
    left = t_me->pass.quantum;
    pass::wait_satisfied();
    check(left - t_me->pass.quantum >= PassRules::kWaitCharge, "as a host wait that was over at once");
    check(pass::set_base_priority(t_me, -3) == 0 && high_ran(), "below a ready one: that runs before the call returns");
    check(pass::set_base_priority(t_me, 0) == -3, "its priority before");
    pass::set_base_priority(g_high, 2);

    high_waits_at(0);
    pass::set_event(&g_sig, 0);
    check(high_did_not(), "an equal thread's event");
    check(pass::yield() == XSTATUS_SUCCESS && high_ran(), "yield: the equal one runs, then this one");
    check(pass::yield() == 0x40000024 && mine(), "yield with nobody else (STATUS_NO_YIELD_PERFORMED)");
    pass::set_base_priority(g_high, 2);
    high_waits_at(0);
    pass::set_event(&g_sig, 0);
    check(high_did_not(), "an equal thread's event again");
    check(pass::delay(false, &none) == XSTATUS_SUCCESS && high_ran(), "a delay of no time: the equal one runs, then this one");
    pass::set_base_priority(g_high, 2);
    pass::set_boost_off(g_high, true);
    check(g_high->pass.boost_off, "no boost");
    pass::set_boost_off(g_high, false);
    check(!g_high->pass.boost_off, "boost");
}

void at_dispatch_level()
{
    LARGE_INTEGER none = {};
    high_does(&wait_for_sig);
    const uint8_t old = xthread_raise_irql(2);
    pass::set_event(&g_sig, 0);
    check(high_did_not(), "at IRQL 2 nothing takes over");
    pass::check();
    check(high_did_not(), "nor at a call's end");
    check(pass::delay(false, &none) == XSTATUS_SUCCESS && high_did_not(), "nor in a delay of no time");
    check(pass::yield() == 0x40000024 && high_did_not(), "nor by yield");
    {
        pass::HostWork work;
        check(!t_me->pass_host_work && !t_aside, "host work at IRQL 2 stays where it is");
    }
    {
        pass::HostWait disk;
        check(mine() && !t_aside, "and so does a host wait");
    }
    g_stop = 0;
    ask([] { Sleep(20), stop_spin(); });
    game_spin();
    check(high_did_not(), "nor in the game's own code");
    xthread_lower_irql(old);
    check(high_ran(), "lowered: it runs before the call returns");
}

void due_from_outside()
{
    static int seen;
    high_does([] { wait_for_sig(), seen = g_low->pass.base; });
    outside(&set_sig);
    spin(5);
    check(high_did_not(), "a thread in the host's code is not stopped there");
    pass::set_base_priority(t_me, 5);
    check(high_ran() && seen == 8, "the switch that was due comes before the next call's work");
    pass::set_base_priority(t_me, 0);
    high_does(&wait_for_sig);
    outside(&set_sig);
    pass::check();
    check(high_ran(), "or at a call's end");
    // tried in the host's code in vain, and no call after it: tried again
    // half a millisecond later, not only when its time slice ends
    int late = 0;
    for (int i = 0; i < 9; i++) {
        high_does([] { wait_for_sig(), stop_spin(); });
        pass::set_base_priority(t_me, 1), pass::set_base_priority(t_me, 0); // (a new time slice)
        g_stop = 0;
        outside(&set_sig);
        spin(3);
        const int64_t from = now();
        game_spin();
        late += ms_since(from) > 8;
        check(high_ran(), "stopped once it is in the game's code");
    }
    check(late < 5, "and soon");
}

bool g_beside; // the low one was in its host work, or in a host wait, while the high one had its turn
void host_work_and_waits()
{
    void (*const long_turn)() = [] {
        wait_for_sig();
        g_beside = g_low->pass_host_work || g_low->pass.state == PassThread::kWaiting;
        spin(30);
    };
    g_beside = false;
    high_does(long_turn);
    {
        pass::HostWork work;
        outside(&set_sig);
        for (int n = 0; n < 5000 && !g_beside; n++) Sleep(1);
    }
    check(high_ran() && g_beside, "another has its turn beside the host's work, whose end waits for this one's");
    g_beside = false;
    high_does(long_turn);
    {
        pass::HostWait disk(3);
        check(!mine(), "a host wait gives the turn up");
        outside(&set_sig);
        for (int n = 0; n < 5000 && !g_beside; n++) Sleep(1);
    }
    check(high_ran() && g_beside, "and so with a host wait's end");
    pass::set_base_priority(t_me, 1), pass::set_base_priority(t_me, 0);
    { pass::HostWait disk(3); }
    check(t_me->pass.priority == t_me->pass.base + 3, "the wake's increment");
    pass::set_base_priority(t_me, 16), pass::set_base_priority(t_me, 0); // (the boost is gone)
    LARGE_INTEGER t = after_ms(1);
    {
        pass::HostWork work;
        { pass::HostWork inner; }
        check(t_me->pass_host_work && (!pass::moves() || (t_aside && !at_the_top())), "host work in host work: the outer one goes on");
        {
            pass::HostWait disk;
            check(mine(), "a host wait in host work is a part of it");
        }
        check(t_me->pass_host_work, "and leaves it as it was");
        pass::delay(false, &t);
        check(t_me->pass_host_work, "a wait of the game's in it too");
        g_routine_on_cpu = false;
        ask([] { Sleep(10), queue(g_low, &routine_on_cpu); });
        check(pass::wait_object(&g_never, true, nullptr) == XSTATUS_USER_APC, "a routine in an alertable wait in host work");
        check(!pass::moves() || g_routine_on_cpu, "it ran on the game's CPU, at the top");
        check(t_me->pass_host_work && (!pass::moves() || t_aside), "and the work goes on beside it");
    }
    check(mine() && !t_me->pass_host_work && !t_aside, "all over: on the game's CPU with the pass");
    const uint32_t moves = pass::g_moves[pass::kMoveAlertable];
    pass::delay(false, &t);
    check(pass::g_moves[pass::kMoveAlertable] == moves, "a plain wait stays on the game's CPU");
}

void routines_and_times()
{
    LARGE_INTEGER none = {}, t = after_ms(5000);
    g_routines = 0;
    queue(t_me, &routine);
    check(pass::delay(true, &none) == XSTATUS_USER_APC && g_routines == 1, "a routine that is there already, in a delay of no time");
    set_sig();
    queue(t_me, &routine);
    check(pass::wait_object(&g_sig, true, nullptr) == XSTATUS_USER_APC && g_routines == 2, "... comes before a wait that is satisfied");
    check(pass::wait_object(&g_sig, false, &none) == XSTATUS_SUCCESS, "which keeps its signal");
    int64_t from = now();
    ask([] { Sleep(10), queue(g_low, &routine); });
    check(pass::delay(true, &t) == XSTATUS_USER_APC && g_routines == 3 && ms_since(from) < 2000, "a routine ends an alertable delay");
    from = now();
    t.QuadPart = ktime_now_100ns() + 300000;
    pass::delay(false, &t);
    check(ms_since(from) > 25 && ms_since(from) < 1000, "a delay until a time of day");
    t.QuadPart = ktime_now_100ns() - 300000;
    from = now();
    check(pass::wait_object(&g_never, false, &t) == XSTATUS_TIMEOUT && ms_since(from) < 1000, "a time that is over");
    void *context = &t;
    check(!pass::apc_routine(nullptr, context) && context == &t, "no routine stays none");
    pass::apc_not_queued((void *)&routine, context); // (not one of apc_routine's: left alone)
}

double g_short_waits;
void (*g_short_wait)(const LARGE_INTEGER *);
// Each kind alone: the clock, told of one kind's time, would be early for the other's too
void punctual_beside_a_spinning_thread(void (*wait)(const LARGE_INTEGER *), const char *what)
{
    g_short_wait = wait;
    for (int tries = 0; tries < 3; tries++) { // (late: a full machine can do that)
        g_stop = 0;
        high_does([] {
            wait_for_sig();
            LARGE_INTEGER t = after_ms(1);
            const int64_t from = now();
            for (int i = 0; i < 40; i++) g_short_wait(&t);
            g_short_waits = ms_since(from);
            stop_spin();
        });
        ask(&set_sig);
        game_spin();
        while (!high_ran()) pass::check();
        if (g_short_waits < 200) return;
    }
    printf("  40 times 1 ms beside a spinning thread: %.0f ms\n", g_short_waits);
    check(false, what);
}

int g_turns;
XKEVENT g_go_on = event();
void time_slices()
{
    for (int tries = 0; tries < 3; tries++) {
        high_does([] { wait_for_sig(), game_spin(); });
        pass::set_base_priority(g_high, 0);
        g_stop = 0;
        // first nobody runs for longer than a time slice: the clock sleeps, and must hear of the one that runs then
        ask([] {
            while (g_low->pass.state != PassThread::kWaiting) Sleep(0);
            Sleep(50);
            set_sig();
            pass::set_event(&g_go_on, 0);
            g_turns = 0;
            bool low = g_low->pass.state == PassThread::kRunning;
            for (const uint64_t from = GetTickCount64(); GetTickCount64() - from < 400;) {
                const auto state = g_low->pass.state;
                if (low != (state == PassThread::kRunning)) low = !low, g_turns++;
                Sleep(0);
            }
            stop_spin();
        });
        pass::wait_object(&g_go_on, false, nullptr);
        game_spin();
        while (g_outside) pass::check();
        LARGE_INTEGER t = after_ms(5);
        while (!high_ran()) pass::delay(false, &t);
        pass::set_base_priority(g_high, 2);
        if (g_turns >= 10 && g_turns <= 24) return; // 20 ms each
    }
    printf("  %d turns in 400 ms\n", g_turns);
    check(false, "two equal threads that make no call take turns of 20 ms");
}

DWORD WINAPI low_main(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    calls_that_wake();
    suspend_and_resume();
    tries(&priorities_and_turns);
    at_dispatch_level();
    due_from_outside();
    tries(&host_work_and_waits);
    routines_and_times();
    punctual_beside_a_spinning_thread([](const LARGE_INTEGER *t) { pass::delay(false, t); },
                                      "short delays end in time beside a thread that spins (not at the end of its time slice)");
    punctual_beside_a_spinning_thread([](const LARGE_INTEGER *t) { pass::wait_object(&g_never, false, t); },
                                      "... and short waits for an object");
    time_slices();
    high_does(nullptr);
    pass::ended(t_me);
    return 0;
}

void the_calls()
{
    HANDLE h[2] = {game_thread(high_main, "high", 2, 0), game_thread(low_main, "low", 0, 0)};
    g_high = *(g_threads.end() - 2), g_low = g_threads.back();
    BOOL off = FALSE;
    if (pass::moves() && !interrupt_level_above())
        check(GetThreadPriorityBoost(g_low->host_handle, &off) && off, "no boost of Windows' up to the interrupts' level");
    pass::resume(g_high, nullptr);
    pass::resume(g_low, nullptr);
    const uint64_t from = GetTickCount64();
    while (WaitForMultipleObjects(2, h, TRUE, 0) != WAIT_OBJECT_0 && GetTickCount64() - from < 20000) {
        if (void *f = g_outside) ((void (*)())f)(), InterlockedExchangePointer(&g_outside, nullptr);
        else Sleep(0);
    }
    if (WaitForMultipleObjects(2, h, TRUE, 0) != WAIT_OBJECT_0) stands_still("the calls all return");
}

// 8. A thread of the port's makes the same calls while none of the game's runs: none of them gives or takes a turn
void calls_of_the_ports()
{
    XThread port, low;
    t_me = &port;
    LARGE_INTEGER none = {};
    check(pass::wait_object(&g_never, false, &none) == XSTATUS_TIMEOUT, "a wait without time of the port's");
    check(pass::delay(false, &none) == XSTATUS_SUCCESS, "a delay of no time of the port's");
    pass::wait_satisfied();
    {
        pass::HostWork work;
        pass::HostWait disk;
        check(!t_aside && !port.pass_host_work, "the port's host work is where it is");
    }
    low.pass.foreign = false;
    low.pass_low = true;
    if (pass::moves()) {
        check(pass::level(&port, 5) == 5, "the port's own keep their level");
        check(pass::level(&low, THREAD_PRIORITY_IDLE) == THREAD_PRIORITY_NORMAL, "the game's in host work are not below the normal one");
    }
    t_me = nullptr;
}

DWORD WINAPI thread_main(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    t_me == g_waiter ? waiter() : holder();
    pass::ended(t_me);
    return 0;
}

} // namespace

int main(int argc, char **argv)
{
    g_cfg.pass_game_levels = argc > 1 && !strcmp(argv[1], "--pass-game-levels");
    g_level_above = !(argc > 1 && !strcmp(argv[1], "--no-level-above"));
    // One of these tests at a time on a CPU (two builds at once): each one's thread at the top is for the others a busy one at
    // TIME_CRITICAL, against which nothing helps (docs/49 §12.17), and the times below ("soon") then fail with --no-level-above
    WaitForSingleObject(CreateMutexW(nullptr, FALSE, (L"pass_host_test_cpu_" + std::to_wstring(g_game_cpu)).c_str()), INFINITE);
    if (!handles::start() || !pass::start()) return puts("pass host test: the scheduler did not start"), 1;
    HANDLE h[2];
    for (int i = 0; i < 2; i++) {
        auto *t = new XThread();
        sprintf_s(t->name, "%s", i ? "holder" : "waiter");
        g_threads.push_back(t);
        h[i] = CreateThread(nullptr, 0, thread_main, t, CREATE_SUSPENDED, &t->host_tid);
        t->host_handle = h[i];
        SetThreadAffinityMask(h[i], 1);
        SetThreadPriority(h[i], i ? THREAD_PRIORITY_TIME_CRITICAL : THREAD_PRIORITY_NORMAL);
        SetThreadPriorityBoost(h[i], TRUE); // (else a wait's end can lift the waiter to the holder's level)
    }
    g_waiter = g_threads[0];
    for (XThread *t : g_threads) pass::created(t, true);
    pass::set_base_priority(g_waiter, 1); // above the holder by the console's rules
    pass::resume(g_waiter, nullptr);
    while (g_waiter->pass.state != PassThread::kWaiting) Sleep(1);
    pass::resume(g_threads[1], nullptr);
    if (WaitForMultipleObjects(2, h, TRUE, 20000) != WAIT_OBJECT_0) stands_still("both threads end");
    auto *game = new XThread(), *irq = new XThread(); // (irq: not made by the game, a stand-in)
    sprintf_s(game->name, "raiser");
    sprintf_s(irq->name, "stand-in");
    g_threads.push_back(game);
    HANDLE r[2] = {CreateThread(nullptr, 0, raiser, game, CREATE_SUSPENDED, &game->host_tid),
                   CreateThread(nullptr, 0, stand_in, irq, CREATE_SUSPENDED, &irq->host_tid)};
    game->host_handle = r[0], irq->host_handle = r[1];
    for (HANDLE x : r) SetThreadAffinityMask(x, 1);
    pass::created(game, true);
    ResumeThread(r[1]);
    pass::resume(game, nullptr);
    if (WaitForMultipleObjects(2, r, TRUE, 20000) != WAIT_OBJECT_0) stands_still("the stand-in and the game thread that raises both go on");
    routines_in_host_work();
    the_calls();
    calls_of_the_ports();
    if (pass::moves()) check(beside_a_spinning_thread() || beside_a_spinning_thread() || beside_a_spinning_thread(), "it has the pass soon");
    printf("pass host test %s: %d wrong%s\n", argc > 1 ? argv[1] : "", g_wrong, g_tried ? ", 1 tried again" : "");
    return g_wrong != 0;
}
