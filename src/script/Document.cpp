#include "script/Document.h"

#include <variant>

namespace bul::script {

struct Document::Impl {
    Type                          mType{Type::Null};
    bool                          mBool{};
    double                        mNumber{};
    std::string                   mString{};
    std::vector<Document>         mItems{};
    std::vector<Document::Member> mMembers{};
};

namespace {

[[nodiscard]] std::vector<Document> const& noItems() {
    static std::vector<Document> const empty;
    return empty;
}

[[nodiscard]] std::vector<Document::Member> const& noMembers() {
    static std::vector<Document::Member> const empty;
    return empty;
}

} // namespace

Document::Document() : mImpl(std::make_unique<Impl>()) {}

Document::Document(std::nullptr_t) : Document() {}

Document::Document(bool value) : Document() {
    mImpl->mType = Type::Bool;
    mImpl->mBool = value;
}

Document::Document(double value) : Document() {
    mImpl->mType   = Type::Number;
    mImpl->mNumber = value;
}

Document::Document(int value) : Document(static_cast<double>(value)) {}

Document::Document(char const* value) : Document(std::string{value == nullptr ? "" : value}) {}

Document::Document(std::string value) : Document() {
    mImpl->mType   = Type::String;
    mImpl->mString = std::move(value);
}

Document::Document(Document const& other)
: mImpl(other.mImpl == nullptr ? nullptr : std::make_unique<Impl>(*other.mImpl)) {}

Document::Document(Document&& other) noexcept = default;

Document& Document::operator=(Document const& other) {
    if (this != &other) {
        mImpl = other.mImpl == nullptr ? nullptr : std::make_unique<Impl>(*other.mImpl);
    }
    return *this;
}

Document& Document::operator=(Document&& other) noexcept = default;

Document::~Document() = default;

Document Document::array() {
    Document value;
    value.mImpl->mType = Type::Array;
    return value;
}

Document Document::object() {
    Document value;
    value.mImpl->mType = Type::Object;
    return value;
}

Type Document::type() const noexcept { return mImpl == nullptr ? Type::Null : mImpl->mType; }

bool Document::isNull() const noexcept { return type() == Type::Null; }

bool Document::isBool() const noexcept { return type() == Type::Bool; }

bool Document::isNumber() const noexcept { return type() == Type::Number; }

bool Document::isString() const noexcept { return type() == Type::String; }

bool Document::isArray() const noexcept { return type() == Type::Array; }

bool Document::isObject() const noexcept { return type() == Type::Object; }

bool Document::asBool(bool fallback) const noexcept { return isBool() ? mImpl->mBool : fallback; }

double Document::asNumber(double fallback) const noexcept { return isNumber() ? mImpl->mNumber : fallback; }

std::string Document::asString(std::string fallback) const { return isString() ? mImpl->mString : std::move(fallback); }

std::vector<Document> const& Document::items() const noexcept { return mImpl == nullptr ? noItems() : mImpl->mItems; }

std::vector<Document::Member> const& Document::members() const noexcept {
    return mImpl == nullptr ? noMembers() : mImpl->mMembers;
}

Document const* Document::member(std::string_view key) const noexcept {
    if (!isObject()) {
        return nullptr;
    }
    for (auto const& entry : mImpl->mMembers) {
        if (entry.key == key) {
            return &entry.value;
        }
    }
    return nullptr;
}

bool Document::boolOf(std::string_view key, bool fallback) const noexcept {
    Document const* const found = member(key);
    return found == nullptr ? fallback : found->asBool(fallback);
}

double Document::numberOf(std::string_view key, double fallback) const noexcept {
    Document const* const found = member(key);
    return found == nullptr ? fallback : found->asNumber(fallback);
}

std::string Document::stringOf(std::string_view key, std::string fallback) const {
    Document const* const found = member(key);
    return found == nullptr ? std::move(fallback) : found->asString(std::move(fallback));
}

void Document::push(Document value) {
    if (!isArray()) {
        mImpl->mType = Type::Array;
        mImpl->mItems.clear();
    }
    mImpl->mItems.push_back(std::move(value));
}

void Document::set(std::string key, Document value) {
    if (!isObject()) {
        mImpl->mType = Type::Object;
        mImpl->mMembers.clear();
    }
    for (auto& entry : mImpl->mMembers) {
        if (entry.key == key) {
            entry.value = std::move(value);
            return;
        }
    }
    mImpl->mMembers.push_back(Member{std::move(key), std::move(value)});
}

} // namespace bul::script
