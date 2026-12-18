#include "script/ScriptInternal.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bul::script {

namespace {

[[nodiscard]] std::optional<Length::Unit> unitFromText(std::string_view text) {
    struct Entry {
        std::string_view text;
        Length::Unit     unit;
    };
    static constexpr Entry kUnits[] = {
        {"",   Length::Unit::Px     },
        {"px", Length::Unit::Px     },
        {"u",  Length::Unit::Px     },
        {"em", Length::Unit::Em     },
        {"ex", Length::Unit::Ex     },
        {"%",  Length::Unit::Percent},
        {"cm", Length::Unit::Cm     },
        {"mm", Length::Unit::Mm     },
        {"in", Length::Unit::In     },
        {"pt", Length::Unit::Pt     },
        {"pc", Length::Unit::Pc     },
    };
    for (auto const& entry : kUnits) {
        if (entry.text == text) {
            return entry.unit;
        }
    }
    return std::nullopt;
}

} // namespace

[[nodiscard]] std::optional<Length> parseLength(Document const& value) {
    if (value.isNumber()) {
        return Length{static_cast<float>(value.asNumber())};
    }
    if (!value.isString()) {
        return std::nullopt;
    }
    std::string const text = value.asString();
    if (text.empty()) {
        return std::nullopt;
    }
    double            number = 0.0;
    char const* const first  = text.data();
    char const* const last   = text.data() + text.size();
    auto const        parsed = std::from_chars(first, last, number);
    if (parsed.ec != std::errc{}) {
        return std::nullopt;
    }
    auto const unit = unitFromText(std::string_view{parsed.ptr, static_cast<std::size_t>(last - parsed.ptr)});
    if (!unit) {
        return std::nullopt;
    }
    return Length{static_cast<float>(number), *unit};
}

/// A length as GUI units: a number already is one, a string with a unit resolves
/// against the document's base font height.
[[nodiscard]] std::optional<float> parseUnits(Document const& value, float baseFont) {
    if (auto const length = parseLength(value)) {
        return length->resolve(baseFont);
    }
    return std::nullopt;
}

[[nodiscard]] int hexValue(char c) noexcept {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

[[nodiscard]] std::optional<std::uint32_t> parseHex(std::string_view text) {
    if (text.size() != 6 && text.size() != 8) {
        return std::nullopt;
    }
    std::uint32_t value = 0;
    for (char const c : text) {
        int const digit = hexValue(c);
        if (digit < 0) {
            return std::nullopt;
        }
        value = (value << 4) | static_cast<std::uint32_t>(digit);
    }
    return value;
}

/// `"#RRGGBB"`, `"#AARRGGBB"`, or `[r, g, b]` / `[r, g, b, a]` with components in
/// 0..255 (a three-component colour is opaque).
[[nodiscard]] std::optional<Rgba> parseColor(Document const& value) {
    if (value.isString()) {
        std::string text = value.asString();
        if (!text.empty() && text.front() == '#') {
            text.erase(text.begin());
        }
        if (auto const hex = parseHex(text)) {
            if (text.size() == 6) {
                return Rgba::fromRgb(*hex);
            }
            return Rgba::fromArgb(*hex);
        }
        return std::nullopt;
    }
    if (!value.isArray()) {
        return std::nullopt;
    }
    auto const& items = value.items();
    if (items.size() != 3 && items.size() != 4) {
        return std::nullopt;
    }
    float components[4]{0.f, 0.f, 0.f, 1.f};
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (!items[i].isNumber()) {
            return std::nullopt;
        }
        components[i] = static_cast<float>(items[i].asNumber()) / 255.f;
    }
    return Rgba{components[0], components[1], components[2], components[3]};
}

[[nodiscard]] std::optional<Padding> parsePadding(Document const& value) {
    if (auto const one = parseLength(value)) {
        return Padding::all(*one);
    }
    if (!value.isArray()) {
        return std::nullopt;
    }
    std::vector<Length> lengths;
    for (auto const& item : value.items()) {
        auto const length = parseLength(item);
        if (!length) {
            return std::nullopt;
        }
        lengths.push_back(*length);
    }
    switch (lengths.size()) {
    case 1:
        return Padding::all(lengths[0]);
    case 2:
        return Padding{lengths[0], lengths[1], lengths[0], lengths[1]};
    case 3:
        return Padding{lengths[0], lengths[1], lengths[0], lengths[2]};
    case 4:
        return Padding{lengths[0], lengths[1], lengths[2], lengths[3]};
    default:
        return std::nullopt;
    }
}

// ----------------------------------------------------------------- enum readers
//
// An unknown word falls back to the default: one typo must not throw the whole
// window away.

