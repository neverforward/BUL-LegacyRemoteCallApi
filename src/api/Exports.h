#pragma once

#include <string>

/// The functions this mod publishes to script engines.
///
/// A window is a JSON document (the shape is documented in the BedrockUILib
/// scripting guide). Because a script cannot be called back from the render thread
/// mid-frame, widget events are queued and the script polls them.
namespace bulrapi {

/// The namespace the functions are registered under
/// (`ll.import("BedrockUILib", "open")`).
inline constexpr char const* kNamespace = "BedrockUILib";

/// The generation of the scripting API. A script compares it with what it was
/// written against.
inline constexpr int kApiVersion = 1;

/// Registers the functions. LegacyRemoteCall is a declared dependency and its
/// import library is linked, so it is loaded before this mod and its registry is
/// ready when the mod is enabled. Idempotent.
void install();

/// Stops publishing and closes the window the script opened.
void uninstall();

/// Whether the functions are registered right now.
[[nodiscard]] bool exported();

/// The reason the last script call failed; empty after a successful one.
[[nodiscard]] std::string lastError();

} // namespace bulrapi
