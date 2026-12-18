#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "RemoteCallAPI.h"

#include "ll/api/utils/SystemUtils.h"

/// The thin binding between a C++ handler and LegacyRemoteCall.
///
/// The official header's `exportAs` only accepts the flat types it knows how to
/// convert (numbers, strings, vectors, maps of those), so a window document - an
/// arbitrary object tree - cannot be a parameter of it. This mod registers its
/// callbacks through `RemoteCall::exportFunc` directly instead: the engine hands a
/// `std::vector<ValueType>` and the handler reads whatever it wants from it.
namespace bulrapi {

/// The value alternative of a script value, or nullptr when it is an object/array.
[[nodiscard]] inline RemoteCall::Value const* rawOf(RemoteCall::ValueType const& value) {
    return std::get_if<RemoteCall::Value>(&value.value);
}

/// One argument decoded into the type a handler asked for. A `ValueType` argument
/// is passed through, which is how `open`/`setTheme` receive their document.
template <class T>
[[nodiscard]] T decode(RemoteCall::ValueType const& value) {
    if constexpr (std::is_same_v<T, RemoteCall::ValueType>) {
        return value;
    } else if constexpr (std::is_same_v<T, std::string>) {
        RemoteCall::Value const* const raw = rawOf(value);
        if (raw != nullptr) {
            if (auto const* text = std::get_if<std::string>(raw)) {
                return *text;
            }
        }
        return {};
    } else if constexpr (std::is_same_v<T, bool>) {
        RemoteCall::Value const* const raw = rawOf(value);
        if (raw != nullptr) {
            if (auto const* flag = std::get_if<bool>(raw)) {
                return *flag;
            }
        }
        return false;
    } else if constexpr (std::is_arithmetic_v<T>) {
        RemoteCall::Value const* const raw = rawOf(value);
        if (raw != nullptr) {
            if (auto const* number = std::get_if<RemoteCall::NumberType>(raw)) {
                if constexpr (std::is_floating_point_v<T>) {
                    return static_cast<T>(number->f);
                } else {
                    return static_cast<T>(number->i);
                }
            }
        }
        return T{};
    } else {
        return T{};
    }
}

/// A handler's return value as the engine expects it.
[[nodiscard]] inline RemoteCall::ValueType encode(RemoteCall::ValueType value) { return value; }

[[nodiscard]] inline RemoteCall::ValueType encode(bool value) { return RemoteCall::ValueType(value); }

[[nodiscard]] inline RemoteCall::ValueType encode(std::string value) { return RemoteCall::ValueType(std::move(value)); }

[[nodiscard]] inline RemoteCall::ValueType encode(std::int64_t value) {
    return RemoteCall::ValueType(RemoteCall::NumberType{value});
}

[[nodiscard]] inline RemoteCall::ValueType encode(int value) {
    return RemoteCall::ValueType(RemoteCall::NumberType{value});
}

[[nodiscard]] inline RemoteCall::ValueType encode(double value) {
    return RemoteCall::ValueType(RemoteCall::NumberType{value});
}

[[nodiscard]] inline RemoteCall::ValueType encode(RemoteCall::ValueType::ObjectType value) {
    return RemoteCall::ValueType(std::move(value));
}

[[nodiscard]] inline RemoteCall::ValueType encode(RemoteCall::ValueType::ArrayType value) {
    return RemoteCall::ValueType(std::move(value));
}

[[nodiscard]] inline RemoteCall::ValueType encode(std::vector<std::string> values) {
    RemoteCall::ValueType::ArrayType items;
    items.reserve(values.size());
    for (auto& value : values) {
        items.push_back(RemoteCall::ValueType(std::move(value)));
    }
    return RemoteCall::ValueType(std::move(items));
}

template <class RTN, class... Args, std::size_t... Index>
[[nodiscard]] RemoteCall::ValueType callWith(
    std::function<RTN(Args...)> const&  callback,
    std::vector<RemoteCall::ValueType>& args,
    std::index_sequence<Index...>
) {
    if constexpr (std::is_void_v<RTN>) {
        callback(decode<std::decay_t<Args>>(args[Index])...);
        return RemoteCall::ValueType(std::nullptr_t{});
    } else {
        return encode(callback(decode<std::decay_t<Args>>(args[Index])...));
    }
}

/// Registers `callback` under `nameSpace`/`funcName`. The signature is read from
/// the callback, so a handler is a plain lambda.
template <class RTN, class... Args>
bool exportAs(std::string const& nameSpace, std::string const& funcName, std::function<RTN(Args...)> callback) {
    RemoteCall::CallbackFn bound =
        [callback = std::move(callback)](std::vector<RemoteCall::ValueType> args) -> RemoteCall::ValueType {
        if (args.size() != sizeof...(Args)) {
            return RemoteCall::ValueType(std::nullptr_t{});
        }
        return callWith(callback, args, std::index_sequence_for<Args...>{});
    };
    return RemoteCall::exportFunc(
        nameSpace,
        funcName,
        std::move(bound),
        ll::utils::sys_utils::getCurrentModuleHandle()
    );
}

template <class Callback>
bool exportAs(std::string const& nameSpace, std::string const& funcName, Callback&& callback) {
    return exportAs(nameSpace, funcName, std::function{std::forward<Callback>(callback)});
}

} // namespace bulrapi
