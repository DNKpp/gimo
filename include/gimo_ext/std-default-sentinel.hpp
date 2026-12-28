//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_STD_DEFAULT_SENTINEL_HPP
#define GIMO_EXT_STD_DEFAULT_SENTINEL_HPP

#pragma once

#include <concepts>
#include <iterator>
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
 * \brief Adapts iterators, which are comparable with `std::default_sentinel`.
 * \ingroup INTEGRATION_STD
 * \details Iterators, which know their own end, are null as soon as they reach it.
 * A value-initialized iterator is expected to denote the end, too.
 * \note Iterators yielding proxies (e.g. `std::counted_iterator<std::vector<bool>::iterator>`) are intentionally not supported,
 * as these are neither the actual value nor independent of the iterated range.
 */
template <std::input_iterator Iterator>
    requires std::sentinel_for<std::default_sentinel_t, Iterator>
          && std::default_initializable<Iterator>
          && std::same_as<std::iter_value_t<Iterator>, std::remove_cvref_t<std::iter_reference_t<Iterator>>>
struct gimo::traits<Iterator>
{
    using category = gimo::category::nullable<std::iter_value_t<Iterator>>;

    // Not every iterator is constructible from `std::default_sentinel`.
    struct null_t
    {
        [[nodiscard]]
        constexpr operator Iterator() const
        {
            return Iterator{};
        }

        [[nodiscard]]
        friend constexpr bool operator==(Iterator const& iterator, null_t const /*tag*/)
        {
            return iterator == std::default_sentinel;
        }
    };

    static constexpr null_t null{};
};

#endif
