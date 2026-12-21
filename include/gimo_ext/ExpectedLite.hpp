//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_EXPECTED_LITE_HPP
#define GIMO_EXT_EXPECTED_LITE_HPP

#pragma once

#if __has_include(<nonstd/expected.hpp>)
    #include <nonstd/expected.hpp>
#else
    #error "The expected-lite library (<nonstd/expected.hpp>) is required for <gimo_ext/ExpectedLite.hpp>."
#endif

#if nsel_USES_STD_EXPECTED
    // nonstd::expected is just an alias for std::expected.
    #include <gimo_ext/StdExpected.hpp>
#else
    #include <concepts>
    #include <type_traits>
    #include <utility>

namespace gimo
{
    template <typename T>
    struct traits;
}

template <typename Value, typename Error>
struct gimo::traits<nonstd::expected<Value, Error>>
{
    using expected = nonstd::expected<Value, Error>;

    struct null_t
    {
        [[nodiscard]]
        friend constexpr bool operator==(expected const& expected, null_t const /*null*/) noexcept
        {
            return !expected.has_value();
        }
    };

    static constexpr null_t null{};

    [[nodiscard]]
    static constexpr bool has_value(expected const& expected) noexcept
    {
        return expected.has_value();
    }

    template <typename Self>
        requires(!std::is_void_v<Value>)
             && std::same_as<std::remove_cvref_t<Self>, expected>
    [[nodiscard]]
    static constexpr decltype(auto) value(Self&& self) noexcept(noexcept(*std::forward<Self>(self)))
    {
        return *std::forward<Self>(self);
    }

    template <typename Self>
        requires std::same_as<std::remove_cvref_t<Self>, expected>
    [[nodiscard]]
    static constexpr decltype(auto) error(Self&& self) noexcept(noexcept(std::forward<Self>(self).error()))
    {
        return std::forward<Self>(self).error();
    }

    template <typename V>
    using rebind_value = nonstd::expected<V, Error>;

    template <typename E>
    using rebind_error = nonstd::expected<Value, E>;

    static constexpr void value(expected const& /*expected*/) noexcept
        requires std::is_void_v<Value>
    {
    }

    template <typename V>
        requires std::constructible_from<expected, nonstd::in_place_t, V&&>
    [[nodiscard]]
    static constexpr expected from_value(V&& value) noexcept(std::is_nothrow_constructible_v<Value, V&&>)
    {
        return expected{nonstd::in_place, std::forward<V>(value)};
    }

    /* ######
     * # Support for nonstd::expected<void, E>
     */
    [[nodiscard]]
    static constexpr expected from_value() noexcept
        requires std::is_void_v<Value>
    {
        return expected{};
    }

    template <typename E>
        requires std::constructible_from<expected, nonstd::unexpect_t, E&&>
    static constexpr expected from_error(E&& error)
    {
        return expected{nonstd::unexpect, std::forward<E>(error)};
    }
};

#endif

#endif
