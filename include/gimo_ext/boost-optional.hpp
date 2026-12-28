//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_BOOST_OPTIONAL_HPP
#define GIMO_EXT_BOOST_OPTIONAL_HPP

#pragma once

#if __has_include(<boost/optional.hpp>)
    #include <boost/none.hpp>
    #include <boost/none_t.hpp>
    #include <boost/optional.hpp> // IWYU pragma: export
#else
    #error "The Boost.Optional library (<boost/optional.hpp>) is required for <gimo_ext/boost-optional.hpp>; "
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
        template <typename Value>
        struct optional_like;
    }
}

/**
 * \brief Support for types of the [Boost](https://www.boost.org) libraries.
 * \defgroup INTEGRATION_BOOST Boost
 * \ingroup INTEGRATION
 */

/**
 * \brief Support for the Boost.Optional library.
 * \defgroup INTEGRATION_BOOST_OPTIONAL Boost.Optional
 * \ingroup INTEGRATION_BOOST
 */

/**
 * \brief Adapts `boost::optional`.
 * \ingroup INTEGRATION_BOOST_OPTIONAL
 * \note `boost::optional<T&>` is intentionally not supported yet, as views require a dedicated treatment.
 */
template <typename T>
    requires(!std::is_reference_v<T>)
struct gimo::traits<boost::optional<T>>
{
    using category = gimo::category::optional_like<std::remove_cv_t<T>>;
    static constexpr boost::none_t null{boost::none};

    template <typename V>
    using rebind_value = boost::optional<V>;

    template <typename V>
        requires std::constructible_from<boost::optional<T>, boost::in_place_init_t, V&&>
    [[nodiscard]]
    static constexpr boost::optional<T> from_value(V&& value) noexcept(std::is_nothrow_constructible_v<T, V&&>)
    {
        return boost::optional<T>{boost::in_place_init, std::forward<V>(value)};
    }
};

#endif
