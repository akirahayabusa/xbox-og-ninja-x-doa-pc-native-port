// Tenchu 3's HLE tables (tools/gen_aux_tables.py, its group: this project's work dir), one group per XBE name
// (BuildProfile::tables), data only (d3d/dispatch.h, docs/35 §5b). XDK 5849 plain D3D8 / DSOUND: no xdk layer.
#include "games/games.h"

#include "d3d/dispatch.h"

#include <cstring>

namespace xd3d {

namespace {

#include "games/tenchu/functions.inc"
const AuxLayout kAuxLayoutsTenchu[] = {
#include "games/tenchu/layout.inc"
};
#include "games/tenchu/device_tables.inc"
#include "games/tenchu/resources_tables.inc"
#include "games/tenchu/draw_tables.inc"
#include "games/tenchu/dsound_tables.inc"
#include "games/tenchu/input_tables.inc"
#include "games/tenchu/ngbextra_tables.inc"

} // namespace

} // namespace xd3d

void register_tenchu_hle()
{
    using namespace xd3d;
    hle_register_generated(hle_span(kAuxFuncsTenchu), hle_span(kAuxLayoutsTenchu),
                           {hle_device_table_aux_tenchu, hle_resource_table_aux_tenchu, hle_draw_table_aux_tenchu, hle_dsound_table_aux_tenchu,
                            hle_input_table_aux_tenchu, hle_ngb_extra_table_aux_tenchu});
}
