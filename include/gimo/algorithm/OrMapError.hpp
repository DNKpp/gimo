//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Concepts.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"
#include "gimo/algorithm/Common.hpp"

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
        std::invoke_result_t<Action, next::detail::error_result_t<Fallible>>>;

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
                static_assert(next::detail::dry_v<Observable, loud>, "The or_map_error algorithm requires an expected-like input.");
                return false;
            }
            else if constexpr (!std::invocable<Action, next::detail::error_result_t<Observable>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action invocable with the expected's error.");
                return false;
            }
            else if constexpr (std::is_void_v<std::invoke_result_t<Action, next::detail::error_result_t<Observable>>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action returning a value. Use or_tap_error for side effects.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action, next::detail::error_result_t<Observable>>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!rebindable_error_to<Observable, std::invoke_result_t<Action, next::detail::error_result_t<Observable>>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an expected-like whose error-type can be rebound.");
                return false;
            }
            else if constexpr (!next::detail::value_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_map_error algorithm requires the input's value to be propagatable to the rebound expected-like.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr next::detail::propagated_value_t<result_t<Fallible, Action>, Fallible> on_value(Action&& /*action*/, Fallible&& closure)
        {
            return next::detail::propagate_value<result_t<Fallible, Action>, Fallible>(closure);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible, Action> on_null(Action&& action, Fallible&& closure)
        {
            return next::detail::construct_from_error<result_t<Fallible, Action>>(
                std::invoke(
                    std::forward<Action>(action),
                    next::detail::forward_error<Fallible>(closure)));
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
     * \brief Creates a pipeline step that transforms the error of an expected-like type.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` with the underlying error of the input.
     * The result of this invocation is wrapped as an error into a new instance of the `expected_like` container.
     *
     * Let `T` be the (possibly cv-qualified) reference to the error extracted from the input `expected_like`.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the return-type without any cv- and reference-qualifiers will become the error-type of the resulting `expected_like`.
     * The result always owns its error: a returned reference is just forwarded into the new error.
     * \snippet OrMapError.cpp map error
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     *
     * \note This algorithm is known as `transform_error` in the C++ standard library (e.g., `std::expected::transform_error`).
     * \note The `expected_like` type must support error-type rebinding (see `gimo::traits::rebind_error`),
     * and the input's value must be propagatable to the rebound type. The same requirements apply as for `or_else`,
     * i.e. the rebound type must be constructible from the input (only if the error-type remains unchanged) or its value.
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
