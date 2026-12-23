#pragma once

#include "tracker.hpp"
#include <string>
#include "scene_diagnostics.hpp"


namespace partytracker_runtime {
void InitializeTracker();
void InstallGameplayHooks();
bool SelectPlayer(const std::string& playerId);
const partytracker::Tracker& GetTracker() noexcept;
}
