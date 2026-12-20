// The first-call gate of d3d/thunk.cpp (dispatch.h HleImpl::static_only) against the plain thunk, alone: run by every
// build (loader CMakeLists.txt thunk_test; a failure fails it). One replacement is called through a thunk without the
// mark and through one with it, twice each: the gated calls log one line in all, and return the same value, leave the
// same XMM0-7, ecx and edx and the same stack as the plain ones; and threads making a gate's first call at once log it
// once and all get the replacement. A gate that never lets go (its stub calling itself) fails on a time limit.
#include "d3d/thunk.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

static int g_failed;
static volatile LONG g_lines;
static char g_last[4096];
static bool g_log_clobbers; // the log writes all of XMM0-7, as a vsnprintf, memcpy or file write may

void logf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    InterlockedIncrement(&g_lines);
    if (g_log_clobbers) {
        static const float junk[4] = {-1.0f, -2.0f, -3.0f, -4.0f};
        __asm {
            movups xmm0, [junk]
            movups xmm1, xmm0
            movups xmm2, xmm0
            movups xmm3, xmm0
            movups xmm4, xmm0
            movups xmm5, xmm0
            movups xmm6, xmm0
            movups xmm7, xmm0
        }
    }
}
extern "C" void __cdecl game_load_span_enter() {}
extern "C" void __cdecl game_load_span_leave() {}

static void check(const char *what, long got, long want)
{
    if (got != want) g_failed++;
    printf("%s  %s: %ld%s\n", got == want ? "ok  " : "FAIL", what, got, got == want ? "" : " (wrong)");
}

// The replacement: a register parameter (as LTCG's) and two on the stack; it uses the SSE registers, as compiled C++
// may, which the thunk must give back as they were.
static uint32_t __stdcall replacement(uint32_t in_eax, uint32_t a, uint32_t b)
{
    volatile float f[4] = {1.5f, 2.5f, (float)a, (float)b};
    __asm {
        movups xmm0, [f]
        movups xmm3, xmm0
        mulps xmm3, xmm0
        movups xmm7, xmm3
    }
    return in_eax * 1000 + a * 10 + b + (uint32_t)f[0];
}

struct After {
    uint32_t ret, ecx, edx, esp_delta;
    uint8_t xmm[8][16];
};

// Calls thunk(eax = 7, stack 3, 4) as a game would, with XMM0-7, ecx and edx set to a pattern, and keeps what is left.
static After call(void *thunk)
{
    alignas(16) static uint8_t pattern[8][16];
    for (int r = 0; r < 8; r++)
        for (int i = 0; i < 16; i++) pattern[r][i] = (uint8_t)(r * 16 + i + 1);
    After out = {};
    uint8_t *x = &out.xmm[0][0];
    uint32_t result, ecx_after, edx_after, esp_before, esp_after;
    __asm {
        lea eax, pattern
        movups xmm0, [eax]
        movups xmm1, [eax + 16]
        movups xmm2, [eax + 32]
        movups xmm3, [eax + 48]
        movups xmm4, [eax + 64]
        movups xmm5, [eax + 80]
        movups xmm6, [eax + 96]
        movups xmm7, [eax + 112]
        mov esp_before, esp
        push 4
        push 3
        mov ecx, 0x11111111
        mov edx, 0x22222222
        mov eax, 7
        call thunk
        mov esp_after, esp
        mov result, eax
        mov ecx_after, ecx
        mov edx_after, edx
        mov eax, x
        movups [eax], xmm0
        movups [eax + 16], xmm1
        movups [eax + 32], xmm2
        movups [eax + 48], xmm3
        movups [eax + 64], xmm4
        movups [eax + 80], xmm5
        movups [eax + 96], xmm6
        movups [eax + 112], xmm7
    }
    out.ret = result;
    out.ecx = ecx_after;
    out.edx = edx_after;
    out.esp_delta = esp_before - esp_after;
    return out;
}

static void same(const char *what, const After &got, const After &want)
{
    char line[128];
    snprintf(line, sizeof line, "%s: the return value", what);
    check(line, (long)got.ret, (long)want.ret);
    snprintf(line, sizeof line, "%s: ecx, edx kept", what);
    check(line, got.ecx == 0x11111111 && got.edx == 0x22222222, 1);
    snprintf(line, sizeof line, "%s: the stack as before the call (ret 8)", what);
    check(line, (long)got.esp_delta, 0);
    snprintf(line, sizeof line, "%s: XMM0-7 as the plain thunk leaves them", what);
    check(line, memcmp(got.xmm, want.xmm, sizeof got.xmm) == 0, 1);
}

static void *g_race_thunk;
static volatile LONG g_race_ready, g_race_go, g_race_wrong;

