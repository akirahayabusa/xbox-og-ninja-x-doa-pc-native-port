// The registered HLE tables and replacements (d3d/dispatch.h): filled once by the games and the core files, before the
// first install_d3d_hooks, and read by it (and by tests/reach_test.cpp, which links the tables without the rest).
#include "d3d/dispatch.h"

#include <cstring>

namespace {

std::vector<xd3d::HleGroup> &registry()
{
    static std::vector<xd3d::HleGroup> g;
    return g;
}
std::vector<xd3d::HleImpl> &impl_list()
{
    static std::vector<xd3d::HleImpl> v;
    return v;
}
// A name registered twice (two tables, or two replacements): which one an entry got would hang on the order the games and
// the core files register in, so the start stops (install_d3d_hooks), as for a name nobody registered
bool g_twice;

} // namespace

namespace xd3d {

const HleGroup *hle_group(const char *name)
{
    for (const HleGroup &g : registry())
        if (!strcmp(g.name, name)) return &g;
    return nullptr;
}

const std::vector<HleImpl> &hle_impls()
{
    return impl_list();
}

bool hle_registered_twice()
{
    return g_twice;
}

const HleEntry *hle_entry_at(const HleGroup &group, uint32_t addr)
{
    const HleEntry *found = nullptr;
    for (const HleSpan<HleEntry> &list : group.entries)
        for (size_t i = 0; i < list.count; i++)
            if (list.data[i].addr == addr) found = &list.data[i];
    return found;
}

void hle_register(HleGroup group)
{
    for (const HleGroup &g : registry())
        if (!strcmp(g.name, group.name)) {
            logf("hooks: HLE tables named %s registered twice: a name is one program's tables (games/games.cpp)", group.name);
            g_twice = true;
        }
    registry().push_back(std::move(group));
}

void hle_register_impls(const HleImpl *list, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        for (const HleImpl &m : impl_list())
            if (!strcmp(m.name, list[i].name) && m.fn != list[i].fn) {
                logf("hooks: two replacements named %s (%p, %p): a name is one function's", list[i].name, m.fn, list[i].fn);
                g_twice = true;
            }
        impl_list().push_back(list[i]);
    }
}

void hle_register_generated(HleSpan<AuxFuncs> funcs, HleSpan<AuxLayout> layouts, std::initializer_list<HleSelector> selectors)
{
    for (size_t i = 0; i < funcs.count; i++) {
        const AuxFuncs &a = funcs.data[i];
        HleGroup g{a.xbe, {}, {{a.funcs, a.count}}, {}};
        for (size_t j = 0; j < layouts.count; j++)
            if (!strcmp(layouts.data[j].xbe, a.xbe)) g.layout = layouts.data[j].layout;
        for (HleSelector sel : selectors) {
            size_t n = 0;
            const HleEntry *t = sel(a.xbe, &n);
            g.entries.push_back({t, n});
        }
        hle_register(std::move(g));
    }
}

} // namespace xd3d
