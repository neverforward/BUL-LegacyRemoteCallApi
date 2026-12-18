#include "DocumentFixture.h"

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace fixture {

namespace {

using bul::script::Document;

constexpr std::size_t kMaxDepth = 64;

[[nodiscard]] int hexDigit(char c) noexcept {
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

void appendUtf8(std::string& out, std::uint32_t codePoint) {
    if (codePoint > 0x10FFFF || (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
        codePoint = 0xFFFD;
    }
    if (codePoint < 0x80) {
        out.push_back(static_cast<char>(codePoint));
    } else if (codePoint < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else if (codePoint < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
}

/// A small JSON reader, only here so a test can write a document literal. The mod
/// itself never parses text: scripts pass objects.
class Reader {
public:
    explicit Reader(std::string_view text) noexcept : mText(text) {}

    bool read(Document& out) {
        skipSpace();
        if (!readValue(out, 0)) {
            return false;
        }
        skipSpace();
        return mPos == mText.size();
    }

private:
    [[nodiscard]] bool atEnd() const noexcept { return mPos >= mText.size(); }
    [[nodiscard]] char peek() const noexcept { return atEnd() ? '\0' : mText[mPos]; }

    void skipSpace() noexcept {
        while (!atEnd()) {
            char const c = mText[mPos];
            if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
                return;
            }
            ++mPos;
        }
    }

    bool readValue(Document& out, std::size_t depth) {
        if (depth > kMaxDepth || atEnd()) {
            return false;
        }
        switch (peek()) {
        case '{':
            return readObject(out, depth);
        case '[':
            return readArray(out, depth);
        case '"': {
            std::string text;
            if (!readString(text)) {
                return false;
            }
            out = Document(std::move(text));
            return true;
        }
        case 't':
            return readLiteral("true", Document(true), out);
        case 'f':
            return readLiteral("false", Document(false), out);
        case 'n':
            return readLiteral("null", Document(nullptr), out);
        default:
            if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
                return readNumber(out);
            }
            return false;
        }
    }

    bool readLiteral(std::string_view word, Document value, Document& out) {
        if (mText.compare(mPos, word.size(), word) != 0) {
            return false;
        }
        mPos += word.size();
        out   = std::move(value);
        return true;
    }

    bool readNumber(Document& out) {
        std::size_t const start = mPos;
        if (peek() == '-') {
            ++mPos;
        }
        while (!atEnd() && peek() >= '0' && peek() <= '9') {
            ++mPos;
        }
        if (!atEnd() && peek() == '.') {
            ++mPos;
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                ++mPos;
            }
        }
        if (!atEnd() && (peek() == 'e' || peek() == 'E')) {
            ++mPos;
            if (!atEnd() && (peek() == '+' || peek() == '-')) {
                ++mPos;
            }
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                ++mPos;
            }
        }
        double number = 0.0;
        auto   parsed = std::from_chars(mText.data() + start, mText.data() + mPos, number);
        if (parsed.ec != std::errc{}) {
            return false;
        }
        out = Document(number);
        return true;
    }

    bool readHex4(std::uint32_t& out) {
        if (mPos + 4 > mText.size()) {
            return false;
        }
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            int const digit = hexDigit(mText[mPos + static_cast<std::size_t>(i)]);
            if (digit < 0) {
                return false;
            }
            value = (value << 4) | static_cast<std::uint32_t>(digit);
        }
        mPos += 4;
        out   = value;
        return true;
    }

    bool readString(std::string& out) {
        ++mPos;
        while (true) {
            if (atEnd()) {
                return false;
            }
            char const c = mText[mPos++];
            if (c == '"') {
                return true;
            }
            if (c != '\\') {
                out.push_back(c);
                continue;
            }
            if (atEnd()) {
                return false;
            }
            char const escaped = mText[mPos++];
            switch (escaped) {
            case '"':
                out.push_back('"');
                break;
            case '\\':
                out.push_back('\\');
                break;
            case '/':
                out.push_back('/');
                break;
            case 'b':
                out.push_back('\b');
                break;
            case 'f':
                out.push_back('\f');
                break;
            case 'n':
                out.push_back('\n');
                break;
            case 'r':
                out.push_back('\r');
                break;
            case 't':
                out.push_back('\t');
                break;
            case 'u': {
                std::uint32_t codePoint = 0;
                if (!readHex4(codePoint)) {
                    return false;
                }
                appendUtf8(out, codePoint);
                break;
            }
            default:
                return false;
            }
        }
    }

    bool readArray(Document& out, std::size_t depth) {
        ++mPos;
        out = Document::array();
        skipSpace();
        if (peek() == ']') {
            ++mPos;
            return true;
        }
        while (true) {
            skipSpace();
            Document item;
            if (!readValue(item, depth + 1)) {
                return false;
            }
            out.push(std::move(item));
            skipSpace();
            if (atEnd()) {
                return false;
            }
            char const c = mText[mPos++];
            if (c == ']') {
                return true;
            }
            if (c != ',') {
                return false;
            }
        }
    }

    bool readObject(Document& out, std::size_t depth) {
        ++mPos;
        out = Document::object();
        skipSpace();
        if (peek() == '}') {
            ++mPos;
            return true;
        }
        while (true) {
            skipSpace();
            if (peek() != '"') {
                return false;
            }
            std::string key;
            if (!readString(key)) {
                return false;
            }
            skipSpace();
            if (atEnd() || mText[mPos] != ':') {
                return false;
            }
            ++mPos;
            skipSpace();
            Document member;
            if (!readValue(member, depth + 1)) {
                return false;
            }
            out.set(std::move(key), std::move(member));
            skipSpace();
            if (atEnd()) {
                return false;
            }
            char const c = mText[mPos++];
            if (c == '}') {
                return true;
            }
            if (c != ',') {
                return false;
            }
        }
    }

    std::string_view mText;
    std::size_t      mPos{};
};

} // namespace

Document parse(std::string_view text) {
    Reader   reader{text};
    Document document;
    if (!reader.read(document)) {
        return Document{}; // a test literal that does not parse is an empty document
    }
    return document;
}

bul::script::Window build(std::string_view text, bul::script::EventSink sink) {
    return bul::script::build(parse(text), std::move(sink));
}

std::optional<bul::Theme> parseTheme(std::string_view text, bul::Theme base, std::string* error) {
    return bul::script::parseTheme(parse(text), base, error);
}

} // namespace fixture
