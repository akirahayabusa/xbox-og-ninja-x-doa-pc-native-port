#include "process_priority.h"

#include "common.h"

namespace process_priority {
namespace {
DWORD g_set = NORMAL_PRIORITY_CLASS; // what this program last asked for
} // namespace

void on_activate(bool front)
{
    if (!g_cfg.above_normal) return; // off: Windows' class as it starts us (normal), never touched
    const DWORD want = front ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS;
    if (want == g_set) return;
    if (!SetPriorityClass(GetCurrentProcess(), want)) {
        KNOTE_ONCE("process priority: Windows refused %s (error %lu)", front ? "above normal" : "normal", GetLastError());
        return;
    }
    g_set = want;
    const DWORD now = GetPriorityClass(GetCurrentProcess()); // Wine may keep another one
    logf("process priority: %s, the window %s (class 0x%lx%s)", front ? "above normal" : "normal", front ? "in front" : "behind",
         now, now == want ? "" : ", not the one asked for");
}
} // namespace process_priority
