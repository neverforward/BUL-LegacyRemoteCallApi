#include "api/ValueBridge.h"

#include <cstdio>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace bulrapi {

using bul::Align;
using bul::Rgba;
using bul::TextTransform;
using bul::TextVertical;
using bul::Theme;
using bul::WhiteSpace;

namespace {

// The inverse spellings, for `themeToValue`.

[[nodiscard]] constexpr char const* alignText(Align value) noexcept {
    switch (value) {
    case Align::Left:
        return "left";
    case Align::Center:
        return "center";
    case Align::Right:
        return "right";
    }
    return "left";
}

[[nodiscard]] constexpr char const* transformText(TextTransform value) noexcept {
    switch (value) {
    case TextTransform::None:
        return "none";
    case TextTransform::Uppercase:
        return "uppercase";
    case TextTransform::Lowercase:
        return "lowercase";
    case TextTransform::Capitalize:
        return "capitalize";
    }
    return "none";
}

[[nodiscard]] constexpr char const* whiteSpaceText(WhiteSpace value) noexcept {
    switch (value) {
    case WhiteSpace::Normal:
        return "normal";
    case WhiteSpace::NoWrap:
        return "nowrap";
    case WhiteSpace::Pre:
        return "pre";
    }
    return "normal";
}

[[nodiscard]] constexpr char const* textVerticalText(TextVertical value) noexcept {
    switch (value) {
    case TextVertical::Top:
        return "top";
    case TextVertical::Middle:
        return "middle";
    case TextVertical::Bottom:
        return "bottom";
    }
    return "top";
}

} // namespace

bul::script::Document fromRemote(RemoteCall::ValueType const& value) {
    if (auto const* object = std::get_if<RemoteCall::ValueType::ObjectType>(&value.value)) {
        bul::script::Document document = bul::script::Document::object();
        for (auto const& entry : *object) {
            document.set(entry.first, fromRemote(entry.second));
        }
        return document;
    }
    if (auto const* array = std::get_if<RemoteCall::ValueType::ArrayType>(&value.value)) {
        bul::script::Document document = bul::script::Document::array();
        for (auto const& item : *array) {
            document.push(fromRemote(item));
        }
        return document;
    }
    RemoteCall::Value const* const raw = std::get_if<RemoteCall::Value>(&value.value);
    if (raw == nullptr) {
        return bul::script::Document{};
    }
    if (auto const* flag = std::get_if<bool>(raw)) {
        return bul::script::Document(*flag);
    }
    if (auto const* text = std::get_if<std::string>(raw)) {
        return bul::script::Document(*text);
    }
    if (auto const* number = std::get_if<RemoteCall::NumberType>(raw)) {
        return bul::script::Document(number->f);
    }
    return bul::script::Document{};
}

namespace {

[[nodiscard]] RemoteCall::ValueType colorValue(Rgba const& value) {
    auto component = [](float part) {
        int const scaled = static_cast<int>(part * 255.f + 0.5f);
        return scaled < 0 ? 0 : (scaled > 255 ? 255 : scaled);
    };
    char buffer[16]{};
    if (component(value.a) == 255) {
        std::snprintf(
            buffer,
            sizeof(buffer),
            "#%02X%02X%02X",
            component(value.r),
            component(value.g),
            component(value.b)
        );
    } else {
        std::snprintf(
            buffer,
            sizeof(buffer),
            "#%02X%02X%02X%02X",
            component(value.a),
            component(value.r),
            component(value.g),
            component(value.b)
        );
    }
    return RemoteCall::ValueType(std::string{buffer});
}

[[nodiscard]] RemoteCall::ValueType numberValue(float value) {
    return RemoteCall::ValueType(static_cast<double>(value));
}

void putPalette(RemoteCall::ValueType::ObjectType& object, Theme const& theme) {
    auto put = [&object](char const* key, RemoteCall::ValueType value) { object.emplace(key, std::move(value)); };
    put("text", colorValue(theme.text));
    put("textMuted", colorValue(theme.textMuted));
    put("panel", colorValue(theme.panel));
    put("panelBorder", colorValue(theme.panelBorder));
    put("accent", colorValue(theme.accent));
    put("primary", colorValue(theme.primary));
    put("primaryHover", colorValue(theme.primaryHover));
    put("primaryText", colorValue(theme.primaryText));
    put("button", colorValue(theme.button));
    put("buttonHover", colorValue(theme.buttonHover));
    put("secondary", colorValue(theme.secondary));
    put("secondaryHover", colorValue(theme.secondaryHover));
    put("destructive", colorValue(theme.destructive));
    put("destructiveHover", colorValue(theme.destructiveHover));
    put("destructiveText", colorValue(theme.destructiveText));
    put("input", colorValue(theme.input));
    put("inputHover", colorValue(theme.inputHover));
    put("inputBorder", colorValue(theme.inputBorder));
    put("invalid", colorValue(theme.invalid));
    put("fontScale", numberValue(theme.fontScale));
    put("fontSize", numberValue(theme.fontSize));
    put("gap", numberValue(theme.gap));
    put("scrim", numberValue(theme.scrim));
    put("windowPadding", numberValue(theme.windowPadding));
    if (theme.padding) {
        RemoteCall::ValueType::ArrayType padding;
        padding.push_back(numberValue(theme.padding->left));
        padding.push_back(numberValue(theme.padding->top));
        padding.push_back(numberValue(theme.padding->right));
        padding.push_back(numberValue(theme.padding->bottom));
        put("padding", RemoteCall::ValueType(std::move(padding)));
    }
}

/// The style layer: a script that set one of these must see it again.
void putStyleLayer(RemoteCall::ValueType::ObjectType& object, Theme const& theme) {
    auto put = [&object](char const* key, RemoteCall::ValueType value) { object.emplace(key, std::move(value)); };
    if (theme.color) {
        put("color", colorValue(*theme.color));
    }
    if (theme.background) {
        put("background", colorValue(*theme.background));
    }
    if (theme.border) {
        put("border", colorValue(*theme.border));
    }
    if (theme.borderWidth) {
        put("borderWidth", numberValue(*theme.borderWidth));
    }
    if (theme.textAlign) {
        put("textAlign", RemoteCall::ValueType(std::string{alignText(*theme.textAlign)}));
    }
    if (theme.lineHeight) {
        put("lineHeight", numberValue(*theme.lineHeight));
    }
    if (theme.textTransform) {
        put("textTransform", RemoteCall::ValueType(std::string{transformText(*theme.textTransform)}));
    }
    if (theme.whiteSpace) {
        put("whiteSpace", RemoteCall::ValueType(std::string{whiteSpaceText(*theme.whiteSpace)}));
    }
    if (theme.verticalAlign) {
        put("verticalAlign", RemoteCall::ValueType(std::string{textVerticalText(*theme.verticalAlign)}));
    }
    put("borderRadius", numberValue(theme.borderRadius));
    put("opacity", numberValue(theme.opacity));
    put("letterSpacing", numberValue(theme.letterSpacing));
    put("bold", RemoteCall::ValueType(theme.bold));
    put("italic", RemoteCall::ValueType(theme.italic));
    put("obfuscated", RemoteCall::ValueType(theme.obfuscated));
    put("visible", RemoteCall::ValueType(theme.visible));
    put("displayed", RemoteCall::ValueType(theme.displayed));
}

} // namespace

RemoteCall::ValueType::ObjectType themeToValue(Theme const& theme) {
    RemoteCall::ValueType::ObjectType object;
    putPalette(object, theme);
    putStyleLayer(object, theme);
    return object;
}

} // namespace bulrapi
