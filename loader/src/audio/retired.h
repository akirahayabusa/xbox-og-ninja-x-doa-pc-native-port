// The sound objects a game released. They are not deleted: the calls that set a voice look at its magic without the voices'
// lock, so one from another thread, or one after the release, would write into freed memory. They wait here instead and
// are used again, the oldest first, so an old pointer always leads to an object of its kind.
// The console's library frees its object at the last Release (x2.1 0x37A78A, 0x37BCE2, 0x37D064); from the kernel's
// pool (0x37CF36), the next one of that size gets the same memory at once (docs/48 P38).
#pragma once

#include <cstddef>
#include <deque>

namespace xdsound {

template <typename T> // T: an Object of dsound.cpp (magic, refs)
class Retired {       // every call under the voices' lock
  public:
    // So many stay untouched. Black releases about 440 a minute in its demo (2026-12-23), so an old pointer finds a
    // silent object for about half a minute; they take 350 KB
    static constexpr size_t kKeep = 256;

    T *make() // as new T()
    {
        if (gone_.size() <= kKeep) return new T();
        T *o = gone_.front();
        gone_.pop_front();
        *o = T();
        return o;
    }
    bool release(T *o) // true: that was the last reference
    {
        if (!o->refs || --o->refs) return false;
        retire(o);
        return true;
    }
    void retire(T *o)
    {
        o->magic = 0;
        o->refs = 0; // so a release that comes late does not put it in a second time
        gone_.push_back(o);
    }
    size_t size() const { return gone_.size(); }

  private:
    std::deque<T *> gone_;
};

} // namespace xdsound
