#include "kernel/pass_rules.h"

#include <algorithm>
#include <utility>

namespace {

uint8_t type_of(const void *object) { return *(const uint8_t *)object; }
int32_t &state_of(void *object) { return *(int32_t *)((uint8_t *)object + 4); }

constexpr uint8_t kMutant = 2, kSemaphore = 5;
int32_t limit_of(const void *object) { return *(const int32_t *)((const uint8_t *)object + 0x10); }
PassThread *&owner_of(void *object) { return *(PassThread **)((uint8_t *)object + 0x18); }
uint8_t &abandoned(void *object) { return *((uint8_t *)object + 0x1C); }

// Whether a wait of t's could end by it (KeWaitForSingleObject 0x80019F22; the owner of a mutant always has it)
bool available(const PassThread *t, void *object)
{
    return state_of(object) > 0 || (type_of(object) == kMutant && owner_of(object) == t);
}

// Whether t waits for it, and at which place of its list; -1: no
int place_of(const PassThread *t, const void *object)
{
    if (t->object) return t->object == object ? 0 : -1;
    for (size_t i = 0; i < t->objects.size(); i++)
        if (t->objects[i] == object) return (int)i;
    return -1;
}

} // namespace

// What a satisfied wait takes from the object (KiWaitTest 0x8001C28E-0x8001C2D8, KeWaitForSingleObject 0x8001A0E2,
// KiWaitSatisfyAll 0x8001C1A6)
void PassRules::take(PassThread *t, void *object)
{
    const uint8_t type = type_of(object);
    if ((type & 7) == 1) {
        state_of(object) = 0; // events and timers that let one thread through
    } else if (type == kSemaphore) {
        state_of(object)--;
    } else if (type == kMutant && !--state_of(object)) {
        own_mutant(t, object);
        if (abandoned(object) == 1) {
            abandoned(object) = 0;
            t->abandoned = true;
        }
    }
}

void PassRules::own_mutant(PassThread *t, void *object)
{
    owner_of(object) = t;
    t->mutants.push_back(object);
}

void PassRules::insert(PassThread *t, bool front)
{
    const int p = t->priority;
    t->state = PassThread::kReady;
    if (clock && !t->ready_at) t->ready_at = clock();
    t->prev = front ? nullptr : tail_[p];
    t->next = front ? head_[p] : nullptr;
    (t->prev ? t->prev->next : head_[p]) = t;
    (t->next ? t->next->prev : tail_[p]) = t;
}

void PassRules::unlink(PassThread *t) // its priority must still be its list's
{
    (t->prev ? t->prev->next : head_[t->priority]) = t->next;
    (t->next ? t->next->prev : tail_[t->priority]) = t->prev;
    t->prev = t->next = nullptr;
}

// KiFindReadyThread 0x8001BED0: the first of the highest list, none below `lowest`. A suspended thread is found by the
// kernel too and stops itself in its first instructions (its suspend APC); here it stops where it is found.
PassThread *PassRules::find_ready(int lowest)
{
    for (int p = 31; p >= lowest; p--)
        while (PassThread *t = head_[p]) {
            unlink(t);
            if (!t->suspended) return t;
            t->state = PassThread::kSuspended;
        }
    return nullptr;
}

void PassRules::run(PassThread *t)
{
    current = t;
    if (!t) return;
    runs++;
    t->state = PassThread::kRunning;
    if (clock && t->ready_at) t->ready_time += clock() - std::exchange(t->ready_at, 0);
    t->grant_next = granted;
    granted = t;
}

// KiReadyThread 0x8001BF58: only a strictly higher priority takes the CPU; the loser goes to the front of its list
void PassRules::ready(PassThread *t)
{
    const bool front = t->preempted;
    t->preempted = false;
    if (t->suspended) {
        t->state = PassThread::kSuspended;
    } else if (!current) {
        run(t);
    } else if (standby) {
        if (t->priority > standby->priority) {
            PassThread *loser = standby;
            standby = t;
            t->state = PassThread::kStandby;
            insert(loser, true);
        } else {
            insert(t, front);
        }
    } else if (t->priority > current->priority) {
        current->preempted = true;
        standby = t;
        t->state = PassThread::kStandby;
    } else {
        insert(t, front);
    }
}

