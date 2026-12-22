#include "game_cpu.h"

#include "common.h"
#include "xthread.h"

#include <string>
#include <vector>

namespace game_cpu {
void bind_game_thread()
{
    if (DWORD_PTR m = g_game_cpu ? g_game_cpu : g_game_threads_mask) SetThreadAffinityMask(GetCurrentThread(), m);
}

void leave()
{
    if (XThread *t = xthread_current_or_null()) t->off_game_cpu = true;
    if (DWORD_PTR m = host_mask()) step_aside(m);
}

DWORD_PTR host_mask()
{
    DWORD_PTR proc = 0, sys = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
    return g_game_cpu ? proc & ~g_game_cpu : 0;
}

void keep_others_off()
{
    // (looked up: not in Windows 7 and 8. Threads with an affinity of their own, the game's, keep to that:
    // https://learn.microsoft.com/en-us/windows/win32/procthread/cpu-sets)
    using GetSets = BOOL(WINAPI *)(PSYSTEM_CPU_SET_INFORMATION, ULONG, PULONG, HANDLE, ULONG);
    using SetDefault = BOOL(WINAPI *)(HANDLE, const ULONG *, ULONG);
    const HMODULE k = GetModuleHandleW(L"kernel32.dll");
    const auto get = (GetSets)GetProcAddress(k, "GetSystemCpuSetInformation");
    const auto set = (SetDefault)GetProcAddress(k, "SetProcessDefaultCpuSets");
    const DWORD_PTR mask = host_mask();
    std::vector<ULONG> ids;
    ULONG size = 0;
    if (get && set) get(nullptr, 0, &size, GetCurrentProcess(), 0);
    std::vector<uint8_t> all(size);
    if (size && get((PSYSTEM_CPU_SET_INFORMATION)all.data(), size, &size, GetCurrentProcess(), 0))
        for (ULONG at = 0; at < size;) {
            const auto *s = (const SYSTEM_CPU_SET_INFORMATION *)(all.data() + at);
            const ULONG cpu = s->CpuSet.LogicalProcessorIndex; // (a mask of this 32-bit program has the first 32)
            if (s->Type == CpuSetInformation && !s->CpuSet.Group && (cpu >= 8 * sizeof mask || (mask >> cpu & 1)))
                ids.push_back(s->CpuSet.Id);
            at += s->Size;
        }
    const bool done = !ids.empty() && set(GetCurrentProcess(), ids.data(), (ULONG)ids.size());
    logf("cpu: the program's other threads %s", done ? "keep off the game's CPU (CPU sets)" : "may use the game's CPU too (no CPU sets here)");
}

void step_aside(DWORD_PTR mask) { SetThreadAffinityMask(GetCurrentThread(), mask); }
void come_back() { SetThreadAffinityMask(GetCurrentThread(), g_game_cpu); }

namespace {

struct Tbi { // THREAD_BASIC_INFORMATION
    LONG exit_status;
    void *teb;
    void *pid, *tid;
    ULONG_PTR affinity;
    LONG priority, base_priority;
};

Tbi basic_information(HANDLE h) // zeros: unknown
{
    Tbi tbi = {};
    using Query = LONG(NTAPI *)(HANDLE, int, void *, ULONG, ULONG *);
    static auto query = (Query)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    return query && query(h, 0 /* ThreadBasicInformation */, &tbi, sizeof tbi, nullptr) >= 0 ? tbi : Tbi();
}

} // namespace

uint32_t thread_affinity(HANDLE h) { return (uint32_t)basic_information(h).affinity; }
int thread_priority(HANDLE h) { return basic_information(h).priority; }

std::string thread_name(DWORD tid, bool *game)
{
    *game = false;
    for (XThread *t : xthread_all())
        if (t->host_tid == tid) {
            *game = true;
            return t->name[0] ? t->name : "game thread";
        }
    using GetDesc = HRESULT(WINAPI *)(HANDLE, PWSTR *);
    static auto get_desc = (GetDesc)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription");
    std::string name;
    if (get_desc)
        if (HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, tid)) {
            PWSTR d = nullptr;
            if (SUCCEEDED(get_desc(h, &d)) && d) {
                name = narrow(d);
                LocalFree(d);
            }
            CloseHandle(h);
        }
    if (name.empty()) { // name it after the module its start address is in (driver, audio, runtime threads)
        name = "host thread";
        using Query = LONG(NTAPI *)(HANDLE, int, void *, ULONG, ULONG *);
        static auto query = (Query)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
        if (HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, tid)) {
            void *start = nullptr;
            HMODULE m = nullptr;
            wchar_t path[MAX_PATH];
            if (query && query(h, 9 /* ThreadQuerySetWin32StartAddress */, &start, sizeof start, nullptr) >= 0 && start &&
                GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)start, &m) &&
                GetModuleFileNameW(m, path, MAX_PATH)) {
                std::wstring w = path;
                name += " (" + narrow(w.substr(w.find_last_of(L"\\/") + 1)) + ")";
            }
            CloseHandle(h);
        }
    }
    return name;
}
} // namespace game_cpu
