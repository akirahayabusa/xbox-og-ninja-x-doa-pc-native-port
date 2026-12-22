// The pass scheduler's host side (kernel/pass.cpp) with real threads and no game: a file's completion routine that comes
// while its thread waits (docs/49 §12.6), also in a host wait beside the game's CPU (§12.14), the objects a program has
// handles of (kernel/handles.h, §12.7), and a wait of an interrupt's stand-in while a game thread raises the IRQL (irql.cpp,
// §12.13). Run by every build.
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
bool in_xbe_image(uint32_t) { return false; }
void game_cpu::leave() { SetThreadAffinityMask(GetCurrentThread(), 2); }
static thread_local bool t_aside; // where the thread is: beside the game's CPU, or on it (these say so, and move nothing)
void game_cpu::step_aside() { t_aside = true; }
void game_cpu::come_back() { t_aside = false; }
DWORD_PTR game_cpu::host_mask() { return 2; }
uint32_t game_cpu::thread_affinity(HANDLE) { return 0; } // (--pass-trace only: the host threads that may use the game's CPU)
std::string game_cpu::thread_name(DWORD, bool *game)
{
    *game = false;
    return "host thread";
}
void xthread_set_irql_slot(uint8_t) {}
void lend_priority(XThread *, Lent) {}
void give_back_priority(XThread *, Lent) {}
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
void check(bool ok, const char *what)
{
    if (!ok) g_wrong++, printf("  WRONG: %s\n", what);
}

XKEVENT event() { return {{XOBJ_EVENT_SYNCHRONIZATION}}; }
XKEVENT g_first = event(), g_never = event(), g_third = event();
XThread *g_waiter;
volatile bool g_in_routine_wait;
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
void __stdcall routine_on_cpu(void *, void *, uint32_t) { g_routine_on_cpu = !t_aside; }
void __stdcall routine_that_waits(void *, void *, uint32_t)
{
    g_routines++;
    pass::HostWait disk; // as an open of a file
    Sleep(5);
}

