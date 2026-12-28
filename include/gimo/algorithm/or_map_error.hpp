//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_HPP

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

namespace gimo::detail::or_map_error
{
    template <typename Fallible, typename Action>
    using result_t = rebind_error_t<
        Fallible,
        std::invoke_result_t<Action, error_result_t<Fallible>>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The or_map_error algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (!std::invocable<Action, error_result_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_map_error algorithm requires an action invocable with the fallible's error.");
                return false;
            }
            else if constexpr (std::is_void_v<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action returning a value. Use or_tap_error for side effects.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!rebindable_error_to<Observable, std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires a fallible whose error-type can be rebound. Use or_map_error_as to choose the resulting fallible explicitly.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires the input's value to be propagatable to the rebound fallible.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Fallible, Action>, Fallible> on_value(Action&& /*action*/, Fallible&& closure)
        {
            return detail::propagate_value<result_t<Fallible, Action>, Fallible>(closure);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible, Action> on_null(Action&& action, Fallible&& closure)
        {
            return detail::construct_from_error<result_t<Fallible, Action>>(
                std::invoke(
                    std::forward<Action>(action),
                    detail::forward_error<Fallible>(closure)));
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_map_error_t = BasicAlgorithm<or_map_error::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the error of a fallible.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error of the input.
     * The result of this invocation becomes the error of a new observable of the rebound type (see `gimo::rebind_error_t`).
     *
     * Let `T` be the (possibly cv-qualified) reference to the error extracted from the input.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the return-type without any cv- and reference-qualifiers will become the error-type of the result.
     * The result always owns its error: a returned reference is just forwarded into the new error.
     * \snippet or_map_error.cpp map error
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     *
     * \note This algorithm is known as `transform_error` in the C++ standard library (e.g., `std::expected::transform_error`).
     * \note The input's type must support error-type rebinding (see `gimo::traits::rebind_error` and `gimo::rebindable_error_to`),
     * and the input's value must be propagatable to the rebound type. The same requirements apply as for `or_else`,
     * i.e. the rebound type must be constructible from the input (only if the error-type remains unchanged) or its value.
     *
     * Types, which are just an error (e.g., `std::error_code`), do not support this.
     * Use `or_map_error_as` for such inputs and choose the resulting fallible explicitly (e.g., `std::expected`).
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_map_error(Action&& action)
    {
        using Algorithm = detail::or_map_error_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
