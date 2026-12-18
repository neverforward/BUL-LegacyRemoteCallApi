#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Theme.h"
#include "bul/Widget.h"
#include "script/Document.h"

/// The bridge between a script and the widget kit: the script passes an object tree
/// straight through LegacyRemoteCall, and the widget events a script needs come back as data instead of as
/// C++ callbacks (a script engine can only call into the library, not be called
/// by it mid-frame).
///
/// This lives in the model half on purpose: it is pure C++ over `Widget`, so the
/// whole mapping is unit tested without a game, and the LSE layer on the client
/// only moves strings in and out.
///
/// ```json
/// {"root": {"type": "column", "children": [
///   {"type": "label", "text": "Settings", "size": 1.4},
///   {"type": "button", "id": "ok", "text": "OK"}
/// ]}}
/// ```
namespace bul::script {

/// One widget event. `type` is "click", "change" or "submit"; a toggle reports
/// its new state through `flag` (and `hasFlag`), a text control through `text`.
struct Event {
    std::string id{};
    std::string type{};
    std::string text{};
    bool        flag{};
    bool        hasFlag{};
};

/// Called on the widget thread while the window is up. It must be safe to call
/// from a paint or input callback: the LSE layer only pushes into a queue here.
using EventSink = std::function<void(Event const&)>;

/// A built window: the tree, its ids, and the theme the document asked for.
struct Window {
    std::unique_ptr<Widget> root{};
    /// Every widget with an id, in document order; the pointers live as long as
    /// `root` does, which is why a script updates widgets through this index.
    std::vector<std::pair<std::string, Widget*>> index{};
    /// Set when the document carried a `theme`; the caller applies it before
    /// showing the window.
    std::optional<Theme> theme{};
    /// Why the document was rejected, empty on success.
    std::string error{};

    [[nodiscard]] bool    ok() const noexcept { return root != nullptr; }
    [[nodiscard]] Widget* find(std::string_view id) const noexcept;
};

/// Builds the window a script described. A document that is not an object, or a
/// node with an unknown `type`, produces a `Window` with `error` set and no root.
Window build(Document const& document, EventSink sink = {});

/// Reads a theme document over `base` (a document that sets only a few tokens
/// keeps the rest). Returns nothing and fills `error` on malformed input.
std::optional<Theme> parseTheme(Document const& document, Theme base, std::string* error = nullptr);

/// The widget registered under `id` at or below `widget`, or nullptr. This is the
/// id lookup a caller uses on the live tree (for example inside
/// `bul::editWindow`), where the `Window::index` of the build that created it is
/// no longer at hand.
Widget*       findById(Widget& widget, std::string_view id);
Widget const* findById(Widget const& widget, std::string_view id);

// ------------------------------------------------------------ widget commands
//
// What a script can do to a widget it owns an id for. Each returns false when the
// widget cannot do that, so a script sees a wrong id or a wrong kind instead of a
// silent no-op.

bool setText(Widget& widget, std::string text);
bool setValue(Widget& widget, std::string const& text);
bool setChecked(Widget& widget, bool checked);
/// `enabled == false` disables the control; a widget with no disabled state
/// answers false.
bool setEnabled(Widget& widget, bool enabled);

/// The widget's current value: `text` for a text value, `flag` for a toggle
/// (`isFlag` says which one it is). A plain text widget reports its text.
bool readValue(Widget const& widget, std::string& text, bool& flag, bool& isFlag);

} // namespace bul::script
