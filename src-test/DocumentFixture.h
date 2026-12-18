#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "script/Document.h"
#include "script/ScriptUi.h"

/// Test-only helpers: the script passes objects now, but a test reads better with a
/// document literal, so this parses one into the same `Document` tree the bridge
/// builds from a script value.
namespace fixture {

[[nodiscard]] bul::script::Document parse(std::string_view text);

[[nodiscard]] bul::script::Window build(std::string_view text, bul::script::EventSink sink = {});

[[nodiscard]] std::optional<bul::Theme>
parseTheme(std::string_view text, bul::Theme base, std::string* error = nullptr);

} // namespace fixture
