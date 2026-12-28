//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_RAW_POINTER_HPP
#define GIMO_EXT_RAW_POINTER_HPP

#pragma once

#include <cstddef>
#include <type_traits>

namespace gimo
{
    template <typename T>
    struct traits;

    namespace category
    {
        template <typename Value>
        struct nullable;
    }
}

/**
 * \brief Support for types of the core language.
 * \defgroup INTEGRATION_LANGUAGE Language
 * \ingroup INTEGRATION
 */

/**
 * \brief Adapts raw pointers.
 * \ingroup INTEGRATION_LANGUAGE
 * \note Pointers to `void` are not supported, as they don't provide an accessible value.
 */
template <typename T>
    requires(!std::is_void_v<T>)
struct gimo::traits<T*>
{
    using category = gimo::category::nullable<std::remove_cv_t<T>>;

    static constexpr std::nullptr_t null{};
};

#endif
