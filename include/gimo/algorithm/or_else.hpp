//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_HPP
#define GIMO_ALGORITHM_OR_ELSE_HPP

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

namespace gimo::detail::or_else
{
    template <typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else algorithm requires an action invocable without any arguments. To receive the error of a fallible, use or_else_error.");
                return false;
            }
            else if constexpr (std::is_void_v<result_t<Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else algorithm requires an action returning an observable. Use or_tap for side effects.");
                return false;
            }
            else if constexpr (!observable<result_t<Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else algorithm requires an action returning an observable.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Action>, Observable>)
            {
                using Result = result_t<Action>;
                if constexpr (!std::same_as<value_t<Result>, value_t<Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else algorithm requires an action returning an observable with the same value-type.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else algorithm requires the input's value to be propagatable to the returned observable.");
                }

                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Action>, Observable> on_value(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_value<result_t<Action>, Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Action> on_null(Action&& action, Observable&& /*opt*/)
        {
            return std::invoke(std::forward<Action>(action));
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
     * - the **exact same** type as the input
     * - a **different** `observable` type, whose value-type is the same as the input's
     * (e.g., `std::shared_ptr<int>` may be recovered by `std::optional<int>`, but not by `std::optional<long>`).
     *
     * \snippet or_else.cpp recover with fallback
     *
     * The `action` is always nullary, even for `fallible` inputs, whose error is then simply not queried.
     * \note Use `or_else_error` to receive the error of a fallible.
     * \details
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new observable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap` instead.
     * \details
     * On the value path, the input's value-state is propagated to the resulting type:
     * - If both types are the same and the result can be constructed from the input, the input is passed on.
     * - Otherwise, the result is created from the input's value (see `gimo::constructible_from_value`).
     * For a `void` value-type, the result is created without any value.
     *
     * E.g., an lvalue `std::unique_ptr<int>` can not be recovered by another `std::unique_ptr<int>`,
     * as it can neither be copied nor be created from a value, but by a `std::optional<int>`, which receives a copy of the contained `int`.
     * \snippet or_else.cpp recover with different nullable
     *
     * This also enables promoting a nullable to an expected-like: on null, the `action` may either recover with a fallback value
     * or explain the absence with an error.
     * \snippet or_else.cpp promote to expected
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#mixing)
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
