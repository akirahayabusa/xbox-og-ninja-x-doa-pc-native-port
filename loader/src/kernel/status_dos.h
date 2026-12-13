// The Xbox kernel's RtlNtStatusToDosError (xboxkrnl export 301) as the retail kernels have it, with no host call: the
// host's ntdll has a table of its own (Windows 11 differs in 4 codes, Wine in others). The rules: status_dos.cpp; the
// codes: status_dos.inc (project/tools/gen_status_dos.py). Alone, for tests/status_dos_test.cpp.
#pragma once

#include <cstddef>
#include <cstdint>

namespace xk {

uint32_t status_to_dos_error(uint32_t status);
size_t status_dos_pairs(const uint32_t (**pairs)[2]); // the codes (status, error), sorted by status; their count

} // namespace xk