// KiSwapThread 0x80018DA4: the current one is in no list any more
void PassRules::leave_cpu()
{
    PassThread *next = standby && !standby->suspended ? standby : nullptr;
    if (standby && !next) standby->state = PassThread::kSuspended;
    standby = nullptr;
    run(next ? next : find_ready(0));
}

// KiUnlockDispatcherDatabase 0x80018D10
bool PassRules::dispatch()
{
    if (!standby) return false;
    if (standby->suspended) { // suspended since it was chosen
        standby->state = PassThread::kSuspended;
        standby = find_ready(current->priority + 1);
        if (!standby) {
            current->preempted = false;
            return false;
        }
        standby->state = PassThread::kStandby;
    }
    PassThread *old = current, *next = standby;
    standby = nullptr;
    run(next);
    ready(old);
    return true;
}

// PsCreateSystemThreadEx -> KeInitializeThread 0x8001906C: the process's base priority and a full quantum. Created
// suspended, it is ready for the kernel and stops itself before its first instruction.
void PassRules::create(PassThread *t, bool suspended)
{
    t->foreign = false;
    t->base = t->priority = 8;
    t->quantum = kQuantum;
    t->suspended = suspended ? 1 : 0;
    ready(t);
}

// A thread's end leaves its mutants to the next (0x80019517, increment 1)
void PassRules::end()
{
    while (!current->mutants.empty()) {
        void *mutant = current->mutants.back();
        current->mutants.pop_back();
        owner_of(mutant) = nullptr;
        state_of(mutant) = 1;
        abandoned(mutant) = 1;
        wait_test(mutant, 1);
    }
    current->state = PassThread::kEnded;
    leave_cpu();
}

// KiSetPriorityThread 0x8001C013
void PassRules::set_priority(PassThread *t, int priority)
{
    const int old = t->priority;
    if (priority == old) return;
    if (t->state == PassThread::kReady) unlink(t);
    t->priority = priority;
    switch (t->state) {
    case PassThread::kReady:
        if (priority < old) insert(t, false);
        else ready(t);
        break;
    case PassThread::kStandby:
        if (priority >= old) break;
        if (PassThread *other = find_ready(priority)) {
            standby = other;
            other->state = PassThread::kStandby;
            ready(t);
        }
        break;
    case PassThread::kRunning:
        if (priority >= old || standby) break;
        if ((standby = find_ready(priority))) standby->state = PassThread::kStandby; // one of the same priority too
        break;
    default: break;
    }
}

// KeSetBasePriorityThread 0x800192B7: 16 and more ends at 15, -16 and less at 1 (the process is below 16); a wake's boost
// stays on top, except with those two
int PassRules::set_base(PassThread *t, int increment)
{
    const int before = t->saturation ? t->saturation * 16 : t->base - 8;
    t->saturation = increment >= 16 ? 1 : increment <= -16 ? -1 : 0;
    const int base = std::max(1, std::min(15, 8 + increment));
    const int priority = t->saturation ? base : std::min(15, t->priority - t->base + base);
    t->base = base;
    if (priority != t->priority) {
        t->quantum = kQuantum;
        set_priority(t, priority);
    }
    return before;
}

// KiUnwaitThread 0x8001C135: the signal's increment on top of the base (15 at most), and 10 units off the quantum, whose
// end takes one step of a boost back. (KiUnwaitThread's PriorityDecrement, +0x72, is only ever written 0 in this kernel.)
void PassRules::wake(PassThread *t, int32_t status, int increment)
{
    if (clock && !t->foreign && !t->ready_at) t->ready_at = clock();
    waiting_.erase(std::remove(waiting_.begin(), waiting_.end(), t), waiting_.end());
    t->status = status | (t->abandoned ? kAbandoned : 0);
    t->abandoned = false;
    t->object = nullptr;
    t->objects.clear();
    t->due = 0;
    if (t->foreign) {
        t->state = PassThread::kRunning;
        t->grant_next = granted;
        granted = t;
        return;
    }
    if (t->priority < 16) {
        if (!t->boost_off && t->base + increment > t->priority) t->priority = std::min(15, t->base + increment);
        if (t->base < 14) {
            t->quantum -= kWaitCharge;
            if (t->quantum <= 0) {
                t->quantum = kQuantum;
                t->priority = std::max(t->priority - 1, t->base);
            }
        } else {
            t->quantum = kQuantum;
        }
    } else {
        t->quantum = kQuantum;
    }
    ready(t);
}

