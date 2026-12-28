//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_EXPECTED_LITE_HPP
#define GIMO_EXT_EXPECTED_LITE_HPP

#pragma once

// The library may already be included by other means (e.g. via an url on godbolt), which __has_include can not detect.
#ifndef expected_lite_MAJOR
    #if __has_include(<nonstd/expected.hpp>)
        #include <nonstd/expected.hpp>
    #else
        #error "The expected-lite library (<nonstd/expected.hpp>) is required for <gimo_ext/expected-lite.hpp>; "
"include it first or make it available via the include-paths."
    #endif
#endif

#if nsel_USES_STD_EXPECTED
    // nonstd::expected is just an alias for std::expected.
    #include <gimo_ext/std-expected.hpp> // IWYU pragma: export
#else
    #include <concepts>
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
 * \brief Adapts `nonstd::expected`.
 * \ingroup INTEGRATION_NONSTD
 */
template <typename Value, typename Error>
struct gimo::traits<nonstd::expected<Value, Error>>
{
    using expected = nonstd::expected<Value, Error>;
    using category = std::conditional_t<
        std::is_void_v<Value>,
        gimo::category::status_like<std::remove_cv_t<Error>>,
        gimo::category::expected_like<std::remove_cv_t<Value>, std::remove_cv_t<Error>>>;

    template <typename V>
    using rebind_value = nonstd::expected<V, Error>;

    template <typename E>
    using rebind_error = nonstd::expected<Value, E>;

    template <typename V>
        requires std::constructible_from<expected, nonstd::in_place_t, V&&>
    [[nodiscard]]
    static constexpr expected from_value(V&& value) noexcept(std::is_nothrow_constructible_v<Value, V&&>)
    {
        return expected{nonstd::in_place, std::forward<V>(value)};
    }

    template <typename E>
        requires std::constructible_from<expected, nonstd::unexpect_t, E&&>
    static constexpr expected from_error(E&& error)
    {
        return expected{nonstd::unexpect, std::forward<E>(error)};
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
};

#endif

#endif
