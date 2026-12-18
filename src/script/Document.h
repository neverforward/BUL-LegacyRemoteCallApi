#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/// The window document: the tree a script builds in its own language.
///
/// LSE passes objects, arrays, strings, numbers, booleans and null straight through
/// LegacyRemoteCall; the bridge copies that value tree into this typed, owning
/// document once, and the mapping code reads optional keys from it without touching
/// the variant. The script never has to serialize anything.
///
/// A document owns its children, which is why the storage sits behind a
/// `unique_ptr`: the tree is recursive.
namespace bul::script {

enum class Type { Null, Bool, Number, String, Array, Object };

class Document {
public:
    /// A member of an object; declared after the class because it holds a Document.
    struct Member;

    Document();
    Document(std::nullptr_t);
    Document(bool value);
    Document(double value);
    Document(int value);
    Document(char const* value);
    Document(std::string value);
    Document(Document const& other);
    Document(Document&& other) noexcept;
    Document& operator=(Document const& other);
    Document& operator=(Document&& other) noexcept;
    ~Document();

    [[nodiscard]] static Document array();
    [[nodiscard]] static Document object();

    [[nodiscard]] Type type() const noexcept;
    [[nodiscard]] bool isNull() const noexcept;
    [[nodiscard]] bool isBool() const noexcept;
    [[nodiscard]] bool isNumber() const noexcept;
    [[nodiscard]] bool isString() const noexcept;
    [[nodiscard]] bool isArray() const noexcept;
    [[nodiscard]] bool isObject() const noexcept;

    /// The value, or `fallback` when this is a different kind. No conversion
    /// happens: a string "1" is not a number, so a typo in a script stays visible
    /// instead of being silently accepted.
    [[nodiscard]] bool        asBool(bool fallback = false) const noexcept;
    [[nodiscard]] double      asNumber(double fallback = 0.0) const noexcept;
    [[nodiscard]] std::string asString(std::string fallback = {}) const;

    /// The items of an array; empty for any other kind.
    [[nodiscard]] std::vector<Document> const& items() const noexcept;
    /// The members of an object; empty for any other kind.
    [[nodiscard]] std::vector<Member> const& members() const noexcept;

    /// The member named `key`, or nullptr. A duplicated key keeps one member: the
    /// later value replaces the earlier one.
    [[nodiscard]] Document const* member(std::string_view key) const noexcept;

    /// The value of a key, or `fallback` when the key is missing or of a different
    /// kind.
    [[nodiscard]] bool        boolOf(std::string_view key, bool fallback = false) const noexcept;
    [[nodiscard]] double      numberOf(std::string_view key, double fallback = 0.0) const noexcept;
    [[nodiscard]] std::string stringOf(std::string_view key, std::string fallback = {}) const;

    // Builders.
    void push(Document value);
    void set(std::string key, Document value);

private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};

struct Document::Member {
    std::string key{};
    Document    value{};
};

} // namespace bul::script
