#pragma once

#include "RemoteCallAPI.h"

#include "bul/Theme.h"
#include "script/Document.h"

namespace bulrapi {

/// Copies one script value into the document tree the mapping layer reads. A value
/// of a kind a script cannot send as data (a game object, an item) becomes null, so
/// a wrong argument costs that property rather than the whole window.
[[nodiscard]] bul::script::Document fromRemote(RemoteCall::ValueType const& value);

/// The theme as the same object `parseTheme` reads, so a script can read back what
/// is painting.
[[nodiscard]] RemoteCall::ValueType::ObjectType themeToValue(bul::Theme const& theme);

} // namespace bulrapi
