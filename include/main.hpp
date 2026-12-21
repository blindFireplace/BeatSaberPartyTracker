#pragma once

#include "paper2_scotland2/shared/logger.hpp"

// Paper2 replaced the legacy beatsaber-hook Logger/LoggerOptions API.
// Keep one named logger context; its info/warn/error methods satisfy
// beatsaber-hook's INSTALL_HOOK logger concept.
inline auto& getLogger() {
    static const auto logger = Paper::ConstLoggerContext("PartyTracker");
    return logger;
}
