// Per-thread Xbox state.
//
// Xbox code addresses its KPCR through fs. Windows keeps its TEB in fs and needs it, so instead of
// swapping fs, the loader rewrites the few fs:[disp32] instructions that read Xbox-only KPCR fields so
// they read Windows TLS slots (TEB TlsSlots at fs:[0xE10 + 4*i]) instead. fs:[0] (SEH chain) has the same
// meaning on both and is left alone. Fields remapped (from the disassembly of this XBE, see NOTES.md):
//   fs:[0x04]  NtTib.StackBase, used by XAPI as the TLS array  -> slot: TlsData + TlsDataSize
//   fs:[0x20]  KPCR.Prcb                                       -> slot: fake KPRCB
//   fs:[0x24]  KPCR.Irql (byte)                                -> slot: current IRQL
//   fs:[0x28]  KPRCB.CurrentThread                             -> slot: fake KTHREAD/ETHREAD
//   fs:[0x58]  KPRCB.DpcRoutineActive                          -> slot: 1 while a DPC runs
#pragma once

#include "common.h"
#include "kernel/pass_rules.h"

#include <atomic>
#include <vector>

class Xbe;

enum XSlot { XSLOT_TLS_ARRAY, XSLOT_PRCB, XSLOT_IRQL, XSLOT_THREAD, XSLOT_DPC_ACTIVE, XSLOT_COUNT };

// Xbox structure offsets read by game/XAPI code.
constexpr uint32_t KTHREAD_TLS_DATA = 0x28;        // KTHREAD.TlsData
constexpr uint32_t ETHREAD_UNIQUE_THREAD = 0x12C;  // ETHREAD.UniqueThread (XAPI GetCurrentThreadId)
constexpr uint32_t ETHREAD_START_ADDRESS = 0x130;  // ETHREAD.StartAddress
constexpr uint32_t KTHREAD_HAS_TERMINATED = 0x04;  // KTHREAD.HasTerminated (byte): XAPI GetExitCodeThread tests it
constexpr uint32_t ETHREAD_EXIT_STATUS = 0x120;    // ETHREAD.ExitStatus, read when HasTerminated (else STILL_ACTIVE)
constexpr uint32_t KPRCB_DEBUG_MONITOR = 0x250;    // checked for a debugger; 0 = none

struct XThread {
    // Fake ETHREAD (KTHREAD is its first member). Must stay first: the kernel hands out &ethread as
    // the KTHREAD pointer and maps it back with xthread_from_kthread.
    alignas(16) uint8_t ethread[0x200];
    alignas(16) uint8_t prcb[0x300]; // fake KPRCB, +0 CurrentThread
    uint8_t *tls_data = nullptr;
    uint32_t tls_size = 0;
    HANDLE host_handle = nullptr; // real handle owned by the loader (duplicated)
    DWORD host_tid = 0;
    uint8_t irql = 0;
    bool holds_dispatch_lock = false;
    bool cdecl_entry = false; // start_routine is the XBE entry point (cdecl, no arguments)
    int base_priority = 0; // Xbox priority increment
    bool boost_disabled = false; // KeSetDisableBoostThread: the game turned its priority boosts off
    bool off_game_cpu = false;   // a thread of the port's beside the game's CPU (game_cpu::leave): the order is not its
    bool device_interrupts = false; // one of the port's on it for a device's interrupt only (device_interrupt_thread)
    std::atomic<bool> in_host{false}; // it starts or ends: Windows' work, at the top level (k_thread.cpp host_part)
    std::atomic<uint8_t> lent{0}; // it runs at a waiter's priority until it leaves these locks (Lent bits, lend_priority)
    std::atomic<uint64_t> priorities_logged{0}; // a bit for each base priority the log named (KeSetBasePriorityThread)
    XThread *next = nullptr; // the list of all of them, newest first (xthread.cpp)
    // A new thread kept suspended behind its creator until the creator waits (kernel/k_thread.cpp creator_first): the
    // creator (held_by) and its count of such threads (held), under k_thread.cpp's lock; held is read unlocked by its own
    // thread, which alone adds to it.
    XThread *held_by = nullptr;
    HANDLE hold_timer = nullptr;
    LARGE_INTEGER held_since = {}; // when it was kept back (the log's "let go after ... ms")
    volatile long held = 0;
    PassThread pass;         // its place in the pass scheduler, and what it sleeps on there (kernel/pass.h)
    HANDLE pass_go = nullptr;
    int64_t pass_given = 0;   // --pass-trace: when its pass_go was set, whether by a game thread; how long it took to run, by
    uint8_t pass_given_by = 0; // [0] another thread, [1] a game thread, [2] the pass's clock
    int64_t pass_handoff_time[3] = {}, pass_handoff_longest[3] = {};
    uint32_t pass_handoffs[3] = {};
    int64_t delay_over_time = 0, delay_asked = 0; // --pass-trace: the delays' time beyond what was asked, what was asked
    uint32_t delays = 0;
    bool pass_owed = false;   // it waits for pass_go: each time it gets the pass then, the event is set once, and taken once
    bool pass_frozen = false; // it lost the pass in the middle of the game's code: suspended there until it has it again
    bool pass_host_work = false; // in a pass::HostWork (under the scheduler's lock): it may lose the pass and work on
    std::atomic<bool> pass_low{false}; // there, and has given up the pass: at the level the game gave it (pass::level)
    uint8_t pass_aside = 0;   // beside the game's CPU for the host's work: how many of those it is in (kernel/pass.cpp aside)
    uint32_t pass_floor = 0;  // its stack where the game's code began (--pass-check)
    // Its waits so far, and whether a read it started is done and waits for one of them to be told (kernel/k_file.cpp
    // read_after_wait)
    std::atomic<uint32_t> waits{0};
    std::atomic<bool> reads_to_tell{false};
    std::atomic<uint32_t> away{0};       // odd: it waits (ThreadAway, below); any change: it waited meanwhile
    uint8_t away_depth = 0;              // its own: ThreadAways inside one another
    std::atomic<bool> suspended{false};  // by the game, another thread's doing (kernel/k_thread.cpp)
    uint32_t start_routine = 0, start_context = 0, system_routine = 0;
    char name[32] = {};
};

