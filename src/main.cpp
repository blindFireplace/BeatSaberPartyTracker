#include "main.hpp"
#include "gameplay_hooks.hpp"

#include "scotland2/shared/loader.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "beatsaber-hook/shared/utils/logging.hpp"

namespace {
constexpr char kModId[] = "beatsaber-party-tracker";
constexpr char kModVersion[] = "0.4.0";
modloader::ModInfo gModInfo{kModId, kModVersion, 0};
}

Logger& getLogger() {
    static Logger* logger = new Logger(gModInfo, LoggerOptions(false, true));
    return *logger;
}

MOD_EXPORT_FUNC void setup(CModInfo& info) {
    info = gModInfo.to_c();
}

MOD_EXPORT_FUNC void load() {
    // beatsaber-hook's IL2CPP helpers and codegen methods must not be used
    // until il2cpp_init has completed; Scotland2 calls load after that point.
    il2cpp_functions::Init();

    getLogger().info("Initializing local attempt tracker");
    partytracker_runtime::InitializeTracker();
    partytracker_runtime::InstallGameplayHooks();
}

MOD_EXPORT_FUNC void late_load() {
    getLogger().info("Party Tracker late_load reached");
}
