// The console's IRQL for the game's threads and the port's interrupt stand-ins (xthread.h). Raising to DISPATCH_LEVEL (2)
// or above takes one lock of the port's, which gives code written for the single-CPU Xbox the exclusion it gets there from
// raising the IRQL. A thread takes it once however far it raises (holds_dispatch_lock), so it is never entered twice.
#include "xthread.h"
#include "kernel/pass.h"

#include <atomic>

namespace {

CRITICAL_SECTION g_dispatch_lock;
const bool g_dispatch_lock_made = (InitializeCriticalSection(&g_dispatch_lock), true);
std::atomic<XThread *> g_dispatch_owner;

} // namespace

uint8_t xthread_raise_irql(uint8_t new_irql)
{
    XThread *t = xthread_current();
    uint8_t old = t->irql;
    if (new_irql >= 2 && old < 2) pass::check(); // a switch that is due comes before it, as on the console
    if (new_irql >= 2 && !t->holds_dispatch_lock) {
        if (!TryEnterCriticalSection(&g_dispatch_lock)) {
            XThread *holder = g_dispatch_owner.load();
            lend_priority(holder, kLentDispatch);
            EnterCriticalSection(&g_dispatch_lock);
            give_back_priority(holder, kLentDispatch);
        }
        g_dispatch_owner.store(t, std::memory_order_relaxed);
        t->holds_dispatch_lock = true;
    }
    t->irql = new_irql;
    xthread_set_irql_slot(new_irql);
    return old;
}

void xthread_lower_irql(uint8_t new_irql)
{
    XThread *t = xthread_current();
    t->irql = new_irql;
    xthread_set_irql_slot(new_irql);
    if (new_irql < 2 && t->holds_dispatch_lock) {
        t->holds_dispatch_lock = false;
        g_dispatch_owner.store(nullptr, std::memory_order_relaxed);
        LeaveCriticalSection(&g_dispatch_lock);
        give_back_priority(t, kLentDispatch);
        pass::check(); // the console's KfLowerIrql runs the thread that became ready meanwhile
    }
}
