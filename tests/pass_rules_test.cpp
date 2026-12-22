// The console's thread rules (loader/src/kernel/pass_rules.cpp) alone, each rule against the 5838 kernel's code as cited
// there: run by every build (loader CMakeLists.txt pass_rules_test; a failure fails it).
#include "kernel/pass_rules.h"

#include <cstdio>
#include <cstdlib>

static int g_failed, g_checks;

static void check(const char *what, long got, long want)
{
    g_checks++;
    if (got == want) return;
    g_failed++;
    printf("FAIL  %s: %ld, not %ld\n", what, got, want);
}

struct Object { // a DISPATCHER_HEADER's first two fields, and what semaphores and mutants have behind it
    uint8_t type, rest[3];
    int32_t state;
    void *list[2];
    int32_t limit, unused;
    PassThread *owner;
    uint8_t abandoned;
};

struct World {
    PassRules r;
    PassThread t[6];
    int runs() const { return r.current ? (int)(r.current - t) : -1; }
    // n threads with these increments, 0 first; the first one runs, the others are ready
    World(int n, const int *increments)
    {
        for (int i = 0; i < n; i++) t[i].owner = (void *)(size_t)i;
        r.create(&t[0], false);
        r.set_base(&t[0], increments[0]);
        for (int i = 1; i < n; i++) {
            r.create(&t[i], false);
            r.set_base(&t[i], increments[i]);
        }
        r.dispatch();
    }
};

static bool waits(const PassThread &t) { return t.state == PassThread::kWaiting; }

static void priorities()
{
    PassRules r;
    PassThread a;
    r.create(&a, false);
    check("a new thread has the process's priority", a.priority, 8);
    check("the increment before", r.set_base(&a, 1), 0);
    check("+1", a.priority, 9);
    check("the increment before, again", r.set_base(&a, 16), 1);
    check("16 ends at 15", a.priority, 15);
    check("16 is told as 16", r.set_base(&a, -16), 16);
    check("-16 ends at 1", a.priority, 1);
    check("-16 is told as -16", r.set_base(&a, 17), -16);
    check("17 is as 16", r.set_base(&a, -2), 16);
    check("-2", a.priority, 6);
}

static void order()
{
    const int same[] = {0, 0, 0};
    World w(3, same);
    check("the creator runs on", w.runs(), 0);
    w.r.dispatch();
    check("a ready one of the same priority does not take the CPU", w.runs(), 0);
    w.r.wait_host();
    check("the first ready one runs", w.runs(), 1);
    w.r.wake(&w.t[0], 0, 0);
    w.r.dispatch();
    check("awake at the same priority: it waits its turn", w.runs(), 1);
    w.r.wait_host();
    check("the second ready one before it", w.runs(), 2);
    w.r.wait_host();
    check("then the one that woke", w.runs(), 0);
    w.r.wait_host();
    check("nobody", w.runs(), -1);
    w.r.wake(&w.t[2], 0, 0);
    check("the first to wake has the CPU at once", w.runs(), 2);
}

static void preemption()
{
    const int inc[] = {0, 0, 1};
    World w(3, inc);
    check("the higher one took over", w.runs(), 2);
    w.r.wait_host();
    check("back to the one it interrupted, not the next of the list", w.runs(), 0);
    w.r.wake(&w.t[2], 0, 0);
    check("not before the kernel call ends", w.runs(), 0);
    check("it stands by", w.t[2].state, PassThread::kStandby);
    check("dispatch", w.r.dispatch(), 1);
    check("now", w.runs(), 2);
    check("nothing more to do", w.r.dispatch(), 0);
    // the running one lowers itself to a ready one's priority: it loses the CPU to it (KiSetPriorityThread's >=)
    w.r.set_base(&w.t[2], 0);
    w.r.dispatch();
    check("lowered to the others' priority: they were there first", w.runs(), 0);
    // a ready one raised above the current one
    w.r.set_base(&w.t[1], 2);
    w.r.dispatch();
    check("a ready one raised above it", w.runs(), 1);
    // the one that stands by is lowered before it could take over: the best ready one from its new priority up, even below
    // the current one (KiSetPriorityThread 0x8001C036 looks no further; both changes in one kernel call only)
    w.r.set_base(&w.t[2], 5);
    w.r.set_base(&w.t[2], -1);
    w.r.dispatch();
    check("stood by, lowered again: as the kernel has it", w.runs(), 0);
}