namespace {

template <class T>
struct WordChoice {
    std::string_view word;
    T                value;
};

/// Looks `value` up in a table of words; an unknown word returns `fallback`.
template <class T, std::size_t N>
[[nodiscard]] T parseWord(Document const& value, T fallback, WordChoice<T> const (&choices)[N]) {
    std::string const text = value.asString();
    for (auto const& choice : choices) {
        if (choice.word == text) {
            return choice.value;
        }
    }
    return fallback;
}

} // namespace

[[nodiscard]] Align parseAlign(Document const& value, Align fallback) {
    static constexpr WordChoice<Align> kChoices[] = {
        {"left",   Align::Left  },
        {"start",  Align::Left  },
        {"center", Align::Center},
        {"right",  Align::Right },
        {"end",    Align::Right },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] VAlign parseVAlign(Document const& value, VAlign fallback) {
    static constexpr WordChoice<VAlign> kChoices[] = {
        {"top",    VAlign::Top   },
        {"start",  VAlign::Top   },
        {"center", VAlign::Center},
        {"middle", VAlign::Center},
        {"bottom", VAlign::Bottom},
        {"end",    VAlign::Bottom},
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Button::Type parseButtonType(Document const& value, Button::Type fallback) {
    static constexpr WordChoice<Button::Type> kChoices[] = {
        {"default",     Button::Type::Default    },
        {"primary",     Button::Type::Default    },
        {"secondary",   Button::Type::Secondary  },
        {"destructive", Button::Type::Destructive},
        {"danger",      Button::Type::Destructive},
        {"outline",     Button::Type::Outline    },
        {"link",        Button::Type::Link       },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Button::Size parseButtonSize(Document const& value, Button::Size fallback) {
    static constexpr WordChoice<Button::Size> kChoices[] = {
        {"xsmall",  Button::Size::XSmall },
        {"xs",      Button::Size::XSmall },
        {"small",   Button::Size::Small  },
        {"default", Button::Size::Default},
        {"medium",  Button::Size::Default},
        {"large",   Button::Size::Large  },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Badge::Variant parseBadgeVariant(Document const& value, Badge::Variant fallback) {
    static constexpr WordChoice<Badge::Variant> kChoices[] = {
        {"default",     Badge::Variant::Default    },
        {"secondary",   Badge::Variant::Secondary  },
        {"outline",     Badge::Variant::Outline    },
        {"destructive", Badge::Variant::Destructive},
        {"danger",      Badge::Variant::Destructive},
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Input::Kind parseInputKind(Document const& value, Input::Kind fallback) {
    static constexpr WordChoice<Input::Kind> kChoices[] = {
        {"text",     Input::Kind::Text    },
        {"password", Input::Kind::Password},
        {"search",   Input::Kind::Search  },
        {"file",     Input::Kind::File    },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Stack::Direction parseDirection(Document const& value, Stack::Direction fallback) {
    static constexpr WordChoice<Stack::Direction> kChoices[] = {
        {"horizontal", Stack::Direction::Horizontal},
        {"row",        Stack::Direction::Horizontal},
        {"vertical",   Stack::Direction::Vertical  },
        {"column",     Stack::Direction::Vertical  },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Field::Orientation parseOrientation(Document const& value, Field::Orientation fallback) {
    static constexpr WordChoice<Field::Orientation> kChoices[] = {
        {"horizontal", Field::Orientation::Horizontal},
        {"vertical",   Field::Orientation::Vertical  },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Visibility parseVisibility(Document const& value, Visibility fallback) {
    static constexpr WordChoice<Visibility> kChoices[] = {
        {"visible", Visibility::Visible},
        {"hidden",  Visibility::Hidden },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] TextTransform parseTextTransform(Document const& value, TextTransform fallback) {
    static constexpr WordChoice<TextTransform> kChoices[] = {
        {"none",       TextTransform::None      },
        {"uppercase",  TextTransform::Uppercase },
        {"lowercase",  TextTransform::Lowercase },
        {"capitalize", TextTransform::Capitalize},
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] WhiteSpace parseWhiteSpace(Document const& value, WhiteSpace fallback) {
    static constexpr WordChoice<WhiteSpace> kChoices[] = {
        {"normal", WhiteSpace::Normal},
        {"nowrap", WhiteSpace::NoWrap},
        {"pre",    WhiteSpace::Pre   },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] TextVertical parseTextVertical(Document const& value, TextVertical fallback) {
    static constexpr WordChoice<TextVertical> kChoices[] = {
        {"top",    TextVertical::Top   },
        {"start",  TextVertical::Top   },
        {"middle", TextVertical::Middle},
        {"center", TextVertical::Middle},
        {"bottom", TextVertical::Bottom},
        {"end",    TextVertical::Bottom},
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] Display parseDisplay(Document const& value, Display fallback) {
    static constexpr WordChoice<Display> kChoices[] = {
        {"block", Display::Block},
        {"none",  Display::None },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] FontWeight parseFontWeight(Document const& value, FontWeight fallback) {
    static constexpr WordChoice<FontWeight> kChoices[] = {
        {"normal", FontWeight::Normal},
        {"400",    FontWeight::Normal},
        {"bold",   FontWeight::Bold  },
        {"700",    FontWeight::Bold  },
    };
    return parseWord(value, fallback, kChoices);
}

[[nodiscard]] FontStyle parseFontStyle(Document const& value, FontStyle fallback) {
    static constexpr WordChoice<FontStyle> kChoices[] = {
        {"normal", FontStyle::Normal},
        {"italic", FontStyle::Italic},
    };
    return parseWord(value, fallback, kChoices);
}

// ----------------------------------------------------------------------- style

/// Reads one optional style object. Every property is independent: a value that
/// does not parse leaves that property unset and the rest of the style in place.
namespace {

/// Reads `key` into `target` through `parse` when present and valid; otherwise the
/// slot is left untouched.
template <class T, class Parser>
void readOptionalSlot(Document const& value, std::string_view key, std::optional<T>& target, Parser parse) {
    if (auto const* found = value.member(key)) {
        if (auto const parsed = parse(*found)) {
            target = *parsed;
        }
    }
}

void readColorStyle(Document const& value, Style& style) {
    readOptionalSlot(value, "color", style.color, parseColor);
    readOptionalSlot(value, "backgroundColor", style.backgroundColor, parseColor);
    readOptionalSlot(value, "borderColor", style.borderColor, parseColor);
    readOptionalSlot(value, "accentColor", style.accentColor, parseColor);
}

void readLengthStyle(Document const& value, Style& style) {
    readOptionalSlot(value, "borderWidth", style.borderWidth, parseLength);
    readOptionalSlot(value, "gap", style.gap, parseLength);
    readOptionalSlot(value, "fontSize", style.fontSize, parseLength);
    readOptionalSlot(value, "width", style.width, parseLength);
    readOptionalSlot(value, "height", style.height, parseLength);
    readOptionalSlot(value, "minWidth", style.minWidth, parseLength);
    readOptionalSlot(value, "minHeight", style.minHeight, parseLength);
    readOptionalSlot(value, "maxWidth", style.maxWidth, parseLength);
    readOptionalSlot(value, "maxHeight", style.maxHeight, parseLength);
    readOptionalSlot(value, "lineHeight", style.lineHeight, parseLength);
    readOptionalSlot(value, "borderRadius", style.borderRadius, parseLength);
    readOptionalSlot(value, "letterSpacing", style.letterSpacing, parseLength);
}

void readPaddingStyle(Document const& value, Style& style) {
    readOptionalSlot(value, "padding", style.padding, parsePadding);
    readOptionalSlot(value, "margin", style.margin, parsePadding);
}

void readEnumStyle(Document const& value, Style& style) {
    auto slot =
        [&value]<class T>(std::string_view key, T fallback, std::optional<T>& target, T (*parse)(Document const&, T)) {
            if (auto const* found = value.member(key)) {
                target = parse(*found, fallback);
            }
        };
    slot("textAlign", Align::Left, style.textAlign, parseAlign);
    slot("visibility", Visibility::Visible, style.visibility, parseVisibility);
    slot("textTransform", TextTransform::None, style.textTransform, parseTextTransform);
    slot("whiteSpace", WhiteSpace::Normal, style.whiteSpace, parseWhiteSpace);
    slot("verticalAlign", TextVertical::Top, style.verticalAlign, parseTextVertical);
    slot("display", Display::Block, style.display, parseDisplay);
    slot("fontWeight", FontWeight::Normal, style.fontWeight, parseFontWeight);
    slot("fontStyle", FontStyle::Normal, style.fontStyle, parseFontStyle);
    if (auto const* found = value.member("opacity"); found != nullptr && found->isNumber()) {
        style.opacity = static_cast<float>(found->asNumber());
    }
    if (auto const* found = value.member("obfuscated"); found != nullptr && found->isBool()) {
        style.obfuscated = found->asBool();
    }
}

} // namespace

[[nodiscard]] Style parseStyle(Document const& value) {
    Style style;
    if (!value.isObject()) {
        return style;
    }
    readColorStyle(value, style);
    readLengthStyle(value, style);
    readPaddingStyle(value, style);
    readEnumStyle(value, style);
    return style;
}

} // namespace bul::script
