#include "main.hpp"
#include "scotland2/shared/loader.hpp"

#include <android/log.h>

namespace {
constexpr char kModId[] = "beatsaber-party-tracker";
constexpr char kModVersion[] = "0.3.0";
}

MOD_EXPORT_FUNC void setup(CModInfo& info) {
    static modloader::ModInfo modInfo{kModId, kModVersion, 0};
    info = modInfo.to_c();

    __android_log_print(
        ANDROID_LOG_INFO,
        kModId,
        "Beat Saber Party Tracker bootstrap loaded"
    );
}

MOD_EXPORT_FUNC void load() {
    __android_log_print(
        ANDROID_LOG_INFO,
        kModId,
        "Scotland2 load callback reached; gameplay hooks are not enabled yet"
    );
}

MOD_EXPORT_FUNC void late_load() {
    __android_log_print(
        ANDROID_LOG_INFO,
        kModId,
        "Scotland2 late_load callback reached; UI and gameplay integration are pending"
    );
}
