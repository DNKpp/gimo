//          Copyright Dominic (DNKpp) Koepke 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_OPTIONAL_HPP
#define GIMO_EXT_STD_OPTIONAL_HPP

#pragma once

#include <concepts>
#include <optional>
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

/**
 * \brief Support for types of the C++ standard library.
 * \defgroup INTEGRATION_STD Standard Library
 * \ingroup INTEGRATION
 */

/**
 * \brief Adapts `std::optional`.
 * \ingroup INTEGRATION_STD
 * \note `std::optional<T&>` is intentionally not supported yet, as views require a dedicated treatment.
 */
template <typename T>
    requires(!std::is_reference_v<T>)
struct gimo::traits<std::optional<T>>
{
    using category = gimo::category::optional_like<std::remove_cv_t<T>>;

    static constexpr auto null{std::nullopt};

    template <typename V>
    using rebind_value = std::optional<V>;

    template <typename V>
        requires std::constructible_from<std::optional<T>, std::in_place_t, V&&>
    [[nodiscard]]
    static constexpr std::optional<T> from_value(V&& value) noexcept(std::is_nothrow_constructible_v<T, V&&>)
    {
        return std::optional<T>{std::in_place, std::forward<V>(value)};
    }
};

#endif
