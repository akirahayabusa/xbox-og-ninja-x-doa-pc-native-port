// The events, semaphores and mutants a program has handles of (NtCreateEvent...), with the pass scheduler: objects of the
// port's own, as those in the program's memory, so that the scheduler knows who waits for what and whom a signal wakes
// (project/docs/49 §5.4 A). Without the scheduler they are Windows' objects (k_sync.cpp) and nothing here is used.
//
// The handle itself is Windows' still, of an event nobody signals: a number no other handle has, that NtClose and
// NtDuplicateObject treat as any. Files and threads are Windows' objects; a wait for them together with the program's own
// goes through a stand-in for each (docs/49 §12.7).
#pragma once

#include "kernel/xboxkrnl.h"

#include <memory>

namespace handles {

struct Object {
    // As the console's kernel has it: the header; a semaphore's limit at +0x10; a mutant's owner at +0x18, abandoned at +0x1C
    alignas(8) uint8_t body[0x20] = {};
    std::string name;
    ~Object(); // its last handle is closed
    XDISPATCHER_HEADER *header() { return (XDISPATCHER_HEADER *)body; }
};

bool start(); // before the scheduler's start: the thread for Windows' waits; false: there is none (logged)
void stop();  // the scheduler did not start after all

// 0, STATUS_OBJECT_NAME_EXISTS (with a handle of that one) or an error. limit: a semaphore's; owned: a mutant's
NTSTATUS create(HANDLE *handle, uint8_t type, int32_t state, int32_t limit, bool owned, const std::string &name);
std::shared_ptr<Object> find(HANDLE handle); // null: not one of these
// The object if it is of this kind (an event: either type); else why not
NTSTATUS get(HANDLE handle, uint8_t type, std::shared_ptr<Object> &object);
void duplicated(HANDLE from, HANDLE to);
void closed(HANDLE handle);

// True: the wait is over, `status` its result. False: a single handle that is none of these, which the caller waits for
bool wait(const HANDLE *list, uint32_t count, bool all, bool alertable, const LARGE_INTEGER *timeout, NTSTATUS &status);

// The program's event given to a file call, cleared as the console's file calls begin (0x80016DCD, 0x80017670); null: not
// one of these (the scheduler is off, or it is Windows')
std::shared_ptr<Object> file_event(HANDLE event);

// The event of a file call that Windows may complete later: `host` is what the call is given for it
class IoEvent {
public:
    explicit IoEvent(HANDLE event);
    ~IoEvent();
    void returned(NTSTATUS status); // what the call returned
    HANDLE host;

private:
    std::shared_ptr<Object> object_;
    IoEvent(const IoEvent &) = delete;
    IoEvent &operator=(const IoEvent &) = delete;
};

} // namespace handles