void queue(void(__stdcall *r)(void *, void *, uint32_t)) // as Windows does when a read of the waiter's ends
{
    void *context = nullptr;
    void *entry = pass::apc_routine((void *)r, context);
    static const auto to = (NTSTATUS(__stdcall *)(HANDLE, void *, void *, void *, void *))GetProcAddress(
        GetModuleHandleW(L"ntdll.dll"), "NtQueueApcThread");
    to(g_waiter->host_handle, entry, context, nullptr, nullptr);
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
    h_pipe = CreateNamedPipeW(L"\\\\.\\pipe\\pass_host_test", PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, 0, 1, 64, 64, 0, nullptr);
    h_write = CreateFileW(L"\\\\.\\pipe\\pass_host_test", GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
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
    check(wait({h_event}, false, -1) == 0 && byte == 'x', "and sets its event when it is done");
    {
        handles::IoEvent done(h_event);
        done.returned((NTSTATUS)0xC0000011);
    }
    check(wait({h_event}, false, 0) == XSTATUS_TIMEOUT, "a read that fails at once does not");
    // a mutant its owner leaves by ending
    check(wait({h_mutant}, false, 0) == XSTATUS_TIMEOUT, "the holder's mutant");
    check(wait({h_mutant}, false, -1) == 0x80, "left by the holder's end");
    int32_t before;
    check(!pass::release_mutant(handles::find(h_mutant)->body, before) && before == 0, "released");
    check(wait({h_mutant}, false, 0) == 0, "taken again");
    handles::closed(h_mutant); // with its owner still there
    check(g_waiter->pass.mutants.empty(), "a mutant that is gone has no owner");
}

void holder_handles()
{
    LARGE_INTEGER t;
    t.QuadPart = -200000;
    auto body = [](HANDLE h) { return handles::find(h)->body; };
    int32_t before;
    check(!handles::create(&h_mutant, XOBJ_MUTANT, 0, 0, true, ""), "a mutant with an owner");
    pass::release_semaphore(body(h_semaphore), 1, 1, before);
    pass::set_event(body(h_event), 1);
    pass::set_event(body(h_all), 1);
    pass::delay(false, &t);
    ResumeThread(h_done); // it ends
    pass::delay(false, &t);
    t.QuadPart = -1000000;
    pass::delay(false, &t);
    DWORD n;
    WriteFile(h_write, "x", 1, &n, nullptr);
    pass::delay(false, &t);
}

void waiter()
{
    // 1. The routine and the signal both come before this thread has the CPU
    NTSTATUS s = pass::wait_object(&g_first, true, nullptr);
    check(g_routines == 1, "the routine has run once");
    check(s == XSTATUS_SUCCESS, "the wait ended by the signal says so");
    LARGE_INTEGER left;
    left.QuadPart = -2000000; // 200 ms
    const uint64_t from = GetTickCount64();
    s = pass::wait_object(&g_never, false, &left);
    check(s == XSTATUS_TIMEOUT, "the next wait runs into its time");
    check(GetTickCount64() - from >= 150, "the next wait lasts: no go is left over from the wait before");
    // 2. A routine that waits itself, in a wait that nothing else ends
    s = pass::wait_object(&g_third, true, nullptr);
    check(g_routines == 2, "the second routine has run");
    check(s == XSTATUS_USER_APC, "the wait still tells of the routine after it waited itself");
    // 3. A routine that comes in a host wait beside the game's CPU: it runs on it, and the rest of the wait is beside it
    check(!t_aside, "on the game's CPU with the pass");
    {
        pass::HostWait disk;
        check(t_aside, "beside it in a host wait");
        InterlockedExchange(&g_in_host_wait, 1);
        check(SleepEx(5000, TRUE) == WAIT_IO_COMPLETION, "the routine came in the host wait");
        check(g_routine_on_cpu, "the routine ran on the game's CPU");
        check(t_aside, "beside it again after the routine, in its wait");
    }
    check(!t_aside, "back on the game's CPU after the host wait");
    waiter_handles();
}

void holder()
{
    queue(&routine);
    spin(20);                       // Windows has woken the waiter for it, which has no CPU
    pass::set_event(&g_first, 0);   // the pass goes to it
    spin(100);                      // (it waits again: this thread goes on, alone)
    LARGE_INTEGER left;
    left.QuadPart = -4000000;
    pass::delay(false, &left);      // past the waiter's 200 ms
    queue(&routine_that_waits);
    left.QuadPart = -1000000;
    pass::delay(false, &left);
    left.QuadPart = -10000;
    while (!g_in_host_wait) pass::delay(false, &left);
    queue(&routine_on_cpu);
    left.QuadPart = -1000000;
    pass::delay(false, &left);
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

DWORD WINAPI thread_main(void *p)
{
    t_me = (XThread *)p;
    pass::wait_first(t_me);
    t_me == g_waiter ? waiter() : holder();
    pass::ended(t_me);
    return 0;
}

} // namespace

int main()
{
    if (!pass::start()) return puts("pass host test: the scheduler did not start"), 1;
    HANDLE h[2];
    for (int i = 0; i < 2; i++) {
        auto *t = new XThread();
        sprintf_s(t->name, "%s", i ? "holder" : "waiter");
        g_threads.push_back(t);
        h[i] = CreateThread(nullptr, 0, thread_main, t, CREATE_SUSPENDED, &t->host_tid);
        t->host_handle = h[i];
        SetThreadAffinityMask(h[i], 1);
        SetThreadPriority(h[i], i ? THREAD_PRIORITY_HIGHEST : THREAD_PRIORITY_NORMAL);
    }
    g_waiter = g_threads[0];
    for (XThread *t : g_threads) pass::created(t, true);
    pass::set_base_priority(g_waiter, 1); // above the holder by the console's rules
    pass::resume(g_waiter, nullptr);
    while (g_waiter->pass.state != PassThread::kWaiting) Sleep(1);
    pass::resume(g_threads[1], nullptr);
    check(WaitForMultipleObjects(2, h, TRUE, 10000) == WAIT_OBJECT_0, "both threads end");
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
    if (WaitForMultipleObjects(2, r, TRUE, 5000) != WAIT_OBJECT_0) {
        check(false, "the stand-in and the game thread that raises both go on (they stood still)");
        printf("pass host test: %d wrong\n", g_wrong);
        fflush(stdout);
        ExitProcess(1); // (two threads stand still, one in the IRQL lock)
    }
    printf("pass host test: %d wrong\n", g_wrong);
    return g_wrong != 0;
}
