#pragma once

// The document mapping is split across several translation units by job: reading
// scalars and styles, building the tree, reading a theme, and the commands a script
// sends back. This header is the seam between them, and the declarations here are
// internal to the mod - the public surface is in ScriptUi.h.

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Widget.h"
#include "script/Document.h"
#include "script/ScriptUi.h"

namespace bul::script {

/// A document nests only as deep as the layout can draw it; the limit also keeps a
/// hostile document off the game thread's stack.
inline constexpr std::size_t kMaxDepth = 32;

/// The largest table a document may address: a cell resizes the table to
/// `row x column`, so the index is bounded before it is used.
inline constexpr std::size_t kMaxTableTracks = 64;

// ------------------------------------------------------------------ value readers

[[nodiscard]] std::optional<Length>  parseLength(Document const& value);
[[nodiscard]] std::optional<float>   parseUnits(Document const& value, float baseFont);
[[nodiscard]] std::optional<Rgba>    parseColor(Document const& value);
[[nodiscard]] std::optional<Padding> parsePadding(Document const& value);
[[nodiscard]] Style                  parseStyle(Document const& value);

// ------------------------------------------------------------------ enum readers
//
// An unknown word falls back to the default: one typo must not throw the whole
// window away.

[[nodiscard]] Align              parseAlign(Document const& value, Align fallback);
[[nodiscard]] VAlign             parseVAlign(Document const& value, VAlign fallback);
[[nodiscard]] Button::Type       parseButtonType(Document const& value, Button::Type fallback);
[[nodiscard]] Button::Size       parseButtonSize(Document const& value, Button::Size fallback);
[[nodiscard]] Badge::Variant     parseBadgeVariant(Document const& value, Badge::Variant fallback);
[[nodiscard]] Input::Kind        parseInputKind(Document const& value, Input::Kind fallback);
[[nodiscard]] Stack::Direction   parseDirection(Document const& value, Stack::Direction fallback);
[[nodiscard]] Field::Orientation parseOrientation(Document const& value, Field::Orientation fallback);
[[nodiscard]] Visibility         parseVisibility(Document const& value, Visibility fallback);
[[nodiscard]] TextTransform      parseTextTransform(Document const& value, TextTransform fallback);
[[nodiscard]] WhiteSpace         parseWhiteSpace(Document const& value, WhiteSpace fallback);
[[nodiscard]] TextVertical       parseTextVertical(Document const& value, TextVertical fallback);
[[nodiscard]] Display            parseDisplay(Document const& value, Display fallback);
[[nodiscard]] FontWeight         parseFontWeight(Document const& value, FontWeight fallback);
[[nodiscard]] FontStyle          parseFontStyle(Document const& value, FontStyle fallback);

// ----------------------------------------------------------------------- theme

[[nodiscard]] Rgba                 colorOf(Document const& object, std::string_view key, Rgba fallback);
[[nodiscard]] float                floatOf(Document const& object, std::string_view key, float fallback);
void                               applyThemeStyle(Document const& object, Theme& theme);
[[nodiscard]] std::optional<Theme> themeFromDocument(Document const& document, Theme base, std::string* error);

// ----------------------------------------------------------------------- build

/// Where one build keeps its state. It dies when the build returns, which is why
/// the handlers stored in the widgets capture the sink and the id by value instead.
struct State {
    EventSink   sink{};
    std::string error{};
    float       baseFont{9.f};
    std::size_t depth{};
    std::size_t autoIds{};

    [[nodiscard]] std::string nextId() { return "auto-" + std::to_string(++autoIds); }

    void fail(std::string message) {
        if (error.empty()) {
            error = std::move(message);
        }
    }
};

[[nodiscard]] Window buildDocument(Document const& document, EventSink sink);

} // namespace bul::script