static void boosts()
{
    const int inc[] = {0, 0};
    World w(2, inc);
    w.r.wait_host();
    w.r.wake(&w.t[0], 0, 1);
    w.r.dispatch();
    check("an event's increment takes the CPU from an equal", w.runs(), 0);
    check("base and increment", w.t[0].priority, 9);
    check("a wake costs 10 units", w.t[0].quantum, 50);
    w.r.quantum_used(50);
    check("its time is over: one step down", w.t[0].priority, 8);
    w.r.dispatch();
    check("and the other of that priority runs", w.runs(), 1);
    w.t[1].boost_off = true;
    w.r.wait_host();
    w.r.wake(&w.t[1], 0, 6);
    w.r.dispatch();
    check("no boost where the game turned it off", w.runs(), 0);
    check("its priority", w.t[1].priority, 8);
    w.r.wait_host();
    w.r.wake(&w.t[0], 0, 20);
    check("15 at most", w.t[0].priority, 15);
    w.t[0].quantum = 10;
    w.r.dispatch();
    w.r.wait_host();
    w.r.wake(&w.t[0], 0, 0);
    check("the sixth wake takes a step back", w.t[0].priority, 14);
    check("and fills the quantum", w.t[0].quantum, 60);
    w.r.set_base(&w.t[0], 1);
    check("a boost stays on a new base", w.t[0].priority, 15);
}

static void time_slices()
{
    const int inc[] = {0, 0, -1};
    World w(3, inc);
    w.r.quantum_used(30);
    w.r.dispatch();
    check("half its time: it goes on", w.runs(), 0);
    w.r.quantum_used(30);
    w.r.dispatch();
    check("its time is over: the next of its priority", w.runs(), 1);
    w.r.quantum_used(60);
    w.r.dispatch();
    check("and back", w.runs(), 0);
    w.r.wait_host();
    w.r.wait_host();
    check("the lower one", w.runs(), 2);
    w.r.quantum_used(60);
    check("alone: it goes on", w.r.dispatch(), 0);
    // six waits satisfied at once use a quantum up
    const int two[] = {0, 0};
    World v(2, two);
    for (int i = 0; i < 5; i++) v.r.wait_done();
    check("five waits", v.r.dispatch(), 0);
    v.r.wait_done();
    v.r.dispatch();
    check("the sixth ends its time", v.runs(), 1);
}

static void yields()
{
    const int inc[] = {0, 0, -2};
    World w(3, inc);
    check("yield", w.r.yield(), 1);
    check("to the next of its priority", w.runs(), 1);
    w.r.wait_host();
    check("yield to a lower one", w.r.yield(), 1);
    check("the lower one runs", w.runs(), 2);
    check("until its kernel call ends? no: nobody stands by", w.r.dispatch(), 0);
    w.r.wait_host();
    check("the one that yielded", w.runs(), 0);
    check("alone: no yield", w.r.yield(), 0);

    // a higher one that yielded to a lower one is back at the lower one's quantum end, not later (KiQuantumEnd
    // 0x8001C40C takes the highest ready one); docs/49 12.12, ng04 boot
    const int up[] = {1, 0};
    World y(2, up);
    check("a 9 yields to an 8", y.r.yield(), 1);
    check("the 8 runs", y.runs(), 1);
    check("the 9 keeps its priority", y.t[0].priority, 9);
    check("nobody stands by meanwhile", y.r.dispatch(), 0);
    y.r.quantum_used(PassRules::kQuantum - 1);
    check("the 8's time is not over yet", y.r.dispatch(), 0);
    y.r.quantum_used(1);
    check("its time is over: a switch", y.r.dispatch(), 1);
    check("the 9 again", y.runs(), 0);

    World d(3, inc);
    check("a delay of nothing goes behind its equals", d.r.delay_zero(), 1);
    check("the equal", d.runs(), 1);
    d.r.wait_host();
    check("never to a lower one", d.r.delay_zero(), 0);
    check("it goes on", d.runs(), 0);
}

