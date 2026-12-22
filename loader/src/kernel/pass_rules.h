// Who runs: the console kernel's rules for its threads, as plain data (project/docs/49). No Windows, no game: what the
// pass scheduler (kernel/pass.cpp) does on the host is decided here, and tests/pass_rules_test.cpp checks it alone.
//
// Written from the 5838 kernel's code (addresses at each function); the console has one CPU and three places for a thread
// that can run: current (it runs), standby (it takes over as soon as the current one's kernel call or time ends) and the
// ready lists, one for each priority.
#pragma once

#include <cstdint>
#include <vector>

struct PassThread {
    enum State : uint8_t {
        kNew,       // not in the scheduler
        kReady,     // in the list of its priority
        kStandby,   // chosen to run next
        kRunning,   // the current one
        kWaiting,   // for an object, a time or the host
        kSuspended, // could run, but is suspended
        kEnded
    };
    State state = kNew;
    bool foreign = true;     // a thread of the port's that waits for an object: no priority, let go at once
    bool boost_off = false;  // KTHREAD.DisableBoost (+0x73)
    bool preempted = false;  // it lost the CPU: back to the front of its list, not the end (+0x76)
    int8_t saturation = 0;   // KeSetBasePriorityThread with 16 or more, -16 or less (+0x31): 1, -1
    int base = 8;            // BasePriority (+0x70); the process's own is 8 (KeInitializeProcess, 0x8001C861)
    int priority = 8;        // Priority (+0x32): the base and what a wake added
    int quantum = 60;        // what is left of its time, in thirds of a millisecond (+0x6C)
    int suspended = 0;       // SuspendCount (+0x75)
    int32_t status = 0;      // how its last wait ended
    const void *object = nullptr; // what it waits for; null: only for a time, for the host, or for `objects`
    std::vector<void *> objects;  // a wait for several of the program's objects
    bool all = false;             // ... for all of them at once, else for one
    bool abandoned = false;       // a mutant it got was left by a thread that ended (+0x50: the wait's status gets 0x80)
    std::vector<void *> mutants;  // the ones it has (+0x10)
    int64_t due = 0;         // when the wait ends anyway (the caller's clock); 0: never
    void *owner = nullptr;   // the scheduler's
    PassThread *prev = nullptr, *next = nullptr; // its ready list
    PassThread *grant_next = nullptr;
    int64_t ready_at = 0, ready_time = 0; // with a clock: since when it could run without running; that time, summed
};

class PassRules {
public:
    static constexpr int kQuantum = 60;    // KPROCESS.ThreadQuantum (0x8001AF14): 20 ms; no game sets another (docs/49 Q7)
    static constexpr int kWaitCharge = 10; // what a wait costs of it
    static constexpr int32_t kTimeout = 0x102;
    static constexpr int32_t kAbandoned = 0x80;
    static constexpr int32_t kMutantNotOwned = (int32_t)0xC0000046;
    static constexpr int32_t kLimitExceeded = (int32_t)0xC0000047;

    PassThread *current = nullptr;
    PassThread *standby = nullptr;
    uint32_t runs = 0;             // how often another thread began to run
    PassThread *granted = nullptr; // threads that may go on since the caller last took this list (grant_next)
    int64_t (*clock)() = nullptr;  // tests: with one, each thread's ready_time is kept

    void create(PassThread *t, bool suspended);
    void end(); // the current one ends

    // Between kernel calls: the standby one takes over from the current. False: there is none
    bool dispatch();

    // The current one's own calls. True: it does not run on now (not current, or not any more)
    bool yield();      // NtYieldExecution; false: nothing else to run
    bool delay_zero(); // KeDelayExecutionThread whose time is already over
    void wait_done();  // a wait that was satisfied at once, or had no time to wait
    void wait_host();  // it waits for something of the host's; wake() ends it
    void quantum_used(int units); // time it ran

    int set_base(PassThread *t, int increment); // KeSetBasePriorityThread: the increment before
    int suspend(PassThread *t);                 // the count before; -1: it is at its limit, unchanged
    int resume(PassThread *t);                  // the count before

    // Objects of the program's memory: a DISPATCHER_HEADER, Type at +0 and SignalState at +4; a semaphore's limit at +0x10,
    // a mutant's owner (here a PassThread) at +0x18 and whether it was abandoned at +0x1C
    bool wait_object(PassThread *t, void *object, int64_t due) { return wait_objects(t, &object, 1, false, due); }
    // True: satisfied at once, status says by which (its place; kAbandoned besides for a mutant whose owner ended)
    bool wait_objects(PassThread *t, void *const *objects, size_t count, bool all, int64_t due);
    bool satisfied(PassThread *t, void *const *objects, size_t count, bool all); // a wait without time
    void wait_time(PassThread *t, int64_t due);
    void wait_key(PassThread *t, const void *key);              // the port's own: until pulse(key)
    int32_t set_event(void *object, int increment);             // KeSetEvent: the state before
    void timer_expired(void *object);
    int32_t pulse_event(void *object, int increment);           // KePulseEvent: the state before
    // KeReleaseSemaphore, KeReleaseMutant by t. 0, or why not; before: the state
    int32_t release_semaphore(void *object, int increment, int32_t adjustment, int32_t &before);
    int32_t release_mutant(PassThread *t, void *object, int32_t &before);
    void own_mutant(PassThread *t, void *object); // made with an owner
    void mutant_gone(void *object);               // its memory is freed
    void pulse(const void *key, int increment);
    void wake(PassThread *t, int32_t status, int increment);
    int64_t expire(int64_t now); // ends the waits due by now; when the next is due, 0: none is

private:
    PassThread *head_[32] = {}, *tail_[32] = {};
    std::vector<PassThread *> waiting_; // in the order their waits began

    void insert(PassThread *t, bool front);
    void unlink(PassThread *t);
    PassThread *find_ready(int lowest);
    void ready(PassThread *t);
    void run(PassThread *t);
    void leave_cpu();
    void set_priority(PassThread *t, int priority);
    void wait_test(void *object, int increment);
    void take(PassThread *t, void *object);
};
