#pragma once

// A game thread at the highest priority that keeps the game's CPU for good lets the others run for a moment
// (kernel/starve_guard.cpp). --no-starve-guard: none.
void starve_guard_start();
