// Every program the port knows (build_profile.h known_xbes, build_profile_for): shared/known_xbes.inc's rows, each with
// the profile its game keeps (games/<game>/profiles.h).
#include "build_profile.h"

#include "games/black/profiles.h"
#include "games/dashboard/profiles.h"
#include "games/doa/profiles.h"
#include "games/ninja_gaiden/profiles.h"
#include "games/tenchu/profiles.h"

#include <cstring>
#include <iterator>

namespace {
// constexpr: in the program's image, before any code runs (no order of static initialisers to depend on)
constexpr KnownXbe kKnownXbes[] = {
#define X(sha256, file, editions, need, profile) {sha256, &profile, KnownNeed::need},
#include "known_xbes.inc"
#undef X
};

const KnownXbe *find(const char *sha256_hex)
{
    for (const KnownXbe &k : kKnownXbes)
        if (!strcmp(k.sha256, sha256_hex)) return &k;
    return nullptr;
}
} // namespace

KnownXbes known_xbes() { return {std::begin(kKnownXbes), std::end(kKnownXbes)}; }

const BuildProfile *build_profile_for(const char *sha256_hex)
{
    const KnownXbe *k = find(sha256_hex);
    return k ? k->profile : nullptr;
}

bool known_title_update(const char *sha256_hex)
{
    const KnownXbe *k = find(sha256_hex);
    return k && k->need == KnownNeed::TitleUpdate;
}

bool is_known_dashboard(const char *sha256_hex)
{
    const BuildProfile *p = build_profile_for(sha256_hex);
    return p && p->program == Program::Dashboard;
}