static void suspends()
{
    const int inc[] = {1, -2};
    World w(2, inc);
    PassThread late;
    w.r.create(&late, true);
    check("made suspended", late.state, PassThread::kSuspended);
    check("suspended once", w.r.suspend(&w.t[1]), 0);
    w.r.wait_host();
    check("nobody: the other is suspended", w.runs(), -1);
    w.r.wake(&w.t[0], 0, 0);
    check("resume tells the count before", w.r.resume(&w.t[1]), 1);
    check("a lower one does not take the CPU", w.r.dispatch(), 0);
    check("resumed though it was not suspended", w.r.resume(&w.t[1]), 0);
    check("suspends itself", w.r.suspend(&w.t[0]), 0);
    check("the lower one runs", w.runs(), 1);
    check("counted", w.r.suspend(&w.t[0]), 1);
    w.r.resume(&w.t[0]);
    check("still once", w.r.dispatch(), 0);
    w.r.resume(&w.t[0]);
    w.r.dispatch();
    check("resumed: higher, so at once", w.runs(), 0);
    w.r.resume(&late);
    check("first resume of one made suspended", late.state, PassThread::kReady);
    // suspended in a wait: the wait ends, the thread does not run
    Object e = {1, {}, 0};
    w.r.set_base(&w.t[1], 5);
    w.r.dispatch();
    check("raised", w.runs(), 1);
    w.r.wait_object(&w.t[1], &e, 0);
    w.r.suspend(&w.t[1]);
    w.r.set_event(&e, 1);
    check("its wait is over, it is suspended", w.t[1].state, PassThread::kSuspended);
    w.r.resume(&w.t[1]);
    w.r.dispatch();
    check("and runs once resumed", w.runs(), 1);
    late.suspended = 0x7F;
    check("the limit", w.r.suspend(&late), -1);
    check("the count is as it was", late.suspended, 0x7F);
}

static void objects()
{
    const int inc[] = {0, 1, 2, -1};
    World w(4, inc);
    Object sync = {1, {}, 0}, notification = {0, {}, 0}, semaphore = {5, {}, 1, {}, 9};
    // 2, 1, 0 wait in this order; 3 signals. The first to wait is woken, whatever its priority
    w.r.wait_object(w.r.current, &sync, 0);
    w.r.wait_object(w.r.current, &sync, 0);
    w.r.wait_object(w.r.current, &sync, 0);
    check("the last one runs", w.runs(), 3);
    w.t[2].boost_off = w.t[1].boost_off = w.t[0].boost_off = true;
    w.r.set_base(&w.t[2], -2);
    check("set", w.r.set_event(&sync, 1), 0);
    check("handed over: the event stays unset", sync.state, 0);
    check("the first that waited, though it is the lowest", w.t[2].state, PassThread::kReady);
    check("one only", w.t[1].state, PassThread::kWaiting);
    w.r.set_event(&sync, 1);
    w.r.set_event(&sync, 1);
    check("nobody waits any more", w.r.set_event(&sync, 1), 0);
    check("so it is set", sync.state, 1);
    w.r.dispatch();
    check("the highest of the woken", w.runs(), 1);
    check("a set event: no wait", w.r.wait_object(w.r.current, &sync, 0), 1);
    check("and used up", sync.state, 0);

    w.r.wait_object(w.r.current, &notification, 0);
    w.r.wait_object(w.r.current, &notification, 0);
    w.r.set_event(&notification, 0);
    check("a notification stays set", notification.state, 1);
    check("and wakes all (1)", w.t[1].state != PassThread::kWaiting, 1);
    check("and wakes all (0)", w.t[0].state != PassThread::kWaiting, 1);
    w.r.dispatch();

    check("a semaphore's count", w.r.wait_object(w.r.current, &semaphore, 0), 1);
    w.r.wait_object(w.r.current, &semaphore, 0);
    w.r.wait_object(w.r.current, &semaphore, 0);
    w.r.wait_object(w.r.current, &semaphore, 0);
    int32_t before;
    check("released", w.r.release_semaphore(&semaphore, 1, 2, before), 0);
    check("a semaphore's state before", before, 0);
    check("two of three through", semaphore.state, 0);
    check("the third waits", (w.t[0].state == PassThread::kWaiting) + (w.t[1].state == PassThread::kWaiting) +
                                 (w.t[3].state == PassThread::kWaiting), 1);
}

