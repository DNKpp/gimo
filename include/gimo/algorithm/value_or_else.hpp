//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_VALUE_OR_ELSE_HPP
#define GIMO_ALGORITHM_VALUE_OR_ELSE_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/core.hpp"
#include "../detail/utility.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::value_or_else
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an observable with a non-void value-type.");
                return false;
            }
            else if constexpr (!requires { requires forwardable<value_result_t<Observable>>; })
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an observable, whose value is forwardable.");
                return false;
            }
            else if constexpr (!std::invocable<Action>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or_else algorithm requires an action invocable without any arguments.");
                return false;
            }
            else if constexpr (!std::same_as<std::remove_cvref_t<std::invoke_result_t<Action>>, value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an alternative of exactly the observable's value-type.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The value_or(_else) algorithm requires an alternative that can be forwarded into an independent object.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr auto on_value(Action&& /*action*/, Observable&& opt)
        {
            return detail::forward_value<Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Observable&& /*opt*/)
        {
            return static_cast<value_t<Observable>>(
                std::invoke(std::forward<Action>(action)));
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using value_or_else_t = BasicAlgorithm<
            value_or_else::traits,
            std::remove_cvref_t<Action>>;

        template <typename Alternative>
        using value_or_t = value_or_else_t<
            BoundBack<std::identity, std::decay_t<Alternative>>>;
    }

    /**
     * \brief Creates a terminating pipeline step that returns the contained value or invokes a fallback action if there is none.
     * \ingroup ALGORITHM
     * \tparam Action The fallback action type.
     * \param action A nullary operation that produces an alternative value.
     * \return A Pipeline step containing the `value_or_else` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Invokes `action` and returns its result.
     *
     * The action is invoked only if the input does not contain a value; thus, the alternative is only created when it's actually needed.
     * The `action` must return exactly the input's value-type (or a reference to it), as the alternative is never implicitly converted.
     * \snippet value_or_else.cpp create alternative on demand
     *
     * \note If the alternative already exists or is cheap to create, `value_or` is more convenient.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Observables with a `void` value-type (e.g., status-likes) are not supported, as there is no value to return.
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#conversions)
     */
    template <std::invocable Action>
    [[nodiscard]]
    constexpr auto value_or_else(Action&& action)
    {
        using Algorithm = detail::value_or_else_t<Action>;

        return Pipeline{
            std::tuple<Algorithm>{std::forward<Action>(action)}};
    }

    /**
     * \brief Creates a terminating pipeline step that returns the contained value or a specified alternative if there is none.
     * \ingroup ALGORITHM
     * \tparam Alternative The alternative value type.
     * \param alternative The alternative value to use if the input does not contain a value.
     * \return A Pipeline step containing the `value_or` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Returns the specified alternative.
     *
     * The unqualified `Alternative` must be exactly the input's value-type, as the alternative is never implicitly converted.
     * \note The alternative is stored in the pipeline and thus always created, even if it's never needed.
     * Use `value_or_else` to defer an expensive construction.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Observables with a `void` value-type (e.g., status-likes) are not supported, as there is no value to return.
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#conversions)
     */
    template <typename Alternative>
    [[nodiscard]]
    constexpr auto value_or(Alternative&& alternative)
    {
        using Algorithm = detail::value_or_t<Alternative>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Alternative>(alternative)}};
    }
}

#endif