// Until v is want: spinning, so that the threads start together, and after a while giving the processor away, as with
// fewer processors than threads the one waited for may have none.
static void wait_for(const volatile LONG &v, LONG want)
{
    for (int spins = 0; v != want; spins++) {
        if (spins < 2000) YieldProcessor();
        else Sleep(0);
    }
}

static DWORD WINAPI racer(void *)
{
    for (int round = 1; round <= 200; round++) {
        InterlockedIncrement(&g_race_ready);
        wait_for(g_race_go, round);
        if (call(g_race_thunk).ret != 7035) InterlockedIncrement(&g_race_wrong);
    }
    return 0;
}

static int body()
{
    using namespace xd3d;
    Hle plain{0x1000, "TestFunction", (void *)&replacement, "eax s s", true};
    Hle marked = plain;
    marked.static_only = "tests/thunk_test.cpp";
    void *t_plain = make_thunk(plain, false), *t_marked = make_thunk(marked, false);
    check("both thunks made", t_plain && t_marked, 1);
    if (!t_plain || !t_marked) return 1;

    const After want = call(t_plain);
    check("the plain thunk: 7 * 1000 + 3 * 10 + 4 + 1", (long)want.ret, 7035);
    check("the plain thunk logs nothing", g_lines, 0);
    bool kept = true; // the replacement writes XMM0, 3 and 7; the thunk gives all eight back as the caller had them
    for (int r = 0; r < 8; r++)
        for (int i = 0; i < 16; i++) kept &= want.xmm[r][i] == (uint8_t)(r * 16 + i + 1);
    check("the plain thunk gives back XMM0-7 as the caller had them", kept, 1);
    const After again = call(t_plain);
    same("the plain thunk, second call", again, want);

    const After first = call(t_marked);
    same("the marked thunk, first call", first, want);
    check("its first call logs one line", g_lines, 1);
    check("the line names the function and where it was checked",
          strstr(g_last, "first call of TestFunction") && strstr(g_last, "statically checked only, tests/thunk_test.cpp"), 1);
    const After second = call(t_marked);
    same("the marked thunk, second call", second, want);
    check("its second call logs nothing more", g_lines, 1);

    // 8 threads at once on a new gate, 200 times: each gate's first call logged once, every call right
    const int kThreads = 8;
    HANDLE threads[kThreads];
    for (int t = 0; t < kThreads; t++) threads[t] = CreateThread(nullptr, 0, racer, nullptr, 0, nullptr);
    for (int round = 1; round <= 200; round++) {
        wait_for(g_race_ready, round * kThreads); // first: until then a thread may still be taking the last round's gate
        g_race_thunk = make_thunk(marked, false);
        InterlockedExchange(&g_race_go, round);
    }
    WaitForMultipleObjects(kThreads, threads, TRUE, INFINITE);
    check("200 gates called by 8 threads at once: one line each", g_lines - 1, 200);
    check("and every call got the replacement's value", g_race_wrong, 0);

    // The log may use any XMM register (it is ordinary C++); the thunk keeps XMM0-7 around the gate's stub as around
    // the replacement, so the caller still gets its own back. A name and a reason longer than 256 bytes each come out whole.
    static char long_name[301], long_where[301];
    memset(long_name, 'N', 300), memset(long_where, 'W', 300);
    Hle loud = plain;
    loud.name = long_name, loud.static_only = long_where;
    void *t_loud = make_thunk(loud, false);
    g_log_clobbers = true;
    const LONG before = g_lines;
    const After first_loud = call(t_loud);
    same("a marked thunk whose log writes XMM0-7, first call", first_loud, want);
    check("its first call logs one line", g_lines - before, 1);
    char expect[700];
    snprintf(expect, sizeof expect, "first call of %s (statically checked only, %s)", long_name, long_where);
    check("a 300-byte name and a 300-byte reason come out whole", strstr(g_last, expect) != nullptr, 1);
    same("that thunk, second call", call(t_loud), want);
    g_log_clobbers = false;
    return 0;
}

static DWORD WINAPI run(void *) { return (DWORD)body(); }

int main()
{
    HANDLE t = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
    if (WaitForSingleObject(t, 20000) != WAIT_OBJECT_0) {
        printf("FAIL  the calls did not end within 20 s (a gate that never lets go)\nthunk_test: FAILED\n");
        fflush(stdout);
        ExitProcess(1);
    }
    DWORD code = 0;
    GetExitCodeThread(t, &code);
    if (code) return (int)code;
    printf("%s\n", g_failed ? "thunk_test: FAILED" : "thunk_test: all passed");
    return g_failed ? 1 : 0;
}