static void times()
{
    const int inc[] = {0, 0};
    World w(2, inc);
    Object e = {1, {}, 0};
    w.r.wait_object(&w.t[0], &e, 100);
    w.r.wait_time(&w.t[1], 50);
    check("the next", (long)w.r.expire(10), 50);
    check("nobody", w.runs(), -1);
    check("the one after", (long)w.r.expire(60), 100);
    check("the delay is over", w.runs(), 1);
    check("with success", w.t[1].status, 0);
    check("none left", (long)w.r.expire(100), 0);
    check("the wait timed out", w.t[0].status, PassRules::kTimeout);
    check("its event is not touched", e.state, 0);
    w.r.set_event(&e, 0);
    check("and it does not wait for it any more", e.state, 1);
    // the port's own waits, and a host thread's
    PassThread host;
    w.r.wait_key(w.r.current, &w);
    w.r.wait_object(&host, &(e = {1, {}, 0}), 0);
    w.r.granted = nullptr;
    w.r.set_event(&e, 0);
    check("a thread of the port's is let go at once", w.r.granted == &host, 1);
    w.r.pulse(&w, 1);
    check("a pulse wakes", w.t[1].state != PassThread::kWaiting, 1);
}

// Where a thread goes in its list: to the front after it lost the CPU, else to the end. The flag for that (+0x76) is gone
// once used (0x8001BF63), at a delay of nothing (0x80019AFD) and at its time's end (0x8001C480)
static void places()
{
    const int inc[] = {0, 0, 0, 1};
    World w(4, inc); // 3 took the CPU from 0
    check("each change of thread is counted", w.r.runs, 2);
    w.r.wait_host();
    check("the one that lost the CPU first", w.runs(), 0);
    w.r.wait_host();
    w.r.wake(&w.t[0], 0, 0);
    w.r.wait_host();
    check("after a wait of its own it is behind the others", w.runs(), 2);

    World d(4, inc); // one that stood by and is displaced: in front of its equals
    d.r.set_base(&d.t[1], 1);
    d.r.set_base(&d.t[2], 1);
    for (int i = 0; i < 3; i++) d.r.wait_host();
    d.r.wake(&d.t[1], 0, 0);
    d.r.wake(&d.t[2], 0, 0);
    d.r.wake(&d.t[3], 0, 1);
    d.r.dispatch();
    check("the highest of three woken in one call", d.runs(), 3);
    d.r.wait_host();
    check("then the one that stood by before", d.runs(), 1);

    for (int how = 0; how < 2; how++) { // its time ends, or it delays for nothing, while a higher one stands by
        World q(4, inc);
        q.r.wait_host();
        q.r.wake(&q.t[3], 0, 0);
        how ? (void)q.r.delay_zero() : q.r.quantum_used(60);
        q.r.dispatch();
        check("the higher one", q.runs(), 3);
        q.r.wait_host();
        check(how ? "after a delay of nothing: to the end" : "after its time was over: to the end", q.runs(), 1);
    }

    World f(4, inc); // a wait begun while another stood by leaves the flag (KiSwapThread does not touch it)
    f.r.wait_host();
    f.r.wake(&f.t[3], 0, 0);
    f.r.wait_host();
    f.r.wait_host();
    f.r.wake(&f.t[3], 0, 0);
    f.r.wake(&f.t[0], 0, 0);
    f.r.dispatch();
    f.r.wait_host();
    check("the one that lost the CPU last", f.runs(), 1);
    f.r.wait_host();
    check("then the one that had lost it before its wait", f.runs(), 0);
}

