//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_HPP
#define GIMO_ALGORITHM_OR_ELSE_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else
{
    template <typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action>>;

    template <typename Nullable, typename Action>
    concept applicable = std::invocable<Action>
                      && forwardable<std::invoke_result_t<Action>>
                      && value_propagatable_from<result_t<Action>, Nullable>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else::applicable<Nullable, Action>;

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Action>, Nullable> on_value(Action&& /*action*/, Nullable&& opt)
        {
            return detail::propagate_value<result_t<Action>, Nullable>(opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Action> on_null(Action&& action, Nullable&& /*opt*/)
        {
            return std::invoke(std::forward<Action>(action));
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_else algorithm requires an action invocable without any arguments. To receive the error of an expected-like, use or_else_error.");
            }
            else
            {
                using Result = result_t<Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable. Use or_tap for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<std::invoke_result_t<Action>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (!std::same_as<value_t<Result>, value_t<Nullable>>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable with the same value-type.");
                }
                else
                {
                    static_assert(
                        value_propagatable_from<Result, Nullable>,
                        "The or_else algorithm requires the input's value to be propagatable to the returned nullable.");
                }
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_else_t = BasicAlgorithm<or_else::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that handles the null/error case.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A nullary operation.
     * \return A Pipeline step containing the `or_else` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` and yields its result.
     *
     * `or_else` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - the **exact same** `nullable` type as the input
     * - a **different** `nullable` type, whose value-type is the same as the input's
     * (e.g., `std::shared_ptr<int>` may be recovered by `std::optional<int>`, but not by `std::optional<long>`).
     *
     * \snippet OrElse.cpp recover with fallback
     *
     * The `action` is always nullary, even for `expected_like` inputs, whose error is then simply not queried.
     * \note Use `or_else_error` to receive the error of an expected-like.
     * \details
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new nullable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap` instead.
     * \details
     * On the value path, the resulting nullable must be constructible from the input or its value:
     * - If both types are the same and the input can be used to construct the result, the input itself is propagated.
     * - Otherwise, the result is constructed from the input's value.
     *
     * In both cases, the value-category of the input is respected, i.e. an lvalue is copied and an rvalue is moved.
     * If the input itself is propagated to another step, it's neither copied nor moved;
     * an lvalue is then received as const-ref by that step, regardless of which path has been taken.
     * E.g., an lvalue `std::unique_ptr<int>` can not be recovered by another `std::unique_ptr<int>`,
     * but by a `std::optional<int>`, which receives a copy of the contained `int`.
     * \snippet OrElse.cpp recover with different nullable
     *
     * This also enables promoting a nullable to an expected-like: on null, the `action` may either recover with a fallback value
     * or explain the absence with an error.
     * \snippet OrElse.cpp promote to expected
     * \note Two value-types are considered the same, if they are equal after removing references and cv-qualifiers.
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else(Action&& action)
    {
        using Algorithm = detail::or_else_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
