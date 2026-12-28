//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_BOOST_INTRUSIVE_PTR_HPP
#define GIMO_EXT_BOOST_INTRUSIVE_PTR_HPP

#pragma once

#if __has_include(<boost/smart_ptr/intrusive_ptr.hpp>)
    #include <boost/smart_ptr/intrusive_ptr.hpp>
#else
    #error "The Boost.SmartPtr library (<boost/smart_ptr/intrusive_ptr.hpp>) is required for <gimo_ext/boost-intrusive-ptr.hpp>; "
"make it available via the include-paths."
#endif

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
 * \brief Adapts `boost::intrusive_ptr`.
 * \ingroup INTEGRATION_BOOST_SMART_PTR
 * \note Pointers to arrays and to `void` are not supported, as they don't provide a single accessible value.
 */
template <typename T>
    requires(!std::is_array_v<T> && !std::is_void_v<T>)
struct gimo::traits<boost::intrusive_ptr<T>>
{
    using category = gimo::category::nullable<std::remove_cv_t<T>>;

    static constexpr std::nullptr_t null{};
};

#endif