// KiSetPriorityThread 0x8001C013, KeSetBasePriorityThread 0x800192B7
static void changed_priorities()
{
    const int up[] = {2, 0, 0}, same[] = {0, 0, 0};
    World a(3, up);
    a.r.yield(); // 1 runs, 0 is ready above it
    a.r.set_base(&a.t[0], 1);
    check("a ready one lowered goes into its list, though above the current one", a.r.dispatch(), 0);
    a.r.set_base(&a.t[1], 1);
    check("the current one raised looks for no other", a.r.dispatch(), 0);

    World b(3, up);
    b.r.yield();
    b.r.set_base(&b.t[2], 1); // stands by
    b.r.set_base(&b.t[2], 2);
    b.r.dispatch();
    check("one that stands by and is raised stays", b.runs(), 2);

    World c(3, same);
    c.r.set_base(&c.t[1], 2); // stands by
    c.r.set_base(&c.t[2], 1);
    c.r.set_base(&c.t[1], 1);
    c.r.dispatch();
    check("one that stands by, lowered to a ready one's priority, loses to it", c.runs(), 2);

    World d(3, same);
    d.r.set_base(&d.t[1], 1); // stands by
    d.r.set_base(&d.t[0], -1);
    d.r.dispatch();
    check("the current one lowered: who stands by stays", d.runs(), 1);

    World e(1, same);
    e.r.wait_host();
    e.r.wake(&e.t[0], 0, 2);
    e.t[0].quantum = 10;
    e.r.set_base(&e.t[0], 15);
    check("a boost and a base: 15 at most", e.t[0].priority, 15);
    check("a changed priority begins a new time", e.t[0].quantum, 60);
    e.r.set_base(&e.t[0], 0);
    e.r.wait_host();
    e.r.wake(&e.t[0], 0, 2);
    e.r.set_base(&e.t[0], -16);
    check("-16 leaves nothing of a boost", e.t[0].priority, 1);
}

// What a wait, a yield and a delay do to the time and the boost: KiUnwaitThread 0x8001C135, KiAdjustQuantumThread
// 0x8001999D, NtYieldExecution 0x8001B0E3, KeDelayExecutionThread 0x80019ABE
static void quanta()
{
    const int same[] = {0, 0, 0};
    PassRules r;
    PassThread p;
    p.quantum = 1;
    r.create(&p, false);
    check("a new thread has its full time", p.quantum, 60);
    p.quantum = 10;
    r.wait_host();
    r.wake(&p, 0, 0);
    check("a wake never goes below the base", p.priority, 8);
    r.wait_host();
    r.wake(&p, 0, 2);
    p.quantum = 10;
    r.wait_done();
    check("a wait that did not wait takes a step of the boost at its time's end", p.priority, 9);
    check("and begins a new time", p.quantum, 60);
    r.set_base(&p, 6);
    r.wait_host();
    p.quantum = 30;
    r.wake(&p, 0, 0);
    check("from a base of 14 a wake fills the time", p.quantum, 60);
    p.quantum = 30;
    r.wait_done();
    check("and a wait costs nothing", p.quantum, 30);
    r.set_base(&p, 0);
    r.wait_host();
    p.priority = 16;
    p.quantum = 5;
    r.wake(&p, 0, 1);
    check("from 16 up there is no boost and no step", p.priority, 16);

    World s(3, same);
    s.r.set_base(&s.t[1], 1); // stands by
    s.t[0].quantum = 10;
    s.r.wait_done();
    s.r.dispatch();
    check("its time ends at a wait: who stands by stays", s.runs(), 1);

    for (int how = 0; how < 2; how++) {
        World w(2, same);
        w.r.wait_host();
        w.r.wake(&w.t[0], 0, 2);
        w.r.dispatch();
        w.t[0].quantum = 10;
        check("the other one", how ? w.r.delay_zero() : w.r.yield(), 1);
        check(how ? "a delay of nothing ends the boost" : "a yield takes one step of it", w.t[0].priority, how ? 8 : 9);
        check("a new time", w.t[0].quantum, 60);
    }
}

