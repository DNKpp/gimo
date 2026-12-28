//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_ERROR_CODE_HPP
#define GIMO_EXT_STD_ERROR_CODE_HPP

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
 * \brief Adapts `std::error_code`.
 * \ingroup INTEGRATION_STD
 * \details The `std::error_code` is its own error, unless it denotes success.
 */
template <>
struct gimo::traits<std::error_code>
{
    using category = gimo::category::status_like<std::error_code>;

    [[nodiscard]]
    static bool has_value(std::error_code const& status) noexcept
    {
        return !status;
    }

    [[nodiscard]]
    static std::error_code error(std::error_code const& status) noexcept
    {
        return status;
    }

    [[nodiscard]]
    static std::error_code from_value() noexcept
    {
        return std::error_code{};
    }

    [[nodiscard]]
    static std::error_code from_error(std::error_code const error) noexcept
    {
        return error;
    }
};

#endif
