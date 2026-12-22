#include "kernel/handles.h"

#include "kernel/pass.h"
#include "xthread.h"

#include <mutex>
#include <unordered_map>
#include <vector>

namespace handles {
namespace {

std::mutex g_lock; // the table; never held over a call of the scheduler's
auto &g_objects = *new std::unordered_map<HANDLE, std::shared_ptr<Object>>; // not taken down at the end

bool is_event(uint8_t type) { return type == XOBJ_EVENT_NOTIFICATION || type == XOBJ_EVENT_SYNCHRONIZATION; }

// A thread's handle in a wait with the program's own objects: an event of the port's that Windows sets when the thread has
// ended. That stays so, whoever waits for it: nothing is lost with the stand-in. Not for a file, whose handle is unset again
// when its next call begins (Windows would not end the wait on it then; the stand-in would). None of the games waits so
// (docs/49 Q1).
struct StandIn {
    Object object;
    PTP_WAIT wait = nullptr;

    bool start(HANDLE handle)
    {
        const DWORD r = WaitForSingleObject(handle, 0);
        if (r == WAIT_FAILED) return false;
        object.header()->SignalState = r == WAIT_OBJECT_0;
        if (r == WAIT_OBJECT_0) return true;
        wait = CreateThreadpoolWait([](PTP_CALLBACK_INSTANCE, void *o, PTP_WAIT, TP_WAIT_RESULT) { pass::set_event(o, 1); },
                                    object.body, nullptr);
        if (wait) SetThreadpoolWait(wait, handle, nullptr);
        return wait != nullptr;
    }
    ~StandIn()
    {
        if (!wait) return;
        SetThreadpoolWait(wait, nullptr, nullptr);
        WaitForThreadpoolWaitCallbacks(wait, TRUE);
        CloseThreadpoolWait(wait);
    }
};

} // namespace

Object::~Object()
{
    if (header()->Type == XOBJ_MUTANT) pass::mutant_gone(body);
}

NTSTATUS create(HANDLE *handle, uint8_t type, int32_t state, int32_t limit, bool owned, const std::string &name)
{
    HANDLE h = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!h) return XSTATUS_NO_MEMORY;
    auto made = std::make_shared<Object>();
    made->name = name;
    made->header()->Type = type;
    made->header()->SignalState = state;
    *(int32_t *)(made->body + 0x10) = limit;
    {
        std::lock_guard<std::mutex> g(g_lock);
        if (!name.empty()) {
            for (const auto &o : g_objects) {
                if (o.second->name != name) continue;
                const uint8_t its = o.second->header()->Type;
                if (its != type && !(is_event(its) && is_event(type))) {
                    CloseHandle(h);
                    return XSTATUS_OBJECT_TYPE_MISMATCH;
                }
                const std::shared_ptr<Object> same = o.second; // the table may move below
                g_objects[h] = same;
                *handle = h;
                return 0x40000000; // STATUS_OBJECT_NAME_EXISTS
            }
        }
        g_objects[h] = made;
    }
    if (owned) pass::own_mutant(made->body);
    *handle = h;
    return XSTATUS_SUCCESS;
}

std::shared_ptr<Object> find(HANDLE handle)
{
    std::lock_guard<std::mutex> g(g_lock);
    auto it = g_objects.find(handle);
    return it != g_objects.end() ? it->second : nullptr;
}

NTSTATUS get(HANDLE handle, uint8_t type, std::shared_ptr<Object> &object)
{
    object = find(handle);
    DWORD flags;
    if (!object) return GetHandleInformation(handle, &flags) ? XSTATUS_OBJECT_TYPE_MISMATCH : XSTATUS_INVALID_HANDLE;
    const uint8_t its = object->header()->Type;
    return its == type || (is_event(its) && is_event(type)) ? XSTATUS_SUCCESS : XSTATUS_OBJECT_TYPE_MISMATCH;
}

void duplicated(HANDLE from, HANDLE to)
{
    if (std::shared_ptr<Object> object = find(from)) {
        std::lock_guard<std::mutex> g(g_lock);
        g_objects[to] = object;
    }
}

void closed(HANDLE handle)
{
    std::shared_ptr<Object> last; // freed after the lock
    std::lock_guard<std::mutex> g(g_lock);
    auto it = g_objects.find(handle);
    if (it == g_objects.end()) return;
    last = std::move(it->second);
    g_objects.erase(it);
}

bool wait(const HANDLE *list, uint32_t count, bool all, bool alertable, const LARGE_INTEGER *timeout, NTSTATUS &status)
{
    std::vector<std::shared_ptr<Object>> own(count); // kept until the wait is over, though a handle be closed meanwhile
    std::vector<std::unique_ptr<StandIn>> others;
    std::vector<void *> objects(count);
    for (uint32_t i = 0; i < count; i++) {
        if ((own[i] = find(list[i]))) {
            objects[i] = own[i]->body;
            continue;
        }
        if (count == 1) return false;
        if (!xthread_from_handle(list[i])) {
            KNOTE_ONCE("a wait for several objects with a handle %p that is neither the program's object nor a thread's: refused",
                       list[i]);
            status = XSTATUS_INVALID_HANDLE;
            return true;
        }
        others.emplace_back(new StandIn());
        if (!others.back()->start(list[i])) {
            status = XSTATUS_INVALID_HANDLE;
            return true;
        }
        objects[i] = others.back()->object.body;
    }
    if (all)
        for (uint32_t i = 0; i < count; i++)
            for (uint32_t j = 0; j < i; j++)
                if (objects[i] == objects[j]) {
                    status = 0xC0000030; // STATUS_INVALID_PARAMETER_MIX (0x8002132A)
                    return true;
                }
    status = pass::wait_objects(objects.data(), count, all, alertable, timeout);
    return true;
}

std::shared_ptr<Object> file_event(HANDLE event)
{
    if (!pass::on() || !event) return nullptr;
    std::shared_ptr<Object> object = find(event);
    if (object) object->header()->SignalState = 0;
    return object;
}

IoEvent::IoEvent(HANDLE event) : host(event)
{
    object_ = file_event(event);
    if (object_) host = CreateEventW(nullptr, TRUE, FALSE, nullptr);
}

void IoEvent::returned(NTSTATUS status)
{
    if (!object_) return;
    if (status != XSTATUS_PENDING) {
        if ((uint32_t)status < 0xC0000000) pass::set_event(object_->body, 1); // an error at once leaves it unset
        return;
    }
    struct Later {
        std::shared_ptr<Object> object;
        HANDLE host;
    };
    auto *later = new Later{object_, host};
    host = nullptr; // Windows sets it when the call is complete
    PTP_WAIT wait = CreateThreadpoolWait(
        [](PTP_CALLBACK_INSTANCE, void *context, PTP_WAIT self, TP_WAIT_RESULT) {
            auto *l = (Later *)context;
            pass::set_event(l->object->body, 1);
            CloseHandle(l->host);
            delete l;
            CloseThreadpoolWait(self);
        },
        later, nullptr);
    if (!wait) fatal("no thread pool wait for a file's event (error %lu)", GetLastError());
    SetThreadpoolWait(wait, later->host, nullptr);
}

IoEvent::~IoEvent()
{
    if (object_ && host) CloseHandle(host);
}

} // namespace handles
