//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_ERRC_HPP
#define GIMO_EXT_STD_ERRC_HPP

#pragma once

#include <system_error>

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
 * \brief Adapts `std::errc`.
 * \ingroup INTEGRATION_STD
 * \details The `std::errc` is its own error, unless it's value-initialized, which denotes success (e.g. for `std::from_chars`).
 */
template <>
struct gimo::traits<std::errc>
{
    using category = gimo::category::status_like<std::errc>;

    [[nodiscard]]
    static constexpr bool has_value(std::errc const status) noexcept
    {
        return status == std::errc{};
    }

    [[nodiscard]]
    static constexpr std::errc error(std::errc const status) noexcept
    {
        return status;
    }

    [[nodiscard]]
    static constexpr std::errc from_value() noexcept
    {
        return std::errc{};
    }

    [[nodiscard]]
    static constexpr std::errc from_error(std::errc const error) noexcept
    {
        return error;
    }
};

#endif
