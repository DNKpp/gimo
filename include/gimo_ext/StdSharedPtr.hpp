//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_SHARED_PTR_HPP
#define GIMO_EXT_STD_SHARED_PTR_HPP

#pragma once

#include <cstddef>
#include <memory>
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

template <typename T>
    requires(!std::is_array_v<T> && !std::is_void_v<T>)
struct gimo::traits<std::shared_ptr<T>>
{
    using category = gimo::category::nullable<std::remove_cv_t<T>>;

    static constexpr std::nullptr_t null{};
};

#endif
