// Released sound objects (loader/src/audio/retired.h): used again only after kKeep more, the oldest first, as new ones, and never
// handed out twice, also when two threads release one at the same moment.
#include "audio/retired.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

namespace {
struct Sound {
    uint32_t magic = 0, refs = 0;
    int volume = 0;
    std::vector<int> notes;
};
constexpr uint32_t kMagic = 0x48534458;
using List = xdsound::Retired<Sound>;
int g_wrong, g_checks;
void check(bool ok, const char *what)
{
    g_checks++;
    if (!ok) g_wrong++, printf("  WRONG: %s\n", what);
}
Sound *made(List &l)
{
    Sound *s = l.make();
    s->magic = kMagic;
    s->refs = 1;
    return s;
}

void order_and_reset()
{
    List l;
    std::vector<Sound *> first;
    for (size_t i = 0; i <= List::kKeep; i++) first.push_back(made(l));
    first[0]->refs = 2, first[0]->volume = -600, first[0]->notes = {1, 2};
    check(!l.release(first[0]) && first[0]->magic == kMagic && l.size() == 0, "a reference is left: it stays in use");
    check(l.release(first[0]) && !first[0]->magic && l.size() == 1, "the last one: it is retired");
    check(!l.release(first[0]) && l.size() == 1, "one more release changes nothing");
    for (size_t i = 1; i < List::kKeep; i++) l.release(first[i]);
    Sound *fresh = made(l);
    check(l.size() == List::kKeep && std::set<Sound *>(first.begin(), first.end()).count(fresh) == 0, "kKeep retired: a new one is made");
    l.release(first[List::kKeep]);
    Sound *again = l.make();
    check(again == first[0], "one more: the oldest is used again");
    check(!again->magic && !again->refs && !again->volume && again->notes.empty(), "... as a new one, its magic not yet set");
    again->magic = kMagic, again->refs = 1;
    l.retire(again); // (no memory for its sound)
    check(!again->magic && !l.release(again) && l.size() == List::kKeep + 1, "one given back unused: a late release changes nothing");
    check(l.make() == first[1], "... and it is at the end");
}

// Two threads release the same objects at once, as IDirectSoundBuffer_Release does, both already past the look at the magic
void two_at_once()
{
    List l;
    std::mutex m;
    std::vector<Sound *> sounds(20000);
    for (Sound *&s : sounds) s = made(l);
    int last = 0;
    std::atomic<int> ready{0};
    auto run = [&] {
        size_t seen = 0;
        for (Sound *s : sounds) seen += s->magic == kMagic;
        ready++;
        while (ready < 2) std::this_thread::yield(); // both have looked at all of them before one is released
        for (Sound *s : sounds) {
            std::lock_guard<std::mutex> g(m);
            if (l.release(s) && seen == sounds.size()) last++;
        }
    };
    std::thread a(run), b(run);
    a.join();
    b.join();
    check(last == (int)sounds.size(), "two releases at once: one of them is the last");
    check(l.size() == sounds.size(), "... and each is in the list once");
    std::set<Sound *> out;
    while (l.size() > List::kKeep) out.insert(l.make());
    check(out.size() == sounds.size() - List::kKeep, "no object is handed out for two sounds");
}
} // namespace

int main()
{
    order_and_reset();
    two_at_once();
    printf("  retired sound objects: %d checks, %d wrong\n", g_checks, g_wrong);
    return g_wrong != 0;
}