// KiAdjustQuantumThread 0x8001999D
void PassRules::wait_done()
{
    PassThread *t = current;
    if (t->priority >= 16 || t->base >= 14) return;
    t->quantum -= kWaitCharge;
    if (t->quantum > 0) return;
    t->quantum = kQuantum;
    const int priority = std::max(t->priority - 1, t->base);
    if (priority != t->priority) set_priority(t, priority);
    else if (!standby && (standby = find_ready(priority))) standby->state = PassThread::kStandby;
}

// KiQuantumEnd 0x8001C40C (called when the clock, 3 units a millisecond, 0x80031E20, has used it up)
void PassRules::quantum_used(int units)
{
    PassThread *t = current;
    if (!t || (t->quantum -= units) > 0) return;
    t->quantum = kQuantum;
    const int priority = t->priority < 16 ? std::max(t->priority - 1, t->base) : t->priority;
    if (priority != t->priority) {
        set_priority(t, priority);
    } else if (standby) {
        t->preempted = false; // its time was over anyway: to the end of its list
    } else if ((standby = find_ready(priority))) {
        standby->state = PassThread::kStandby;
    }
}

// NtYieldExecution 0x8001B0E3: to the highest ready one, a lower one too
bool PassRules::yield()
{
    PassThread *t = current;
    if (!standby) {
        standby = find_ready(1);
        if (!standby) return false;
        standby->state = PassThread::kStandby;
    }
    t->quantum = kQuantum;
    if (t->priority < 16) t->priority = std::max(t->priority - 1, t->base);
    insert(t, false);
    leave_cpu();
    return true;
}

// KeDelayExecutionThread 0x80019ABE: the time was over before the wait began. Behind the ready ones of its base priority
bool PassRules::delay_zero()
{
    PassThread *t = current;
    if (t->priority < 16) set_priority(t, t->base);
    if (!standby) {
        standby = find_ready(t->priority);
        if (!standby) return false;
        standby->state = PassThread::kStandby;
    }
    t->quantum = kQuantum;
    t->preempted = false;
    ready(t);
    leave_cpu();
    return true;
}

void PassRules::wait_host()
{
    current->state = PassThread::kWaiting;
    leave_cpu();
}

// KeSuspendThread 0x800193E0
int PassRules::suspend(PassThread *t)
{
    const int before = t->suspended;
    if (before == 0x7F) return -1;
    t->suspended++;
    if (!before && t == current) {
        t->state = PassThread::kSuspended;
        leave_cpu();
    }
    return before; // a ready one stops where it is found, a waiting one when its wait is over
}

// KeResumeThread 0x80019278: the wake of an ordinary wait, with increment 0
int PassRules::resume(PassThread *t)
{
    const int before = t->suspended;
    if (before && !--t->suspended && t->state == PassThread::kSuspended) wake(t, t->status, 0);
    return before;
}

// KeWaitForSingleObject 0x80019ED9, KeWaitForMultipleObjects 0x80019BD8: the first of them that is free (0x80019C37), or
// all if all are (0x80019D23)
bool PassRules::satisfied(PassThread *t, void *const *objects, size_t count, bool all)
{
    int32_t which = 0;
    if (all) {
        for (size_t i = 0; i < count; i++)
            if (!available(t, objects[i])) return false;
        for (size_t i = 0; i < count; i++) take(t, objects[i]);
    } else {
        while (which < (int32_t)count && !available(t, objects[which])) which++;
        if (which == (int32_t)count) return false;
        take(t, objects[which]);
    }
    // The status is the place of the object; 0 for a wait for all, whose status is cleared before (0x80019C24) and which
    // only adds an abandoned mutant (KiWaitSatisfyAll 0x80019E8A-0x80019E92). One that waited gets the place of the object
    // whose signal ended it, as in a wait for one (KiWaitTest 0x8001C281-0x8001C2E6: the wait block's key into KiUnwaitThread)
    t->status = which | (t->abandoned ? kAbandoned : 0);
    t->abandoned = false;
    if (t == current) wait_done();
    return true;
}

