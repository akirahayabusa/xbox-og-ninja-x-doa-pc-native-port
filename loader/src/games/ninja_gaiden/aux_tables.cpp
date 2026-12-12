// The HLE tables generated for Ninja Gaiden's other programs (tools/gen_aux_tables.py: the bundled programs, 2004's
// builds, its downloader and updater, the Live dashboard, Ninja Gaiden Black's European build), one group per XBE name
// (BuildProfile::tables), data only (d3d/dispatch.h, docs/35 §5b).
#include "games/games.h"

#include "d3d/dispatch.h"

#include <cstring>

namespace xd3d {

namespace {

#include "games/ninja_gaiden/auxtab/functions.inc"
const AuxLayout kAuxLayouts[] = {
#include "games/ninja_gaiden/auxtab/layout.inc"
};
#include "games/ninja_gaiden/auxtab/device_tables.inc"
#include "games/ninja_gaiden/auxtab/resources_tables.inc"
#include "games/ninja_gaiden/auxtab/draw_tables.inc"
#include "games/ninja_gaiden/auxtab/dsound_tables.inc"
#include "games/ninja_gaiden/auxtab/input_tables.inc"
#include "games/ninja_gaiden/auxtab/ngbextra_tables.inc"

} // namespace

} // namespace xd3d

namespace xd3d {
void hle_impls_ngb(); // games/ngb/d3d_ngb.cpp: the XDK 5849 LTCG replacements its tables and the generated ones use
}
void register_ngb_hle(); // games/ngb/hle_tables.cpp: x2.1's own tables

// Ninja Gaiden's (games.h): x2.1's LTCG replacements, x2.1's tables, the generated ones (bundled programs, 2004, the dashboard)
void register_ninja_gaiden_hle()
{
    using namespace xd3d;
    hle_impls_ngb();
    register_ngb_hle();
    hle_register_generated(hle_span(kAuxFuncs), hle_span(kAuxLayouts),
                           {hle_device_table_aux, hle_resource_table_aux, hle_draw_table_aux, hle_dsound_table_aux, hle_input_table_aux,
                            hle_ngb_extra_table_aux});
}
