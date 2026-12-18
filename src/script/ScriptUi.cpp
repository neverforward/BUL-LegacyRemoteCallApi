#include "script/ScriptInternal.h"

#include <utility>

namespace bul::script {

Window build(Document const& document, EventSink sink) { return buildDocument(document, std::move(sink)); }

std::optional<Theme> parseTheme(Document const& document, Theme base, std::string* error) {
    return themeFromDocument(document, base, error);
}

} // namespace bul::script
