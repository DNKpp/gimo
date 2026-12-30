//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_ABSL_STATUS_HPP
#define GIMO_EXT_ABSL_STATUS_HPP

#pragma once

#if __has_include(<absl/status/status.h>)
    #include <absl/status/status.h>
#else
    #error "The Abseil library (<absl/status/status.h>) is required for <gimo_ext/absl-status.hpp>; "
"make it available via the include-paths."
#endif

#include <utility>

namespace gimo
{
    template <typename T>
    struct traits;

    namespace category
    {
        template <typename Error>
        struct status_like;
    }
}

/**
 * \brief Adapts `absl::Status`.
 * \ingroup INTEGRATION_ABSL
 * \details The `absl::Status` is its own error, unless it denotes success.
 */
template <>
struct gimo::traits<absl::Status>
{
    using category = gimo::category::status_like<absl::Status>;

    [[nodiscard]]
    static bool has_value(absl::Status const& status) noexcept
    {
        return status.ok();
    }

    [[nodiscard]]
    static absl::Status const& error(absl::Status const& status) noexcept
    {
        return status;
    }

    [[nodiscard]]
    static absl::Status&& error(absl::Status&& status) noexcept
    {
        return std::move(status);
    }

    [[nodiscard]]
    static absl::Status from_value() noexcept
    {
        return absl::Status{};
    }

    [[nodiscard]]
    static absl::Status from_error(absl::Status error) noexcept
    {
        return error;
    }
};

#endif
