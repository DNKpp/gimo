//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_EXPECTED_HPP
#define GIMO_EXT_STD_EXPECTED_HPP

#pragma once

#include <concepts>
#include <expected>
#include <type_traits>
#include <utility>

namespace gimo
{
    template <typename T>
    struct traits;

    namespace category
    {
        template <typename Value, typename Error>
        struct expected_like;

        template <typename Error>
        struct status_like;
    }
}

/**
 * \brief Adapts `std::expected`.
 * \ingroup INTEGRATION_STD
 */
template <typename Value, typename Error>
struct gimo::traits<std::expected<Value, Error>>
{
    using expected = std::expected<Value, Error>;
    using category = std::conditional_t<
        std::is_void_v<Value>,
        gimo::category::status_like<std::remove_cv_t<Error>>,
        gimo::category::expected_like<std::remove_cv_t<Value>, std::remove_cv_t<Error>>>;

    template <typename V>
    using rebind_value = std::expected<V, Error>;

    template <typename E>
    using rebind_error = std::expected<Value, E>;

    template <typename V>
        requires std::constructible_from<expected, std::in_place_t, V&&>
    [[nodiscard]]
    static constexpr expected from_value(V&& value) noexcept(std::is_nothrow_constructible_v<Value, V&&>)
    {
        return expected{std::in_place, std::forward<V>(value)};
    }

    template <typename E>
        requires std::constructible_from<expected, std::unexpect_t, E&&>
    static constexpr expected from_error(E&& error)
    {
        return expected{std::unexpect, std::forward<E>(error)};
    }

    /* ######
     * # Support for std::expected<void, E>
     */
    [[nodiscard]]
    static constexpr expected from_value() noexcept
        requires std::is_void_v<Value>
    {
        return expected{};
    }
};

#endif
