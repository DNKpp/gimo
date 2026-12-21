//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_TL_OPTIONAL_HPP
#define GIMO_EXT_TL_OPTIONAL_HPP

#pragma once

#if __has_include(<tl/optional.hpp>)
    #include <tl/optional.hpp>
#else
    #error "The tl::optional library (<tl/optional.hpp>) is required for <gimo_ext/TlOptional.hpp>."
#endif

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo
{
    template <typename T>
    struct traits;
}

template <typename T>
    requires(!std::is_reference_v<T>)
struct gimo::traits<tl::optional<T>>
{
    static constexpr auto null{tl::nullopt};

    template <typename Self>
        requires std::same_as<std::remove_cvref_t<Self>, tl::optional<T>>
    [[nodiscard]]
    static constexpr decltype(auto) value(Self&& self) noexcept(noexcept(*std::forward<Self>(self)))
    {
        return *std::forward<Self>(self);
    }

    template <typename V>
    using rebind_value = tl::optional<V>;

    template <typename V>
        requires std::constructible_from<tl::optional<T>, tl::in_place_t, V&&>
    [[nodiscard]]
    static constexpr tl::optional<T> from_value(V&& value) noexcept(std::is_nothrow_constructible_v<T, V&&>)
    {
        return tl::optional<T>{tl::in_place, std::forward<V>(value)};
    }
};

#endif
