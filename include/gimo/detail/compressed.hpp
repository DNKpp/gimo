//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_COMPRESSED_HPP
#define GIMO_DETAIL_COMPRESSED_HPP

#pragma once

#include "../config.hpp"

#include <type_traits>
#include <utility>

namespace gimo::detail
{
    /**
     * \brief Stores an object, without requiring any space for empty types, when it's used as a base-class.
     * \tparam T The type of the stored object.
     */
    template <typename T, typename Tag = void>
    struct compressed
    {
        GIMO_DETAIL_NO_UNIQUE_ADDRESS T value;

        [[nodiscard]]
        constexpr T& get() & noexcept
        {
            return value;
        }

        [[nodiscard]]
        constexpr T const& get() const& noexcept
        {
            return value;
        }

        [[nodiscard]]
        constexpr T&& get() && noexcept
        {
            return std::move(value);
        }

        [[nodiscard]]
        constexpr T const&& get() const&& noexcept
        {
            return std::move(value);
        }
    };

    template <typename T, typename Tag>
        requires std::is_empty_v<T>
              && (!std::is_final_v<T>)
    struct compressed<T, Tag>
        : public T
    {
        [[nodiscard]]
        constexpr T& get() & noexcept
        {
            return *this;
        }

        [[nodiscard]]
        constexpr T const& get() const& noexcept
        {
            return *this;
        }

        [[nodiscard]]
        constexpr T&& get() && noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        constexpr T const&& get() const&& noexcept
        {
            return std::move(*this);
        }
    };
}

#endif
