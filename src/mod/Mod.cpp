#include "mod/Mod.h"

#include "ll/api/mod/RegisterHelper.h"

#include "api/Exports.h"
#include "bul/Version.h"

namespace bulrapi {

Mod& Mod::getInstance() {
    static Mod instance;
    return instance;
}

bool Mod::load() {
    getSelf().getLogger().info("BUL-LegacyRemoteCallApi loading (built for BedrockUILib {})", BUL_VERSION_STRING);
    return true;
}

bool Mod::enable() {
    auto& logger = getSelf().getLogger();
    logger.info("BUL-LegacyRemoteCallApi enabled; publishing BedrockUILib {} to script engines", BUL_VERSION_STRING);
    // The script engine is a separate mod and may load after this one, so the
    // bridge arms itself here and publishes its functions once the engine is up.
    install();
    return true;
}

bool Mod::disable() {
    uninstall();
    return true;
}

} // namespace bulrapi

LL_REGISTER_MOD(bulrapi::Mod, bulrapi::Mod::getInstance());