// ... else to the end of each object's list (0x8001A011, 0x80019DDE)
bool PassRules::wait_objects(PassThread *t, void *const *objects, size_t count, bool all, int64_t due)
{
    if (satisfied(t, objects, count, all)) return true;
    if (count == 1) t->object = objects[0];
    else t->objects.assign(objects, objects + count);
    t->all = all;
    wait_time(t, due);
    return false;
}

void PassRules::wait_time(PassThread *t, int64_t due)
{
    t->due = due;
    t->state = PassThread::kWaiting;
    waiting_.push_back(t);
    if (t == current) leave_cpu();
}

void PassRules::wait_key(PassThread *t, const void *key)
{
    t->object = key;
    wait_time(t, 0);
}

// KiWaitTest 0x8001C223: in the order the waits began, as long as the object is signalled. A wait for all goes on while
// another of its objects is not free (0x8001C256). The wait's status is the object's place, with a wait for all too
void PassRules::wait_test(void *object, int increment)
{
    for (size_t i = 0; i < waiting_.size() && state_of(object) > 0;) {
        PassThread *t = waiting_[i];
        const int place = place_of(t, object);
        const bool all = t->all && !t->object;
        if (place < 0 || (all && !std::all_of(t->objects.begin(), t->objects.end(), [&](void *o) { return available(t, o); }))) {
            i++;
            continue;
        }
        if (all) for (void *o : t->objects) take(t, o);
        else take(t, object);
        wake(t, place, increment); // out of waiting_: the next one is at i
    }
}

// KeSetEvent 0x8001A70C: an event that lets one thread through goes straight to the first that waits, unless that one
// waits for more besides
int32_t PassRules::set_event(void *object, int increment)
{
    const int32_t before = state_of(object);
    auto first = std::find_if(waiting_.begin(), waiting_.end(), [&](PassThread *t) { return place_of(t, object) >= 0; });
    if (first == waiting_.end()) {
        state_of(object) = 1;
    } else if (type_of(object) && !((*first)->all && !(*first)->object)) {
        wake(*first, place_of(*first, object), increment);
    } else if (!before) {
        state_of(object) = 1;
        wait_test(object, increment);
    }
    return before;
}

void PassRules::timer_expired(void *object)
{
    state_of(object) = 1;
    wait_test(object, 0);
}

// 0x8001A6B6: whoever waits now goes on, and it is not signalled after
int32_t PassRules::pulse_event(void *object, int increment)
{
    const int32_t before = state_of(object);
    if (!before) {
        state_of(object) = 1;
        wait_test(object, increment);
    }
    state_of(object) = 0;
    return before;
}

// 0x8001AC2B
int32_t PassRules::release_semaphore(void *object, int increment, int32_t adjustment, int32_t &before)
{
    before = state_of(object);
    const int64_t after = (int64_t)before + adjustment;
    if (after > limit_of(object) || after < before) return kLimitExceeded;
    state_of(object) = (int32_t)after;
    if (!before) wait_test(object, increment);
    return 0;
}

static void disown(PassThread *t, void *object)
{
    t->mutants.erase(std::remove(t->mutants.begin(), t->mutants.end(), object), t->mutants.end());
}

void PassRules::mutant_gone(void *object)
{
    if (PassThread *t = owner_of(object)) disown(t, object);
}

// 0x8001A7E0, from NtReleaseMutant with increment 1
int32_t PassRules::release_mutant(PassThread *t, void *object, int32_t &before)
{
    before = state_of(object);
    if (owner_of(object) != t) return abandoned(object) ? kAbandoned : kMutantNotOwned;
    if (++state_of(object) != 1) return 0;
    if (before <= 0) disown(t, object);
    owner_of(object) = nullptr;
    wait_test(object, 1);
    return 0;
}

void PassRules::pulse(const void *key, int increment)
{
    for (size_t i = 0; i < waiting_.size();) {
        if (waiting_[i]->object == key) wake(waiting_[i], 0, increment);
        else i++;
    }
}

int64_t PassRules::expire(int64_t now)
{
    for (;;) {
        PassThread *first = nullptr;
        for (PassThread *t : waiting_)
            if (t->due && (!first || t->due < first->due)) first = t;
        if (!first) return 0;
        if (first->due > now) return first->due;
        wake(first, first->object || !first->objects.empty() ? kTimeout : 0, 0); // the timer's increment is 0; a delay ends with success
    }
}
