// --hooks-dump FILE (tests): what install_d3d_hooks did at every library function, one line each, the replacement named
// from hayabusa's symbols (dbghelp), so two builds compare line for line however their code moved (docs/35 §5b A).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace xd3d {

struct HookRecord {
    uint32_t addr;
    const char *name;   // the library function (the table's name for one outside the library sections)
    char kind;          // H replaced, N runs natively, S stops on first call (jump), I stops (int3), W wrong split, O outside
    const void *impl;   // H / O: the replacement
    const char *params; // H / O
    bool returns;       // H / O
    const char *static_only = nullptr; // H / O: HleImpl::static_only (written " static-only"; absent, the line is as before)
};

void hooks_dump_write(const std::wstring &path, std::vector<HookRecord> records);

} // namespace xd3d
