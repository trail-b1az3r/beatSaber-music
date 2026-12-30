#include "compat.hpp"
#include "logging.hpp"
#include "tracker.hpp"
#include "ui.hpp"

#include "bsml/shared/BSML.hpp"
#include "scotland2/shared/loader.hpp"

#define MOD_EXPORT extern "C" __attribute__((visibility("default")))

MOD_EXPORT void setup(CModInfo* info) {
    static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};
    *info = modInfo.to_c();
}

MOD_EXPORT void late_load() {
    initializeIl2cpp();
    BSML::Init();
    Tracker::start();
    UI::registerTab();
    UI::installHooks();
    Log.info("Loaded {}", VERSION);
}
