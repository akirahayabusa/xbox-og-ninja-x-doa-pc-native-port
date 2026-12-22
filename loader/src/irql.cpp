// The console's IRQL for the game's threads and the port's interrupt stand-ins (xthread.h). Raising to DISPATCH_LEVEL (2)
// or above takes one lock of the port's, which gives code written for the single-CPU Xbox the exclusion it gets there from
// raising the IRQL. A thread takes it once however far it raises (holds_dispatch_lock): only take() enters it, so it is
// never entered twice and one Leave gives it up.
#include "xthread.h"
#include "common.h"
#include "game_cpu.h"
#include "kernel/pass.h"

#include <atomic>

namespace {

CRITICAL_SECTION g_dispatch_lock;
const bool g_dispatch_lock_made = (InitializeCriticalSection(&g_dispatch_lock), true);
std::atomic<XThread *> g_dispatch_owner;

void take(XThread *t)
{
    if (!TryEnterCriticalSection(&g_dispatch_lock)) {
        XThread *holder = g_dispatch_owner.load();
        lend_priority(holder, kLentDispatch);
        EnterCriticalSection(&g_dispatch_lock);
        give_back_priority(holder, kLentDispatch);
    }
    g_dispatch_owner.store(t, std::memory_order_relaxed);
    t->holds_dispatch_lock = true;
}

void leave(XThread *t)
{
    t->holds_dispatch_lock = false;
    g_dispatch_owner.store(nullptr, std::memory_order_relaxed);
    LeaveCriticalSection(&g_dispatch_lock);
    give_back_priority(t, kLentDispatch);
}

} // namespace

uint8_t xthread_raise_irql(uint8_t new_irql)
{
    XThread *t = xthread_current();
    uint8_t old = t->irql;
    if (new_irql >= 2 && old < 2) pass::check(); // a switch that is due comes before it, as on the console
    if (new_irql >= 2 && !t->holds_dispatch_lock) take(t);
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
        leave(t);
        pass::check(); // the console's KfLowerIrql runs the thread that became ready meanwhile
    }
}

// Only on a thread device_interrupt_thread made so: the communicator's callbacks also run on the game thread that flushes
// its stream (voice.cpp obj_flush), which only raises and lowers the IRQL here, on the game's CPU as before
DeviceInterrupt::DeviceInterrupt(uint8_t irql) : moved_(xthread_current()->device_interrupts)
{
    if (moved_) { // first: the routine runs on the game's CPU, as the console's does between its threads
        pass::count_move(pass::kMoveInterrupt);
        game_cpu::come_back();
    }
    old_ = xthread_raise_irql(irql);
}

DeviceInterrupt::~DeviceInterrupt()
{
    xthread_lower_irql(old_);
    if (moved_) game_cpu::step_aside(pass::g_aside_mask);
    else pass::check_game_cpu(xthread_current(), "after a device's routine");
}

// On the console nothing waits at DISPATCH_LEVEL or above: a game thread that did would stop it (a bugcheck), and an
// interrupt does not wait at all. Here the port's stand-ins for interrupts (the mixer calling a stream's callback, which
// in Tenchu waits for a critical section a game thread owns, docs/49 §12.13) can. Under the scheduler the one they wait
// for may need the lock to go on (it raises the IRQL before it can leave its section, or set what is waited for), so such
// a wait leaves the lock and takes it again after, at the same IRQL. What the lock keeps may change during that wait: the
// waiter is in a call to a wait, which on the console lets anything run, so the code after the wait cannot count on it.
// Off the scheduler (and --pass-dispatch-held) the lock stays held over the wait, as in 1.2.6.
DispatchAside::DispatchAside()
{
    XThread *t = pass::on() && !g_cfg.pass_dispatch_held ? xthread_current_or_null() : nullptr;
    if (t && t->holds_dispatch_lock) {
        me_ = t;
        leave(t);
    }
}

DispatchAside::~DispatchAside()
{
    if (me_) take(me_);
}
