//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_HPP
#define GIMO_ALGORITHM_AND_MAP_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_map
{
    template <typename Nullable, typename Action>
    using result_t = rebind_value_t<
        Nullable,
        std::invoke_result_t<Action, value_result_t<Nullable>>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires transferable<std::invoke_result_t<Action, value_result_t<Nullable>>>;
        requires rebindable_value_to<Nullable, std::invoke_result_t<Action, value_result_t<Nullable>>>;
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires transferable<std::invoke_result_t<Action, value_result_t<Expected>>>;
        requires rebindable_value_to<Expected, std::invoke_result_t<Action, value_result_t<Expected>>>;
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::is_invocable_v<Action, value_result_t<Nullable>>)
        {
            static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action invocable with the nullable's value.");
        }
        else if constexpr (std::is_void_v<std::invoke_result_t<Action, value_result_t<Nullable>>>)
        {
            static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action returning a value. Use and_tap for side effects.");
        }
        else if constexpr (!rebindable_value_to<Nullable, std::invoke_result_t<Action, value_result_t<Nullable>>>)
        {
            static_assert(
                always_false_v<Nullable>,
                "The and_map algorithm requires a nullable whose value-type can be rebound. Use and_then to choose the resulting nullable explicitly.");
        }
        else if constexpr (expected_like<Nullable>)
        {
            static_assert(
                constructible_from_error<result_t<Nullable, Action>, error_result_t<Nullable>>,
                "The and_map algorithm requires an expected-like whose rebound type is constructible from the input's error.");
        }
        else
        {
            static_assert(
                constructible_from_null<result_t<Nullable, Action>>,
                "The and_map algorithm requires a nullable whose rebound type is constructible from null.");
        }

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
    {
        return construct_from_value<result_t<Nullable, Action>>(
            std::invoke(
                std::forward<Action>(action),
                detail::forward_value<Nullable>(opt)));
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            and_map::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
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

    template <nullable Nullable, typename Action, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            and_map::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_map::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_map::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_map::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_map::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_map::print_diagnostics<Nullable, Action>();
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_map_t = BasicAlgorithm<and_map::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the underlying value.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_map` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     * The result of this invocation is wrapped into a new instance of the nullable container.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the decayed return-type will become the value-type of the resulting nullable.
     * \snippet AndMap.cpp map value
     *
     * Multiple steps can be chained; the null-check is then performed only once.
     * \snippet AndMap.cpp chain maps
     * \see https://en.wikipedia.org/wiki/Map_(higher-order_function)
     *
     * \note This algorithm is known as `transform` in the C++ standard library (e.g., `std::optional::transform`).
     * \note The `nullable` type must support value-type rebinding (see `gimo::traits::rebind_value`).
     * Additionally, to propagate the null-state, the rebound type must be constructible from null (see `gimo::constructible_from_null`).
     * For `expected_like` inputs, the rebound type must instead be constructible from the input's error (see `gimo::constructible_from_error`).
     *
     * Pointer-like types (e.g., raw-pointers, `std::unique_ptr` and `std::shared_ptr`) do intentionally not support this,
     * as storing the transformed value would require a hidden allocation.
     * Use `and_then` for such inputs and let the `action` choose the resulting nullable explicitly (e.g., `std::optional`).
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_map(Action&& action)
    {
        using Algorithm = detail::and_map_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
