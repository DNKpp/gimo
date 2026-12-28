//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_BOOST_SYSTEM_ERROR_CODE_HPP
#define GIMO_EXT_BOOST_SYSTEM_ERROR_CODE_HPP

#pragma once

#if __has_include(<boost/system/error_code.hpp>)
    #include <boost/system/error_code.hpp> // IWYU pragma: export
#else
    #error "The Boost.System library (<boost/system/error_code.hpp>) is required for <gimo_ext/boost-system-error-code.hpp>; "
"make it available via the include-paths."
#endif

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
 * \brief Adapts `boost::system::error_code`.
 * \ingroup INTEGRATION_BOOST_SYSTEM
 * \details The `boost::system::error_code` is its own error, unless it denotes success.
 */
template <>
struct gimo::traits<boost::system::error_code>
{
    using category = gimo::category::status_like<boost::system::error_code>;

    [[nodiscard]]
    static bool has_value(boost::system::error_code const& status) noexcept
    {
        return !status;
    }

    [[nodiscard]]
    static boost::system::error_code error(boost::system::error_code const& status) noexcept
    {
        return status;
    }

    [[nodiscard]]
    static boost::system::error_code from_value() noexcept
    {
        return boost::system::error_code{};
    }

    [[nodiscard]]
    static boost::system::error_code from_error(boost::system::error_code const error) noexcept
    {
        return error;
    }
};

#endif
