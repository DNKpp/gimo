//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_FORWARD_HPP
#define GIMO_ALGORITHM_AND_FORWARD_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Next.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_forward
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <next::observable Observable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires next::readable_value<Observable>;
            requires std::invocable<Action, next::detail::value_result_t<Observable>>;
        };

        template <typename Action, next::observable Observable>
        static constexpr void on_value(Action&& action, Observable&& opt)
        {
            std::invoke(
                std::forward<Action>(action),
                next::detail::forward_value<Observable>(opt));
        }

        template <typename Action, next::observable Observable>
        static constexpr void on_null(Action&& /*action*/, Observable&& /*opt*/)
        {
        }

        template <typename Observable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!next::readable_value<Observable>)
            {
                static_assert(always_false_v<Observable>, "The and_forward algorithm requires a nullable with a non-void value-type.");
            }
            else if constexpr (!std::invocable<Action, next::detail::value_result_t<Observable>>)
            {
                static_assert(always_false_v<Observable>, "The and_forward algorithm requires an action invocable with the nullable's value.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_forward_t = BasicAlgorithm<
            and_forward::traits,
            std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a terminating pipeline step that forwards the contained value to the specified action.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_forward` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     *      Any returned value by `action` will be discarded, thus `action` may return `void`.
     * - **On Null**: Silently terminates the pipeline.
     *
     * As there is nothing to forward, nullables with a `void` value-type are not supported.
     * \note To just react to the value-state, use `and_tap`.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_forward(Action&& action)
    {
        using Algorithm = detail::and_forward_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
