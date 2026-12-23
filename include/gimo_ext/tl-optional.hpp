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
    #error "The tl::optional library (<tl/optional.hpp>) is required for <gimo_ext/tl-optional.hpp>."
#endif

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo
{
    template <typename T>
    struct traits;

    namespace category
    {
        template <typename Value>
        struct optional_like;
    }
}

template <typename T>
    requires(!std::is_reference_v<T>)
struct gimo::traits<tl::optional<T>>
{
    using category = gimo::category::optional_like<std::remove_cv_t<T>>;

    static constexpr auto null{tl::nullopt};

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
