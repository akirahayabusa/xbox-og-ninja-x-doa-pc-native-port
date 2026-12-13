// --hooks-dump FILE (tests, d3d/hooks_dump.h). Off unless given: nothing here runs in a normal start.
#include "d3d/hooks_dump.h"

#include "common.h"

#include <windows.h>

#include <dbghelp.h>

#include <algorithm>
#include <cstdio>

namespace xd3d {

namespace {

std::string symbol_of(const void *p)
{
    // an incremental link's jump stub (ILT+n, numbered anew by every build): the function it jumps to
    if (*(const uint8_t *)p == 0xE9) p = (const uint8_t *)p + 5 + *(const int32_t *)((const uint8_t *)p + 1);
    alignas(SYMBOL_INFO) char buf[sizeof(SYMBOL_INFO) + 512];
    auto *si = (SYMBOL_INFO *)buf;
    si->SizeOfStruct = sizeof(SYMBOL_INFO);
    si->MaxNameLen = 511;
    DWORD64 disp = 0;
    if (!SymFromAddr(GetCurrentProcess(), (DWORD64)(uintptr_t)p, &disp, si)) return "?";
    std::string n = si->Name;
    if (disp) n += "+" + std::to_string(disp);
    return n;
}

} // namespace

void hooks_dump_write(const std::wstring &path, std::vector<HookRecord> records)
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&hooks_dump_write, &self);
    wchar_t dll[MAX_PATH] = {};
    GetModuleFileNameW(self, dll, MAX_PATH);
    std::wstring dir = dll;
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool sym = SymInitializeW(GetCurrentProcess(), dir.c_str(), FALSE) != FALSE;
    if (sym) {
        const auto *nt = (const IMAGE_NT_HEADERS *)((const uint8_t *)self + ((const IMAGE_DOS_HEADER *)self)->e_lfanew);
        SymLoadModuleExW(GetCurrentProcess(), nullptr, dll, nullptr, (DWORD64)(uintptr_t)self, nt->OptionalHeader.SizeOfImage,
                         nullptr, 0);
    }
    std::stable_sort(records.begin(), records.end(), [](const HookRecord &a, const HookRecord &b) { return a.addr < b.addr; });
    FILE *f = _wfopen(path.c_str(), L"w");
    if (!f) {
        logf("hooks: --hooks-dump: cannot write the file");
        if (sym) SymCleanup(GetCurrentProcess());
        return;
    }
    for (const HookRecord &r : records) {
        fprintf(f, "%08x %c %s", r.addr, r.kind, r.name ? r.name : "");
        if (r.kind == 'H' || r.kind == 'O')
            fprintf(f, " -> %s (%s)%s", sym ? symbol_of(r.impl).c_str() : "?", r.params ? r.params : "", r.returns ? " returns" : "");
        if ((r.kind == 'H' || r.kind == 'O') && r.static_only) fputs(" static-only", f);
        fputc('\n', f);
    }
    fclose(f);
    if (sym) SymCleanup(GetCurrentProcess());
    logf("hooks: --hooks-dump: %zu lines written", records.size());
}

} // namespace xd3d
