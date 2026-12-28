//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_BOOST_SYSTEM_RESULT_HPP
#define GIMO_EXT_BOOST_SYSTEM_RESULT_HPP

#pragma once

#if __has_include(<boost/system/result.hpp>)
    #include <boost/system/result.hpp>
#else
    #error "The Boost.System library (<boost/system/result.hpp>) is required for <gimo_ext/boost-system-result.hpp>; "
"make it available via the include-paths."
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
        template <typename Value, typename Error>
        struct expected_like;

        template <typename Error>
        struct status_like;
    }
}

/**
 * \brief Support for the Boost.System library.
 * \defgroup INTEGRATION_BOOST_SYSTEM Boost.System
 * \ingroup INTEGRATION_BOOST
 */

/**
 * \brief Adapts `boost::system::result`.
 * \ingroup INTEGRATION_BOOST_SYSTEM
 * \note `boost::system::result<T&, E>` is intentionally not supported yet, as views require a dedicated treatment.
 */
template <typename Value, typename Error>
    requires(!std::is_reference_v<Value>)
struct gimo::traits<boost::system::result<Value, Error>>
{
    using result = boost::system::result<Value, Error>;
    static constexpr bool has_value{!std::is_void_v<std::remove_cv_t<Value>>};

    using category = std::conditional_t<
        has_value,
        gimo::category::expected_like<std::remove_cv_t<Value>, std::remove_cv_t<Error>>,
        gimo::category::status_like<std::remove_cv_t<Error>>>;

    template <typename V>
    using rebind_value = boost::system::result<V, Error>;

    template <typename E>
    using rebind_error = boost::system::result<Value, E>;

    // Values are only read after gimo checked for them, so the unchecked unsafe_value is used.
    // operator* isn't suitable: it requires a throwable error, returns a copy for rvalues and is deleted for const rvalues.
    [[nodiscard]]
    static constexpr std::add_lvalue_reference_t<Value> value(result& result) noexcept
        requires has_value
    {
        return result.unsafe_value();
    }

    [[nodiscard]]
    static constexpr std::add_lvalue_reference_t<Value const> value(result const& result) noexcept
        requires has_value
    {
        return result.unsafe_value();
    }

    [[nodiscard]]
    static constexpr std::add_rvalue_reference_t<Value> value(result&& result) noexcept
        requires has_value
    {
        return std::move(result.unsafe_value());
    }

    [[nodiscard]]
    static constexpr std::add_rvalue_reference_t<Value const> value(result const&& result) noexcept
        requires has_value
    {
        return std::move(result.unsafe_value());
    }

    template <typename V>
        requires std::constructible_from<result, boost::system::in_place_value_t, V&&>
    [[nodiscard]]
    static constexpr result from_value(V&& value) noexcept(std::is_nothrow_constructible_v<Value, V&&>)
    {
        return result{boost::system::in_place_value, std::forward<V>(value)};
    }

    [[nodiscard]]
    static constexpr result from_value() noexcept
        requires(!has_value)
    {
        return result{boost::system::in_place_value};
    }

    template <typename E>
        requires std::constructible_from<result, boost::system::in_place_error_t, E&&>
    [[nodiscard]]
    static constexpr result from_error(E&& error)
    {
        return result{boost::system::in_place_error, std::forward<E>(error)};
    }
};

#endif