// The thread has ended: HasTerminated and ExitStatus in its ETHREAD, which XAPI's GetExitCodeThread and
// WaitForSingleObject-on-a-thread paths read (Ninja Gaiden Black polls a worker thread's exit this way).
void xthread_mark_terminated(XThread *t, NTSTATUS exit_status);
bool xthread_init_slots();                 // allocate the TLS slots; call once before patching
uint32_t xthread_slot_fs_offset(XSlot s);  // fs displacement of a slot
XThread *xthread_create_context(uint32_t tls_size);
void xthread_bind(XThread *t);             // make t the current thread's Xbox context
XThread *xthread_current();                // current context, creating one for stray threads
XThread *xthread_current_or_null();
XThread *xthread_first();                  // all contexts ever made, by XThread::next (never freed)
XThread *xthread_from_kthread(const void *kthread);
XThread *xthread_from_handle(HANDLE h);
XThread *xthread_by_tid(DWORD host_tid);
void xthread_register(XThread *t);
std::vector<XThread *> xthread_all();
bool strict_thread_order(); // the game relies on the console's thread order and has it here (kernel/k_thread.cpp)
int host_priority(int32_t xbox_increment); // the host's level for an Xbox base priority increment (kernel/k_thread.cpp)
void restore_host_priority(XThread *t);    // the host's level it should have now
void enter_interrupt_level();              // the calling thread does a console interrupt's work: above every game thread
bool interrupt_level_above();              // can that be above THREAD_PRIORITY_TIME_CRITICAL here (tried out)
void device_interrupt_thread();            // the calling thread of the port's calls a device's interrupt routines
// A lock of the port's own (the console has none there) held by a game thread of a low priority: waiting for it must not
// let the threads between the two run. The waiter calls lend_priority(holder) before it sleeps and give_back_priority of the
// same holder once it has the lock; every holder calls give_back_priority for itself after it left the lock.
enum Lent : uint8_t { kLentDispatch = 1, kLentVoices = 2 }; // for which lock; a thread can hold both
void lend_priority(XThread *holder, Lent lock);
void give_back_priority(XThread *holder, Lent lock);
void xthread_set_dpc_active(bool active);
void xthread_set_irql_slot(uint8_t irql); // the KPCR.Irql the game reads through fs:
inline void *xthread_kthread(XThread *t) { return t->ethread; }

// The current thread waits, as it would on the console: it leaves the CPU to the others of its own will. What only holds it
// up here (the log's file, a lock of the port's, Windows giving its CPU to another program) is no such wait. For the reads'
// ends (kernel/k_file.cpp read_told_late), with and without the pass scheduler.
class ThreadAway {
public:
    ThreadAway() : me_(xthread_current_or_null())
    {
        if (me_ && !me_->away_depth++) me_->away++;
    }
    ~ThreadAway()
    {
        if (me_ && !--me_->away_depth) me_->away++;
    }

private:
    XThread *me_;
    ThreadAway(const ThreadAway &) = delete;
    ThreadAway &operator=(const ThreadAway &) = delete;
};

// IRQL emulation (irql.cpp). Raising to DISPATCH_LEVEL (2) or above takes a global lock, which gives the
// mutual exclusion that code written for the single-CPU Xbox gets from raising IRQL.
uint8_t xthread_raise_irql(uint8_t new_irql);
void xthread_lower_irql(uint8_t new_irql);
// A device's interrupt routine (or its DPC's callback) called at that IRQL. On a thread device_interrupt_thread made so:
// on the game's CPU for the call only (irql.cpp)
class DeviceInterrupt {
public:
    explicit DeviceInterrupt(uint8_t irql);
    ~DeviceInterrupt();

private:
    uint8_t old_;
    bool moved_;
    DeviceInterrupt(const DeviceInterrupt &) = delete;
    DeviceInterrupt &operator=(const DeviceInterrupt &) = delete;
};
// Around a wait that blocks: under the pass scheduler a thread at DISPATCH_LEVEL or above does not wait holding that lock
class DispatchAside {
public:
    DispatchAside();
    ~DispatchAside();

private:
    XThread *me_ = nullptr;
    DispatchAside(const DispatchAside &) = delete;
    DispatchAside &operator=(const DispatchAside &) = delete;
};

// Rewrite fs:[disp32] accesses in the mapped image's code sections. Returns the number patched.
int patch_fs_accesses(const Xbe &xbe);