// Suspended between being chosen and running
static void suspended_standby()
{
    const int same[] = {0, 0, 0, 0};
    World w(4, same);
    w.r.set_base(&w.t[1], 1); // stands by
    w.r.suspend(&w.t[1]);
    check("it does not take over, nor does an equal", w.r.dispatch(), 0);
    check("it is suspended", w.t[1].state, PassThread::kSuspended);
    w.r.wait_host();
    w.r.wake(&w.t[0], 0, 0);
    w.r.wait_host();
    check("the current one had not lost the CPU: to the end", w.runs(), 3);

    World v(3, same);
    v.r.set_base(&v.t[1], 1);
    v.r.suspend(&v.t[1]);
    v.r.wait_host();
    check("nor when the current one waits", v.runs(), 2);
    check("it is suspended then too", v.t[1].state, PassThread::kSuspended);
    v.r.suspend(&v.t[1]);
    const int quantum = v.t[1].quantum;
    v.r.resume(&v.t[1]);
    check("the first of two resumes does nothing", v.t[1].quantum, quantum);
}

// What the waits of a program's objects leave behind them, and the increments of what ends them
static void wait_ends()
{
    const int same[] = {0, 0, 0};
    World w(2, same);
    PassThread *const zero = &w.t[0], *const one = &w.t[1];
    Object timer = {9}, manual = {8}, a = {1}, b = {1}, n = {0}, s = {5, {}, 1, {}, 9};
    void *const ab[] = {&a, &b};
    w.r.wait_object(zero, &timer, 0);
    w.r.timer_expired(&timer);
    check("a timer that lets one through is used up", timer.state, 0);
    check("its increment is 0", zero->priority, 8);
    w.r.wait_object(one, &manual, 0);
    w.r.timer_expired(&manual);
    check("the other kind stays", manual.state, 1);
    check("0 runs", w.runs(), 0);
    w.r.wait_objects(zero, ab, 2, false, 0);
    w.r.set_event(&b, 1);
    check("a wait for one of two: the place of the one set", zero->status, 1);
    w.r.dispatch();
    check("0 again", w.runs(), 0);
    w.r.wait_time(zero, 0);
    w.r.set_event(&a, 1);
    check("a later wait does not end by an object of the one before", waits(*zero), 1);
    check("which stays set", a.state, 1);
    w.r.wake(zero, 0, 0);
    b.state = 1;
    zero->quantum = 60;
    w.r.wait_host(); // 1 is away
    check("0 has the CPU", w.runs(), 0);
    check("all of two at once", w.r.satisfied(zero, ab, 2, true), 1);
    check("both are used up", a.state + b.state, 0);
    check("such a wait costs 10 units too", zero->quantum, 50);
    w.r.wait_object(zero, &n, 0);
    w.r.set_event(&n, 2);
    check("the signal's increment", zero->priority, 10);
    int32_t before;
    check("a semaphore is not taken from by a release", w.r.release_semaphore(&s, 1, -1, before), PassRules::kLimitExceeded);
    check("it is as it was", s.state, 1);
    w.r.set_base(zero, 1);
    w.r.set_base(zero, -16);
    w.r.set_base(zero, 0);
    w.r.wait_time(zero, 5);
    w.r.expire(5);
    check("a time's end gives no boost", zero->priority, 8);

    PassThread host;
    w.r.wait_object(&host, &a, 0);
    check("a wait of the port's thread does not touch the current one", w.runs(), 0);
    const int k1 = 0, k2 = 0;
    w.r.wake(one, 0, 0);
    w.r.wait_key(zero, &k1);
    w.r.wait_key(one, &k2);
    w.r.pulse(&k2, 0);
    check("a pulse reaches its own key only", waits(*zero), 1);
    check("wherever that waits", waits(*one), 0);
}

