// The pass scheduler: which of the game's threads runs is decided by the console's rules (kernel/pass_rules.h), not by
// Windows' priorities (project/docs/49; --pass-scheduler, off by default).
//
// There is one pass. Only the game thread that holds it runs the game's code or the port's code standing in for its
// libraries; every other one sleeps on an event of its own until it is given the pass. The threads that do what the console
// does in an interrupt (vertical blank, DPCs) and the port's own helpers need none.
//
// Where the pass is given up: in the game's own waits, in the port's waits that stand for one of the console's (HostWait:
// files, Present, the vertical blank, the GPU's answers), and at the end of a kernel or library call when a thread of a
// higher priority has become ready meanwhile. Never with a lock of the port's held, never at IRQL 2 or above.
#pragma once

#include "kernel/xboxkrnl.h"

#include <atomic>
#include <vector>

struct XThread;

namespace pass {

extern bool g_on;                          // set once, before the first game thread
extern volatile uint8_t g_switch_due; // another thread should take over at the next chance
inline bool on() { return g_on; }
extern DWORD_PTR g_aside_mask; // the CPUs beside the game's, for what is not the game's code (0: threads stay where they are)
inline bool moves() { return g_on && g_aside_mask; }
enum Move { kMoveWait, kMoveWork, kMoveAlertable, kMoveInterrupt, kMoveEnd, kMoves };
extern std::atomic<uint32_t> g_moves[kMoves]; // --pass-trace: the times a thread left the game's CPU, by what for
inline void count_move(Move why) { g_moves[why].fetch_add(1, std::memory_order_relaxed); }
int level(const XThread *t, int games); // Windows' level for the thread; `games`: the one the game's priority gives it

bool start(); // --pass-scheduler; false: not possible here (logged)

// A game thread's life. created: it may run once the rules let it; wait_first: it waits for that, on itself
bool starts_aside(XThread *t); // a new thread of the game's: its start is beside the game's CPU (kthread_create)
void created(XThread *t, bool suspended);
void wait_first(XThread *t);
void ended(XThread *t); // no more game code on it

void check_slow();
inline void check() { if (g_switch_due) check_slow(); } // the end of a kernel or library call

// The thread waits in the host for something that is a wait on the console too. Nothing where it holds no pass.
class HostWait {
public:
    explicit HostWait(int increment = 1); // the priority increment of the console's wake: 1 for a disk, an event
    ~HostWait();
    int increment;

private:
    XThread *me_;
    HostWait(const HostWait &) = delete;
    HostWait &operator=(const HostWait &) = delete;
};

// Work of the host's the console does not have (a shader compiled), that touches nothing of the game's: a thread that comes
// before this one by the console's rules takes over meanwhile, as in the game's code; the work goes on beside it, and at
// its end this thread waits for its turn. No lock another game thread takes may be held over it.
class HostWork {
public:
    HostWork();
    ~HostWork();

private:
    XThread *me_;
    HostWork(const HostWork &) = delete;
    HostWork &operator=(const HostWork &) = delete;
};

// The kernel's calls
NTSTATUS wait_objects(void *const *objects, size_t count, bool all, bool alertable, const LARGE_INTEGER *timeout);
inline NTSTATUS wait_object(void *object, bool alertable, const LARGE_INTEGER *timeout)
{
    return wait_objects(&object, 1, false, alertable, timeout);
}
void wait_satisfied(); // a wait of the host's that was over at once
NTSTATUS delay(bool alertable, const LARGE_INTEGER *interval);
NTSTATUS yield();
int32_t set_event(void *object, int increment);
void timer_expired(void *object);
int32_t pulse_event(void *object, int increment);
NTSTATUS release_semaphore(void *object, int increment, int32_t adjustment, int32_t &before);
NTSTATUS release_mutant(void *object, int32_t &before);
void own_mutant(void *object); // made with this thread as its owner
void mutant_gone(void *object); // it is freed: no thread has it any more
int set_base_priority(XThread *t, int increment);
void set_boost_off(XThread *t, bool off);
NTSTATUS suspend(XThread *t, uint32_t *before);
void resume(XThread *t, uint32_t *before);

// A wait of the port's own: until `done`, looked at now and after each pulse of the same key
void wait_until(const void *key, bool (*done)(const void *), const void *what);
void pulse(const void *key, int increment);

// An asynchronous file call's completion routine: Windows runs it in the middle of the thread's wait, without the pass
void *apc_routine(void *routine, void *&context);
void apc_not_queued(void *routine, void *context); // the call failed at once: what apc_routine made is given back

void check_game_cpu(const XThread *t, const char *when); // --pass-check: one with the pass is on the game's CPU
[[noreturn]] void stop_here(); // the thread waits for the program's end (on or off)
void dump();                   // the threads' places, to the log

} // namespace pass
