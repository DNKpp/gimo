//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_EXCEPTION_PTR_HPP
#define GIMO_EXT_STD_EXCEPTION_PTR_HPP

#pragma once

#include <exception>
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
 * \brief Adapts `std::exception_ptr`.
 * \ingroup INTEGRATION_STD
 * \details The `std::exception_ptr` is its own error, unless it's null, which denotes success.
 * The type of the actual exception is erased, thus accessing it is up to the actions.
 */
template <>
struct gimo::traits<std::exception_ptr>
{
    using category = gimo::category::status_like<std::exception_ptr>;

    [[nodiscard]]
    static bool has_value(std::exception_ptr const& status) noexcept
    {
        return status == nullptr;
    }

    [[nodiscard]]
    static std::exception_ptr const& error(std::exception_ptr const& status) noexcept
    {
        return status;
    }

    [[nodiscard]]
    static std::exception_ptr&& error(std::exception_ptr&& status) noexcept
    {
        return std::move(status);
    }

    [[nodiscard]]
    static std::exception_ptr from_value() noexcept
    {
        return std::exception_ptr{};
    }

    [[nodiscard]]
    static std::exception_ptr from_error(std::exception_ptr error) noexcept
    {
        return error;
    }
};

#endif
