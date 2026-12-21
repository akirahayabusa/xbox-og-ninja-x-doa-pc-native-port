#pragma once

#include <cstdint>

struct BuildProfile;

// The CRI middleware's lock replaced by one with an owner, for the builds that have it (BuildProfile::cri_lock;
// kernel/cri_lock.cpp). false: its code is not where the profile says.
bool install_cri_lock(const BuildProfile &profile);
// The library's idle thread gives back a priority given to it after it was done (kernel/cri_lock.cpp); found by its bytes
// in the program's code, nothing done where it is not.
void install_cri_idle(uint32_t text, uint32_t size);
// --cri-idle-late-test (tests): true once each for the idle thread's own lowering after a request and its suspend after
// it: the caller then skips them (kernel/cri_lock.cpp)
bool cri_idle_late_test(bool suspend, int priority);