static void mutants_left()
{
    const int same[] = {0, 0, 0};
    World w(3, same);
    PassThread *const zero = &w.t[0], *const one = &w.t[1], *const two = &w.t[2];
    Object m = {2, {}, 1}, k = {2, {}, 1}, gone = {2, {}, 1};
    int32_t before;
    w.r.wait_object(zero, &m, 0);
    w.r.wait_host();
    w.r.wait_object(one, &m, 0);
    w.r.wake(zero, 0, 0);
    w.r.release_mutant(zero, &m, before);
    check("a mutant's increment is 1", one->priority, 9);
    check("who released it has none", (long)zero->mutants.size(), 0);
    w.r.dispatch();
    w.r.release_mutant(one, &m, before);
    check("released with nobody waiting: no owner", m.owner == nullptr, 1);
    w.r.wait_object(one, &m, 0);
    w.r.wait_object(one, &k, 0);
    w.r.wait_host();
    w.r.wait_object(w.r.current, &k, 0);
    check("two waits for the second one", waits(*two), 1);
    w.r.wake(one, 0, 0);
    while (w.r.current != one) w.r.wait_host();
    w.r.end();
    check("ended", one->state, PassThread::kEnded);
    check("the end's increment is 1 too", two->priority, 9);
    check("each of its mutants is left", m.state + m.abandoned, 2);
    check("without an owner", m.owner == nullptr, 1);
    check("released by one who does not have it: it says that it was left", w.r.release_mutant(two, &m, before), PassRules::kAbandoned);
    check("the wait was told", two->status, PassRules::kAbandoned);
    w.r.wait_host();
    w.r.wake(two, 0, 0);
    check("the next wait is not", two->status, 0);
    while (w.r.current != two) w.r.wait_host();
    w.r.wait_object(two, &m, 0);
    check("the other one tells the same", two->status, PassRules::kAbandoned);
    w.r.wait_object(two, &gone, 0);
    check("once", two->status, 0);
    const size_t had = two->mutants.size();
    w.r.mutant_gone(&gone);
    check("one whose memory is freed is nobody's", (long)(had - two->mutants.size()), 1);
}

// Random calls, with what must always hold after each: one current thread if any can run, none ready above it once the
// kernel call is over (a yield to a lower one apart), and each thread in one place only
static void random_calls()
{
    srand(1);
    for (int round = 0; round < 300; round++) {
        const int inc[] = {0, 1, 1, -2, 0};
        World w(5, inc);
        Object e = {(uint8_t)(round & 1), {}, 0};
        int64_t now = 1;
        for (int step = 0; step < 400; step++) {
            PassThread *c = w.r.current, *t = &w.t[rand() % 5];
            bool yielded = false;
            switch (rand() % 12) {
            case 0: if (c) w.r.wait_object(c, &e, rand() % 2 ? now + rand() % 20 : 0); break;
            case 1: if (c) w.r.wait_time(c, now + 1 + rand() % 20); break;
            case 2: w.r.set_event(&e, rand() % 3); e.state = 0; break;
            case 3: if (c) w.r.suspend(t); break;
            case 4: w.r.resume(t); break;
            case 5: w.r.set_base(t, rand() % 6 - 3 + (rand() % 8 == 0 ? 16 : 0)); break;
            case 6: if (c) yielded = w.r.yield(); break;
            case 7: if (c) w.r.delay_zero(); break;
            case 8: w.r.quantum_used(rand() % 30); break;
            case 9: if (c) w.r.wait_done(); break;
            default: w.r.expire(now += rand() % 5); break;
            }
            w.r.granted = nullptr;
            if (!yielded) w.r.dispatch();
            int running = 0, best = -1;
            for (PassThread &x : w.t) {
                running += x.state == PassThread::kRunning;
                if (x.state == PassThread::kReady && !x.suspended && x.priority > best) best = x.priority;
            }
            const bool ok = running == (w.r.current ? 1 : 0) && (w.r.current || best < 0) && !(w.r.standby && !yielded);
            if (!ok) {
                check("random calls: the invariants", round * 1000 + step, -1);
                return;
            }
        }
    }
    check("random calls", 1, 1);
}

