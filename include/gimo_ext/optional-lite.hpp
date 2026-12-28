//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_OPTIONAL_LITE_HPP
#define GIMO_EXT_OPTIONAL_LITE_HPP

#pragma once

// The library may already be included by other means (e.g. via an url on godbolt), which __has_include can not detect.
#ifndef optional_lite_MAJOR
    #if __has_include(<nonstd/optional.hpp>)
        #include <nonstd/optional.hpp>
    #else
        #error "The optional-lite library (<nonstd/optional.hpp>) is required for <gimo_ext/optional-lite.hpp>; "
"include it first or make it available via the include-paths."
    #endif
#endif

#if optional_USES_STD_OPTIONAL
    // nonstd::optional is just an alias for std::optional.
    #include <gimo_ext/std-optional.hpp> // IWYU pragma: export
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
        template <typename Value>
        struct optional_like;
    }
}

/**
 * \brief Support for the `optional-lite` and `expected-lite` libraries by Martin Moene.
 * \defgroup INTEGRATION_NONSTD nonstd
 * \ingroup INTEGRATION
 * \details If the standard library already provides the respective type, these libraries just alias it by default.
 * In that case, the headers simply forward to the integrations of the standard library.
 */

/**
 * \brief Adapts `nonstd::optional`.
 * \ingroup INTEGRATION_NONSTD
 */
template <typename T>
struct gimo::traits<nonstd::optional<T>>
{
    using category = gimo::category::optional_like<std::remove_cv_t<T>>;

    static constexpr auto null{nonstd::nullopt};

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
