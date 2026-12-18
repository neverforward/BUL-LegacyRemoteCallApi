#pragma once

#include "ll/api/mod/NativeMod.h"

namespace bulrapi {

/// Mod entry point. The mod owns no UI of its own: it publishes BedrockUILib's
/// widgets to script engines through LegacyRemoteCall.
class Mod {

public:
    static Mod& getInstance();

    Mod() : mSelf(*ll::mod::NativeMod::current()) {}

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    /// @return True if the mod is loaded successfully.
    bool load();

    /// @return True if the mod is enabled successfully.
    bool enable();

    /// @return True if the mod is disabled successfully.
    bool disable();

private:
    ll::mod::NativeMod& mSelf;
};

} // namespace bulrapi
