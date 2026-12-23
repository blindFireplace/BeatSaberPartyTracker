#pragma once

#include "UnityEngine/Transform.hpp"

namespace partytracker_runtime::scene_diagnostics {

void InstallHooks();
void ScanFromTransform(UnityEngine::Transform* transform, const char* stage);

} // namespace partytracker_runtime::scene_diagnostics
