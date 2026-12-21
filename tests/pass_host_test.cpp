// The pass scheduler's host side (kernel/pass.cpp) with real threads and no game: a file's completion routine that comes
// while its thread waits (docs/49 §12.6). Run by every build.
//
// Both threads are on one CPU, and the one that has the pass is Windows' higher one there: what is a rare moment in a game
// (Windows has ended the wait for the routine, but its thread has no CPU yet, and the pass comes to it) is sure here.
#include "common.h"
#include "d3d/thunk.h"
#include "game_cpu.h"
#include "image.h"
#include "kernel/kexports.h"
#include "kernel/pass.h"
#include "xthread.h"

#include <cstdarg>
#include <cstdio>

// What pass.cpp takes from the rest of the runtime
Config g_cfg;
DWORD_PTR g_game_cpu = 1;
static thread_local XThread *t_me;
static std::vector<XThread *> g_threads;
XThread *xthread_current() { return t_me; }
XThread *xthread_current_or_null() { return t_me; }
std::vector<XThread *> xthread_all() { return g_threads; }
bool in_xbe_image(uint32_t) { return false; }
void game_cpu::leave() { SetThreadAffinityMask(GetCurrentThread(), 2); }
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
    if (!pass::start({})) return puts("pass host test: the scheduler did not start"), 1;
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
    printf("pass host test: %d wrong\n", g_wrong);
    return g_wrong != 0;
}