// KeWaitForMultipleObjects 0x80019BD8, KiWaitTest 0x8001C223, KePulseEvent 0x8001A6B6
static void several_objects()
{
    const int inc[] = {0, 1, 2, -1};
    World w(4, inc);
    Object a = {1}, b = {1}, n = {0}, s = {5, {}, 0, {}, 2};
    void *const ab[] = {&a, &b}, *const bns[] = {&b, &n, &s};
    b.state = 1;
    check("one of two is set: no wait", w.r.wait_objects(w.r.current, ab, 2, false, 0), 1);
    check("the status says which", w.r.current->status, 1);
    check("it is used up", b.state, 0);
    b.state = 1;
    check("all of two: one is missing", w.r.satisfied(w.r.current, ab, 2, true), 0);
    check("nothing is taken", b.state, 1);
    w.r.wait_objects(w.r.current, ab, 2, true, 0);   // 2 waits for a and b
    w.r.wait_objects(w.r.current, bns, 3, false, 0); // b is free: 1 takes it
    check("the wait for all has not taken what it found", w.runs(), 1);
    w.r.wait_objects(w.r.current, bns, 3, false, 0);
    check("now 1 waits", waits(w.t[1]), 1);
    w.r.set_event(&a, 1);
    check("a wait for all goes on waiting", waits(w.t[2]), 1);
    check("and leaves the event set", a.state, 1);
    w.r.set_event(&b, 1); // the first that waits for it is 2, for all: both are free now
    check("a wait for all ends with its last object", waits(w.t[2]), 0);
    check("whose place is the status", w.t[2].status, 1);
    check("both are used up", a.state + b.state, 0);
    check("1 still waits", waits(w.t[1]), 1);
    int32_t before;
    check("a semaphore over its limit", w.r.release_semaphore(&s, 1, 3, before), PassRules::kLimitExceeded);
    check("is left as it was", s.state, 0);
    check("a semaphore within it", w.r.release_semaphore(&s, 1, 2, before), 0);
    check("ends a wait for one of several", waits(w.t[1]), 0);
    check("at its place", w.t[1].status, 2);
    check("one is left of it", s.state, 1);
    w.r.dispatch(); // 2
    w.r.wait_object(w.r.current, &n, 0);
    w.r.wait_object(w.r.current, &n, 0);
    check("a pulse", w.r.pulse_event(&n, 1), 0);
    check("lets all go that wait now", waits(w.t[1]) + waits(w.t[2]), 0);
    check("and leaves it unset", n.state, 0);
    w.r.dispatch();
    w.r.wait_objects(w.r.current, bns, 3, true, 50);
    w.r.expire(60);
    check("a wait for several runs into its time", w.t[2].status, PassRules::kTimeout);
}

// KeReleaseMutant 0x8001A7E0, a thread's end 0x80019517
static void mutants()
{
    const int inc[] = {0, 1, -1};
    World w(3, inc);
    Object m = {2, {}, 1};
    PassThread *const one = &w.t[1], *const zero = &w.t[0], *const low = &w.t[2];
    int32_t before;
    check("free: taken", w.r.wait_object(one, &m, 0), 1);
    check("its owner", m.owner == one, 1);
    check("taken again by its owner", w.r.wait_object(one, &m, 0), 1);
    check("counted down", m.state, -1);
    check("it has it once", (long)one->mutants.size(), 1);
    check("released by another", w.r.release_mutant(zero, &m, before), PassRules::kMutantNotOwned);
    w.r.wait_host(); // 1 is away, 0 runs
    check("taken: a wait", w.r.wait_object(zero, &m, 0), 0);
    check("low runs", w.runs(), 2);
    w.r.wake(one, 0, 0);
    w.r.dispatch();
    w.r.release_mutant(one, &m, before);
    check("one release of two", waits(*zero), 1);
    w.r.release_mutant(one, &m, before);
    check("the second gives it to the one that waits", waits(*zero), 0);
    check("who owns it", m.owner == zero, 1);
    check("the state before", before, 0);
    w.r.wait_object(one, &m, 0);
    check("0 has the CPU", w.runs(), 0);
    w.r.end();
    check("an owner's end gives it to the next", m.owner == one, 1);
    check("whose wait says so", one->status, PassRules::kAbandoned);
    check("told once", m.abandoned, 0);
    w.r.dispatch();
    w.r.end();
    check("left with nobody waiting", m.state, 1);
    w.r.wait_object(low, &m, 0);
    check("the next to take it is told", low->status, PassRules::kAbandoned);
}

int main()
{
    priorities();
    order();
    preemption();
    boosts();
    time_slices();
    yields();
    suspends();
    objects();
    several_objects();
    mutants();
    times();
    places();
    changed_priorities();
    quanta();
    suspended_standby();
    wait_ends();
    mutants_left();
    random_calls();
    printf("pass rules: %d checks, %d wrong\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
