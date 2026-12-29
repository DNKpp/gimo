//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_HPP
#define GIMO_ALGORITHM_AND_MAP_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/utility.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"

#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_map
{
    template <typename Observable, typename Action>
    using result_t = rebind_value_t<
        Observable,
        value_invoke_result_t<Action, Observable>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename value_invoke_result_t<Action, Observable>; })
            {
                static_assert(dry_v<Observable, loud>, "The and_map algorithm requires an action invocable with the observable's value.");
                return false;
            }
            else if constexpr (std::is_void_v<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_map algorithm requires an action returning a value. Use and_tap for side effects.");
                return false;
            }
            else if constexpr (!forwardable<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!rebindable_value_to<Observable, value_invoke_result_t<Action, Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires an observable whose value-type can be rebound. Use and_map_as to choose the resulting observable explicitly.");
                return false;
            }
            else if constexpr (!null_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires a rebound observable, into which the input's null-state can be propagated.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable, Action> on_value(Action&& action, Observable&& opt)
        {
            return detail::construct_from_value<result_t<Observable, Action>>(
                detail::invoke_with_value<Observable>(std::forward<Action>(action), opt));
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_null_t<result_t<Observable, Action>, Observable> on_null(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_null<result_t<Observable, Action>, Observable>(opt);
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
     * \brief Creates a pipeline step that transforms the value.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation (nullary, if the input's value-type is `void`).
     * \return A Pipeline step containing the `and_map` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the value of the input.
     * The result of this invocation becomes the value of a new observable of the rebound type (see `gimo::rebind_value_t`).
     * - **On Null**: Propagates the null-state (or error) immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`,
     * while the return-type without any cv- and reference-qualifiers will become the value-type of the result.
     * The result always owns its value: a returned reference is just forwarded into the new value.
     * \snippet and_map.cpp map value
     *
     * Multiple steps can be chained; the null-check is then performed only once.
     * \snippet and_map.cpp chain maps
     * \see https://en.wikipedia.org/wiki/Map_(higher-order_function)
     *
     * \note This algorithm is known as `transform` in the C++ standard library (e.g., `std::optional::transform`).
     * In contrast to `std::optional::transform` since C++26, a returned reference never leads to an observable, which just refers to a value.
     * If that is desired, use `and_then` and let the `action` choose the resulting observable explicitly.
     * \note The input's type must support value-type rebinding (see `gimo::traits::rebind_value` and `gimo::rebindable_value_to`).
     * Additionally, the input's null-state must be propagatable to the rebound type:
     * a rebound `nullable` is created from its null, a rebound `fallible` from the input's error (see `gimo::constructible_from_error`).
     *
     * Pointer-like types (e.g., raw-pointers, `std::unique_ptr` and `std::shared_ptr`) do intentionally not support this,
     * as storing the transformed value would require a hidden allocation.
     * Use `and_map_as` for such inputs and choose the resulting observable explicitly (e.g., `std::optional`).
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#ownership)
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
