#include "main.hpp"
#include "gameplay_hooks.hpp"
#include "ui.hpp"

#include "scotland2/shared/loader.hpp"
#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "custom-types/shared/register.hpp"
#include "bsml/shared/BSML.hpp"

namespace {
constexpr char kModId[] = "beatsaber-party-tracker";
constexpr char kModVersion[] = "0.4.0";
modloader::ModInfo gModInfo{kModId, kModVersion, 0};
}

MOD_EXPORT_FUNC void setup(CModInfo& info) {
    info = gModInfo.to_c();
}

MOD_EXPORT_FUNC void load() {
    il2cpp_functions::Init();
    custom_types::Register::AutoRegister();

    getLogger().info("Initializing local attempt tracker");
    partytracker_runtime::InitializeTracker();
    partytracker_runtime::InstallGameplayHooks();
}

MOD_EXPORT_FUNC void late_load() {
    BSML::Init();
    partytracker_ui::RegisterGameplaySetupTab();
    getLogger().info("Party Tracker gameplay setup tab registered");
}
