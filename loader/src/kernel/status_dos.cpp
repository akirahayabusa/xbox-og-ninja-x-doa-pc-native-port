// The Xbox kernel's RtlNtStatusToDosError (status_dos.h), its rules as disassembled from the retail kernels 5838 and
// 4627 (the same code in both; project/tools/gen_status_dos.py, which also proves these rules with the pairs give the
// kernel's own answer):
//   - the customer bit (0x20000000) set: the status itself;
//   - 0x8007xxxx (a Win32 error as an HRESULT): its low word;
//   - 0xDxxxxxxx is read as 0xCxxxxxxx;
//   - a status of the kernel's table: its code (some codes are full statuses, e.g. 0xC000022A gives itself);
//   - none: 0xC001xxxx gives its low word, any other ERROR_MR_MID_NOT_FOUND (317).
// The kernel writes no thread's last status here (the host's ntdll does, into the host thread's TEB).
#include "kernel/status_dos.h"

#include <algorithm>

namespace xk {

namespace {

const uint32_t kPairs[][2] = {
#include "kernel/status_dos.inc"
};

} // namespace

size_t status_dos_pairs(const uint32_t (**pairs)[2])
{
    *pairs = kPairs;
    return sizeof kPairs / sizeof kPairs[0];
}

uint32_t status_to_dos_error(uint32_t status)
{
    if (status & 0x20000000u) return status;
    if ((status & 0xFFFF0000u) == 0x80070000u) return status & 0xFFFFu;
    if ((status & 0xF0000000u) == 0xD0000000u) status &= 0xCFFFFFFFu;
    const uint32_t (*end)[2] = kPairs + sizeof kPairs / sizeof kPairs[0];
    const uint32_t (*p)[2] = std::lower_bound(kPairs, end, status, [](const uint32_t (&e)[2], uint32_t s) { return e[0] < s; });
    if (p != end && (*p)[0] == status) return (*p)[1];
    if ((status & 0xFFFF0000u) == 0xC0010000u) return status & 0xFFFFu;
    return 317; // ERROR_MR_MID_NOT_FOUND
}

} // namespace xk
