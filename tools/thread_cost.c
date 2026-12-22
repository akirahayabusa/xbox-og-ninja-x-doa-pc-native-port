// What Windows' scheduler does and costs where the pass scheduler counts on it (project/docs/49 12.14, 12.15). Prints:
//  1  the multimedia scheduler: the priority a thread has at once after its registration, and what it costs
//  2  what a change of CPU and a change of level cost
//  3  priority boosts: the highest priority a woken thread reads
//  4  a lock whose owner is low, a waiter at the top and a busy thread between them, all on one CPU
//  5  CPU sets: do they reach threads that exist, the thread pool's too, and leave pinned ones where they are
// i686-w64-mingw32-clang -O1 thread_cost.c -lavrt -o thread_cost.exe     (about 40 s; use a quiet machine)
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <avrt.h>
#include <stdio.h>
#include <stdlib.h>

typedef LONG(NTAPI *QueryThread)(HANDLE, int, void *, ULONG, ULONG *);
static QueryThread g_query;

static int priority_now(void)
{
    struct {
        LONG status;
        void *teb, *process, *thread;
        ULONG_PTR affinity;
        LONG priority, base;
    } info = {0};
    g_query(GetCurrentThread(), 0 /* ThreadBasicInformation */, &info, sizeof info, NULL);
    return info.priority;
}

static double now_us(void)
{
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return t.QuadPart * 1e6 / f.QuadPart;
}

static void multimedia(void)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    printf("multimedia: time critical is %d\n", priority_now());
    for (int i = 0; i < 3; i++) {
        DWORD task = 0;
        double t = now_us();
        HANDLE h = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
        double set = now_us() - t;
        int at_once = priority_now();
        Sleep(50);
        int later = priority_now();
        t = now_us();
        if (h) AvRevertMmThreadCharacteristics(h);
        printf("multimedia: registered in %.1f us: %d at once, %d after 50 ms; reverted in %.1f us: %d\n", set, at_once, later,
               now_us() - t, priority_now());
    }
}

static void changes(DWORD_PTR cpus, DWORD_PTR one)
{
    const int n = 20000;
    double t = now_us();
    for (int i = 0; i < n; i++) {
        SetThreadAffinityMask(GetCurrentThread(), one);
        SetThreadAffinityMask(GetCurrentThread(), cpus & ~one);
    }
    printf("changes: to another CPU and back %.2f us\n", (now_us() - t) / n);
    SetThreadAffinityMask(GetCurrentThread(), cpus);
    t = now_us();
    for (int i = 0; i < n; i++) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    }
    printf("changes: level down and up %.2f us\n", (now_us() - t) / n);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
}

static HANDLE g_wake, g_seen;
static volatile LONG g_quit;
static int g_highest;

static DWORD WINAPI woken(void *unused)
{
    for (;;) {
        WaitForSingleObject(g_wake, INFINITE);
        if (g_quit) return 0;
        int p = priority_now();
        if (p > g_highest) g_highest = p;
        SetEvent(g_seen);
    }
}

static void boosts(void)
{
    static const int level[] = {0, 1, 2, 15};
    for (int l = 0; l < 4; l++)
        for (int off = 0; off < 2; off++) {
            g_highest = 0;
            g_quit = 0;
            HANDLE h = CreateThread(NULL, 0, woken, NULL, 0, NULL);
            SetThreadPriority(h, level[l]);
            SetThreadPriorityBoost(h, off);
            for (int i = 0; i < 100; i++) {
                SetEvent(g_wake);
                WaitForSingleObject(g_seen, 1000);
            }
            printf("boosts %s: level %d, highest seen %d\n", off ? "off" : "on", level[l], g_highest);
            g_quit = 1;
            SetEvent(g_wake);
            WaitForSingleObject(h, 1000);
            CloseHandle(h);
        }
}

static CRITICAL_SECTION g_section;
static SRWLOCK g_srw = SRWLOCK_INIT;
static int g_kind; // 0: the critical section, 1: the SRW lock
static HANDLE g_held;
static volatile LONG g_stop;
static double g_took;

static void take(void) { g_kind ? AcquireSRWLockExclusive(&g_srw) : EnterCriticalSection(&g_section); }
static void give(void) { g_kind ? ReleaseSRWLockExclusive(&g_srw) : LeaveCriticalSection(&g_section); }

static DWORD WINAPI owner(void *unused)
{
    take();
    SetEvent(g_held);
    ULONG64 from, at; // about 1 ms of running, however long that takes
    QueryThreadCycleTime(GetCurrentThread(), &from);
    do QueryThreadCycleTime(GetCurrentThread(), &at);
    while (at - from < 2000000);
    give();
    return 0;
}

static DWORD WINAPI busy(void *unused)
{
    while (!g_stop) {}
    return 0;
}

static DWORD WINAPI waiter(void *unused)
{
    double t = now_us();
    take();
    g_took = (now_us() - t) / 1000;
    give();
    return 0;
}

