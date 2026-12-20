//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_THEN_HPP
#define GIMO_ALGORITHM_AND_THEN_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_then
{
    template <typename Nullable, typename Action>
    using result_t = std::remove_cvref_t<value_invoke_result_t<Action, Nullable>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires forwardable<value_invoke_result_t<Action, Nullable>>;
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires forwardable<value_invoke_result_t<Action, Expected>>;
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    struct traits
    {
        static constexpr state state_after_value = state::unknown;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_then::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
        {
            return detail::invoke_with_value<Nullable>(std::forward<Action>(action), opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
        {
            return detail::construct_empty<result_t<Nullable, Action>>();
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
        {
            return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!requires { typename result_t<Nullable, Action>; })
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action invocable with the nullable's value.");
            }
            else
            {
                using Result = result_t<Nullable, Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable. Use and_tap for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<value_invoke_result_t<Action, Nullable>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The and_then algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (expected_like<Nullable> && !expected_like<Result>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The and_then algorithm requires an action returning an expected-like type, when applied on an expected-like type.");
                }
                else if constexpr (expected_like<Nullable>)
                {
                    if constexpr (!std::same_as<error_t<Result>, error_t<Nullable>>)
                    {
                        static_assert(
                            always_false_v<Nullable>,
                            "The and_then algorithm requires an action returning an expected-like type with the same error-type. Use or_map_error to change it.");
                    }
                    else
                    {
                        static_assert(
                            constructible_from_error<Result, error_result_t<Nullable>>,
                            "The and_then algorithm requires an action returning an expected-like type, which is constructible from the input's error.");
                    }
                }
                else
                {
                    static_assert(
                        constructible_from_null<Result>,
                        "The and_then algorithm requires an action returning a nullable, which is constructible from null.");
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
        using and_then_t = BasicAlgorithm<and_then::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that continues with the nullable returned by the specified action.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning a nullable.
     * \return A Pipeline step containing the `and_then` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input and yields its result.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers, which must be a `nullable`.
     * A returned reference is just forwarded into the new nullable.
     * It's neither required to have the same value-type as the input, nor to be the same kind of nullable.
     * \snippet AndThen.cpp chain fallible operations
     *
     * This is especially useful for pointer-like inputs, as they are not supported by `and_map`.
     * \snippet AndThen.cpp choose the nullable
     *
     * To propagate the null-state, the returned type must be
     * - constructible from null (see `gimo::constructible_from_null`), if the input is a plain nullable.
     * - an `expected_like` type with the **exact same** error-type, which is constructible from the input's error
     * (see `gimo::constructible_from_error`), if the input is `expected_like`.
     *
     * \note `and_then` is meant for altering the value; use `or_map_error` beforehand to change the error-type.
     * \note If the `action` can not fail, use `and_map` instead. For side effects only (e.g., logging), use `and_tap`.
     *
     * \attention The `action` may return a nullable, which just refers to the received value (e.g., a `std::string_view` inside a `std::optional`).
     * It's up to the user to ensure that the value outlives the result. Be aware that the value may be owned by a temporary,
     * even if the pipeline is executed with an lvalue (e.g., when a previous step yielded a new object).
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_then(Action&& action)
    {
        using Algorithm = detail::and_then_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
