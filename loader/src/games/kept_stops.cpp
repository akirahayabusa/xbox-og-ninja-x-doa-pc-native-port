// The library stops kept as they are (games/games.h KeptStop; the list: games/kept_stops.inc, written by hand)
#include "games/games.h"

#include "build_profile.h"
#include "games/dashboard/profiles.h"
#include "games/doa/profiles.h"
#include "games/ninja_gaiden/profiles.h"
#include "games/tenchu/profiles.h"

namespace {

const KeptStop kKept[] = {
#define KEPT(profile, addr, name, where, why) {&profile, addr, name, where, why},
#define KEPT_INDIRECT(profile, site, where, why)
#include "games/kept_stops.inc"
#undef KEPT
#undef KEPT_INDIRECT
    {nullptr, 0, nullptr, nullptr, nullptr},
};

} // namespace

KeptStops kept_stops()
{
    return {kKept, sizeof kKept / sizeof kKept[0] - 1};
}

const KeptStop *kept_stop(const BuildProfile *profile, uint32_t addr)
{
    for (const KeptStop *k = kKept; k->profile; k++)
        if (k->profile == profile && k->addr == addr) return k;
    return nullptr;
}
