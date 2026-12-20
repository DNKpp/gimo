//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_ERROR_HPP
#define GIMO_ALGORITHM_OR_ELSE_ERROR_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else_error
{
    template <typename Expected, typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action, error_result_t<Expected>>>;

    template <typename Nullable, typename Action>
    concept applicable = expected_like<Nullable>
                      && std::invocable<Action, error_result_t<Nullable>>
                      && forwardable<std::invoke_result_t<Action, error_result_t<Nullable>>>
                      && value_propagatable_from<result_t<Nullable, Action>, Nullable>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else_error::applicable<Nullable, Action>;

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Expected, Action>, Expected> on_value(Action&& /*action*/, Expected&& expected)
        {
            return detail::propagate_value<result_t<Expected, Action>, Expected>(expected);
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& action, Expected&& expected)
        {
            return std::invoke(
                std::forward<Action>(action),
                detail::forward_error<Expected>(expected));
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!expected_like<Nullable>)
            {
                static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an expected-like input. Use or_else for plain nullables.");
            }
            else if constexpr (!std::invocable<Action, error_result_t<Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action invocable with the expected's error.");
            }
            else
            {
                using Result = result_t<Nullable, Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else_error algorithm requires an action returning a nullable. Use or_tap_error for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Nullable>>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else_error algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (!std::same_as<value_t<Result>, value_t<Nullable>>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action returning a nullable with the same value-type.");
                }
                else
                {
                    static_assert(
                        value_propagatable_from<Result, Nullable>,
                        "The or_else_error algorithm requires the input's value to be propagatable to the returned nullable.");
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
        using or_else_error_t = BasicAlgorithm<or_else_error::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that handles the error case of an expected-like, based on its error.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation receiving the error.
     * \return A Pipeline step containing the `or_else_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error and yields its result.
     *
     * \note This algorithm is only applicable on `expected_like` inputs; use `or_else` for plain nullables
     * or when the error is not of interest.
     * \details
     * The error is forwarded with the input's value-category, i.e. the `action` may move the error from an rvalue input.
     *
     * `or_else_error` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - the **exact same** type as the input
     * - a **different** `nullable` type, whose value-type is the same as the input's.
     * This may also be an expected-like with a different error-type.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new nullable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap_error` instead.
     * To just transform the error, use `or_map_error`.
     * \details
     * On the value path, the same requirements apply as for `or_else`, i.e. the resulting nullable must be constructible
     * from the input or its value; see `gimo::or_else` for details.
     *
     * \snippet OrElseError.cpp recover from error
     * \note Two value-types are considered the same, if they are equal after removing references and cv-qualifiers.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else_error(Action&& action)
    {
        using Algorithm = detail::or_else_error_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