static void inversion(DWORD_PTR cpu)
{
    for (int i = 0; i < 16; i++) {
        const int low = i & 1 ? THREAD_PRIORITY_NORMAL : THREAD_PRIORITY_LOWEST, off = i >> 1 & 1,
                  between = i >> 2 & 1 ? THREAD_PRIORITY_HIGHEST : THREAD_PRIORITY_NORMAL;
        g_kind = i >> 3;
        g_stop = 0;
        ResetEvent(g_held);
        HANDLE t[3] = {CreateThread(NULL, 0, owner, NULL, CREATE_SUSPENDED, NULL), CreateThread(NULL, 0, busy, NULL, CREATE_SUSPENDED, NULL),
                       CreateThread(NULL, 0, waiter, NULL, CREATE_SUSPENDED, NULL)};
        for (int k = 0; k < 3; k++) SetThreadAffinityMask(t[k], cpu);
        SetThreadPriority(t[0], low);
        SetThreadPriorityBoost(t[0], off);
        SetThreadPriority(t[1], between);
        SetThreadPriority(t[2], THREAD_PRIORITY_TIME_CRITICAL);
        ResumeThread(t[0]);
        WaitForSingleObject(g_held, 1000);
        ResumeThread(t[1]);
        ResumeThread(t[2]);
        const BOOL late = WaitForSingleObject(t[2], 6000) != WAIT_OBJECT_0;
        g_stop = 1;
        WaitForMultipleObjects(3, t, TRUE, 5000);
        for (int k = 0; k < 3; k++) CloseHandle(t[k]);
        printf("lock (%s): owner %d, its boosts %s, busy thread %d: the top one had it after %.2f ms%s\n",
               g_kind ? "SRW" : "critical section", low, off ? "off" : "on", between, g_took, late ? " (over 6 s: the busy one ended)" : "");
    }
}

static volatile LONG g_on[64], g_run;
static volatile LONG g_elsewhere;

static DWORD WINAPI spin(void *unused)
{
    while (g_run) InterlockedIncrement(&g_on[GetCurrentProcessorNumber() & 63]);
    return 0;
}

static void CALLBACK spin_in_pool(PTP_CALLBACK_INSTANCE instance, void *unused) { spin(NULL); }

static DWORD WINAPI pinned(void *cpu)
{
    while (g_run)
        if (((DWORD_PTR)1 << GetCurrentProcessorNumber()) != (DWORD_PTR)cpu) InterlockedIncrement(&g_elsewhere);
    return 0;
}

static void share(const char *when, int cpu)
{
    for (int i = 0; i < 64; i++) g_on[i] = 0;
    Sleep(300);
    double all = 0;
    for (int i = 0; i < 64; i++) all += g_on[i];
    printf("sets: %s: %.1f%% of the free threads' looks on that CPU\n", when, all ? g_on[cpu] * 100 / all : 0.0);
}

static void sets(int cpu, int count)
{
    g_run = 1;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    for (int i = 0; i < count; i++) CloseHandle(CreateThread(NULL, 0, spin, NULL, 0, NULL));
    for (int i = 0; i < 4; i++) TrySubmitThreadpoolCallback(spin_in_pool, NULL, NULL);
    HANDLE h = CreateThread(NULL, 0, pinned, (void *)((DWORD_PTR)1 << cpu), CREATE_SUSPENDED, NULL);
    SetThreadAffinityMask(h, (DWORD_PTR)1 << cpu);
    ResumeThread(h);
    share("before", cpu);
    ULONG size = 0, n = 0, ids[256];
    GetSystemCpuSetInformation(NULL, 0, &size, GetCurrentProcess(), 0);
    BYTE *info = malloc(size);
    if (!info || !GetSystemCpuSetInformation((void *)info, size, &size, GetCurrentProcess(), 0)) return;
    for (ULONG at = 0; at < size && n < 256;) {
        SYSTEM_CPU_SET_INFORMATION *s = (void *)(info + at);
        if (s->CpuSet.LogicalProcessorIndex != cpu) ids[n++] = s->CpuSet.Id;
        at += s->Size;
    }
    printf("sets: SetProcessDefaultCpuSets with all but that CPU: %d\n", SetProcessDefaultCpuSets(GetCurrentProcess(), ids, n));
    share("after, threads that existed", cpu);
    for (int i = 0; i < count; i++) CloseHandle(CreateThread(NULL, 0, spin, NULL, 0, NULL));
    share("after, with new threads", cpu);
    printf("sets: the pinned thread was elsewhere %ld times\n", g_elsewhere);
    g_run = 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    g_query = (QueryThread)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    g_wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    g_seen = CreateEventW(NULL, FALSE, FALSE, NULL);
    g_held = CreateEventW(NULL, TRUE, FALSE, NULL);
    InitializeCriticalSection(&g_section);
    DWORD_PTR cpus, system;
    GetProcessAffinityMask(GetCurrentProcess(), &cpus, &system);
    int cpu = 0, count = 0;
    for (int i = 0; i < (int)(8 * sizeof cpus); i++)
        if (cpus >> i & 1 && ++count <= 5) cpu = i; // the fifth, or the last of fewer
    multimedia();
    changes(cpus, (DWORD_PTR)1 << cpu);
    boosts();
    inversion((DWORD_PTR)1 << cpu);
    sets(cpu, count);
    return 0;
}
