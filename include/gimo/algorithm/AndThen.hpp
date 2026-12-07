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

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_then
{
    template <typename Nullable, typename Action>
    using result_t = std::invoke_result_t<
        Action,
        value_result_t<Nullable>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::is_invocable_v<Action, value_result_t<Nullable>>)
        {
            static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action invocable with the nullable's value.");
        }
        else
        {
            using Result = result_t<Nullable, Action>;

            if constexpr (!nullable<Result>)
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action with a nullable return-type.");
            }
            else if constexpr (!unqualified<Result>)
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable by value.");
            }
            else if constexpr (expected_like<Nullable>)
            {
                static_assert(
                    expected_like<Result>,
                    "The and_then algorithm requires an action returning an expected-like type, when applied on an expected-like type.");
                static_assert(
                    constructible_from_error<Result, error_result_t<Nullable>>,
                    "The and_then algorithm requires an action returning an expected-like type, which is constructible from the input's error.");
            }
            else
            {
                static_assert(
                    constructible_from_null<Result>,
                    "The and_then algorithm requires an action returning a nullable, which is constructible from null.");
            }
        }

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
    {
        return std::invoke(
            std::forward<Action>(action),
            detail::forward_value<Nullable>(opt));
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::invoke(
            std::forward<Next>(next),
            and_then::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
    {
        return detail::construct_empty<result_t<Nullable, Action>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
    {
        return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            and_then::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_then::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_then::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_then::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_then::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_then::print_diagnostics<Nullable, Action>();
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
     * \brief Creates a pipeline step that applies a function returning a nullable type.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_then` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     * The `action` **must** return a `nullable` type.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the decayed return-type will become the resulting nullable-type.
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
