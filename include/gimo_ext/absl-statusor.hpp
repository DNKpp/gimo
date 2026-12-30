//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_ABSL_STATUSOR_HPP
#define GIMO_EXT_ABSL_STATUSOR_HPP

#pragma once

#if __has_include(<absl/status/statusor.h>)
    #include <absl/status/status.h>
    #include <absl/status/statusor.h>
#else
    #error "The Abseil library (<absl/status/statusor.h>) is required for <gimo_ext/absl-statusor.hpp>; "
"make it available via the include-paths."
#endif

#include <gimo_ext/absl-status.hpp> // IWYU pragma: export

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
    }
}

/**
 * \brief Support for the Abseil library.
 * \defgroup INTEGRATION_ABSL Abseil
 * \ingroup INTEGRATION
 */

/**
 * \brief Adapts `absl::StatusOr`.
 * \ingroup INTEGRATION_ABSL
 * \note The error-type is always `absl::Status` and thus can not be rebound.
 * \note `absl::StatusOr<void>` is not supported by Abseil, thus rebinding the value-type to `void` yields `absl::Status`.
 * \note `absl::StatusOr<T&>` is intentionally not supported yet, as views require a dedicated treatment.
 */
template <typename T>
    requires(!std::is_reference_v<T>)
struct gimo::traits<absl::StatusOr<T>>
{
    using status_or = absl::StatusOr<T>;
    using category = gimo::category::expected_like<std::remove_cv_t<T>, absl::Status>;

    template <typename V>
    using rebind_value = std::conditional_t<
        std::is_void_v<V>,
        absl::Status,
        absl::StatusOr<V>>;

    [[nodiscard]]
    static bool has_value(status_or const& statusOr) noexcept
    {
        return statusOr.ok();
    }

    template <typename Result>
        requires std::same_as<status_or, std::remove_cvref_t<Result>>
    [[nodiscard]]
    static decltype(auto) error(Result&& result) noexcept
    {
        return std::forward<Result>(result).status();
    }

    template <typename V>
        requires std::constructible_from<status_or, std::in_place_t, V&&>
    [[nodiscard]]
    static status_or from_value(V&& value) noexcept(std::is_nothrow_constructible_v<T, V&&>)
    {
        return status_or{std::in_place, std::forward<V>(value)};
    }

    template <typename E>
        requires std::constructible_from<absl::Status, E&&>
    [[nodiscard]]
    static status_or from_error(E&& error)
    {
        return status_or{absl::Status{std::forward<E>(error)}};
    }
};

#endif
