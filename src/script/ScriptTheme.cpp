#include "script/ScriptInternal.h"

#include <optional>
#include <string>
#include <string_view>

namespace bul::script {

[[nodiscard]] Rgba colorOf(Document const& object, std::string_view key, Rgba fallback) {
    if (auto const* found = object.member(key)) {
        if (auto const color = parseColor(*found)) {
            return *color;
        }
    }
    return fallback;
}

[[nodiscard]] float floatOf(Document const& object, std::string_view key, float fallback) {
    if (auto const* found = object.member(key); found != nullptr && found->isNumber()) {
        return static_cast<float>(found->asNumber());
    }
    return fallback;
}

namespace {

void applyThemeColors(Document const& object, Theme& theme) {
    auto slot = [&object](std::string_view key, std::optional<Rgba>& target) {
        if (auto const* found = object.member(key)) {
            if (auto const color = parseColor(*found)) {
                target = *color;
            }
        }
    };
    slot("color", theme.color);
    slot("background", theme.background);
    slot("border", theme.border);
}

void applyThemeText(Document const& object, Theme& theme) {
    if (auto const* found = object.member("textAlign")) {
        theme.textAlign = parseAlign(*found, Align::Left);
    }
    if (auto const* found = object.member("lineHeight")) {
        if (auto const value = parseLength(*found)) {
            theme.lineHeight = value->resolve(theme.fontSize);
        }
    }
    if (auto const* found = object.member("textTransform")) {
        theme.textTransform = parseTextTransform(*found, TextTransform::None);
    }
    if (auto const* found = object.member("whiteSpace")) {
        theme.whiteSpace = parseWhiteSpace(*found, WhiteSpace::Normal);
    }
    if (auto const* found = object.member("verticalAlign")) {
        theme.verticalAlign = parseTextVertical(*found, TextVertical::Top);
    }
}

} // namespace

/// Applies the style-layer tokens of a theme document.
void applyThemeStyle(Document const& object, Theme& theme) {
    applyThemeColors(object, theme);
    if (auto const* found = object.member("borderWidth")) {
        if (auto const value = parseLength(*found)) {
            theme.borderWidth = value->resolve(theme.fontSize);
        }
    }
    theme.borderRadius  = floatOf(object, "borderRadius", theme.borderRadius);
    theme.opacity       = floatOf(object, "opacity", theme.opacity);
    theme.letterSpacing = floatOf(object, "letterSpacing", theme.letterSpacing);
    theme.bold          = object.boolOf("bold", theme.bold);
    theme.italic        = object.boolOf("italic", theme.italic);
    theme.obfuscated    = object.boolOf("obfuscated", theme.obfuscated);
    theme.visible       = object.boolOf("visible", theme.visible);
    theme.displayed     = object.boolOf("displayed", theme.displayed);
    applyThemeText(object, theme);
}
std::optional<Theme> themeFromDocument(Document const& document, Theme base, std::string* error) {
    if (!document.isObject()) {
        if (error != nullptr) {
            *error = "the theme must be an object";
        }
        return std::nullopt;
    }
    Theme theme            = base;
    theme.text             = colorOf(document, "text", theme.text);
    theme.textMuted        = colorOf(document, "textMuted", theme.textMuted);
    theme.panel            = colorOf(document, "panel", theme.panel);
    theme.panelBorder      = colorOf(document, "panelBorder", theme.panelBorder);
    theme.accent           = colorOf(document, "accent", theme.accent);
    theme.primary          = colorOf(document, "primary", theme.primary);
    theme.primaryHover     = colorOf(document, "primaryHover", theme.primaryHover);
    theme.primaryText      = colorOf(document, "primaryText", theme.primaryText);
    theme.button           = colorOf(document, "button", theme.button);
    theme.buttonHover      = colorOf(document, "buttonHover", theme.buttonHover);
    theme.secondary        = colorOf(document, "secondary", theme.secondary);
    theme.secondaryHover   = colorOf(document, "secondaryHover", theme.secondaryHover);
    theme.destructive      = colorOf(document, "destructive", theme.destructive);
    theme.destructiveHover = colorOf(document, "destructiveHover", theme.destructiveHover);
    theme.destructiveText  = colorOf(document, "destructiveText", theme.destructiveText);
    theme.input            = colorOf(document, "input", theme.input);
    theme.inputHover       = colorOf(document, "inputHover", theme.inputHover);
    theme.inputBorder      = colorOf(document, "inputBorder", theme.inputBorder);
    theme.invalid          = colorOf(document, "invalid", theme.invalid);

    theme.fontScale     = floatOf(document, "fontScale", theme.fontScale);
    theme.fontSize      = floatOf(document, "fontSize", theme.fontSize);
    theme.gap           = floatOf(document, "gap", theme.gap);
    theme.scrim         = floatOf(document, "scrim", theme.scrim);
    theme.windowPadding = floatOf(document, "windowPadding", theme.windowPadding);
    if (auto const* found = document.member("padding"); found != nullptr) {
        if (auto const padding = parsePadding(*found)) {
            theme.padding = padding->resolve(theme.fontSize);
        }
    }
    applyThemeStyle(document, theme);
    return theme;
}

} // namespace bul::script
