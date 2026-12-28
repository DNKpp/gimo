//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_VALUE_HPP
#define GIMO_ALGORITHM_DROP_VALUE_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/core.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"
#include "drop_value_as.hpp"

#include <tuple>
#include <type_traits>

namespace gimo::detail::drop_value
{
    /**
     * \brief Determines the target observable by rebinding the input's value-type to `void`.
     */
    struct rebind_target
    {
        template <fallible Input>
        using type = rebind_value_t<Input, void>;
    };

    struct traits
        : public drop_value_as::traits<rebind_target>
    {
        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value algorithm requires an input, which has a value-type.");
                return false;
            }
            else if constexpr (!requires { requires rebound_value<rebind_value_t<Observable, void>, void>; })
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The drop_value algorithm requires a fallible whose value-type can be rebound to void. Use drop_value_as to choose the resulting fallible explicitly.");
                return false;
            }
            else if constexpr (!null_propagatable_from<rebind_value_t<Observable, void>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The drop_value algorithm requires the input's error to be propagatable to the rebound fallible.");
                return false;
            }
            else
            {
                return true;
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        using drop_value_t = BasicAlgorithm<drop_value::traits, no_action>;
    }

    /**
     * \brief Creates a pipeline step that drops the value of a fallible.
     * \ingroup ALGORITHM
     * \return A Pipeline step containing the `drop_value` algorithm.
     * \details
     * - **On Value**: Discards the value; the result still denotes success.
     * - **On Error**: Propagates the error.
     *
     * The result is the input's type with its value-type rebound to `void` (see `gimo::rebind_value_t`).
     * \snippet drop_value.cpp drop value
     *
     * \note To process the value before it's dropped, use `and_tap` beforehand.
     * \note If the input's type doesn't support value-type rebinding or another fallible is desired, use `drop_value_as`.
     */
    [[nodiscard]]
    constexpr auto drop_value()
    {
        return Pipeline{std::tuple<detail::drop_value_t>{}};
    }
}

#endif
