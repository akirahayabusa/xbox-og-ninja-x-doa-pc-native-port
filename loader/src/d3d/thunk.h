// The code install_d3d_hooks (d3d/dispatch.cpp) writes: executable memory, jumps, and the thunk that calls a replacement
// as the library's caller expects (dispatch.h Hle).
#pragma once

#include "d3d/dispatch.h"

#include <cstddef>
#include <cstdint>

namespace xd3d {

uint8_t *code_alloc(size_t n);
void write_jmp(uint8_t *from, const void *to);
// The thunk for h (dispatch.h); nullptr on a bad parameter spec. span: a D3D library call, timed for the engine's load
// meter (game_load.cpp).
void *make_thunk(const Hle &h, bool span);
// Thunks made from now on call *call at their end, all registers of the caller's restored, when *due is not 0 (kernel/pass.h)
void thunk_exit_check(const volatile uint8_t *due, void *const *call);

} // namespace xd3d
