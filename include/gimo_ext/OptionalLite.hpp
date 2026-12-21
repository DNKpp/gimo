//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_OPTIONAL_LITE_HPP
#define GIMO_EXT_OPTIONAL_LITE_HPP

#pragma once

#if __has_include(<nonstd/optional.hpp>)
    #include <nonstd/optional.hpp>
#else
    #error "The optional-lite library (<nonstd/optional.hpp>) is required for <gimo_ext/OptionalLite.hpp>."
#endif

#if optional_USES_STD_OPTIONAL
    // nonstd::optional is just an alias for std::optional.
    #include <gimo_ext/StdOptional.hpp>
#else
    #include <concepts>
    #include <type_traits>
    #include <utility>

namespace gimo
{
    template <typename T>
    struct traits;
}

template <typename T>
struct gimo::traits<nonstd::optional<T>>
{
    static constexpr auto null{nonstd::nullopt};

    template <typename Self>
        requires std::same_as<std::remove_cvref_t<Self>, nonstd::optional<T>>
    [[nodiscard]]
    static constexpr decltype(auto) value(Self&& self) noexcept(noexcept(*std::forward<Self>(self)))
    {
        return *std::forward<Self>(self);
    }

    template <typename V>
    using rebind_value = nonstd::optional<V>;

    template <typename V>
        requires std::constructible_from<nonstd::optional<T>, nonstd::in_place_t, V&&>
    [[nodiscard]]
    static constexpr nonstd::optional<T> from_value(V&& value) noexcept(std::is_nothrow_constructible_v<T, V&&>)
    {
        return nonstd::optional<T>{nonstd::in_place, std::forward<V>(value)};
    }
};

#endif

#endif
