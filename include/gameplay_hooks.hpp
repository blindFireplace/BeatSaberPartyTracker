#pragma once

#include "tracker.hpp"

namespace partytracker_runtime {
void InitializeTracker();
void InstallGameplayHooks();
const partytracker::Tracker& GetTracker() noexcept;
}
