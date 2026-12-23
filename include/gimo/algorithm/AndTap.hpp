//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_TAP_HPP
#define GIMO_ALGORITHM_AND_TAP_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Concepts.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"
#include "gimo/algorithm/Common.hpp"

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_tap
{
    template <typename Observable>
    using const_ref_t = std::remove_cvref_t<Observable> const&;

    template <typename Observable, typename Action>
    using result_t = next::detail::value_invoke_result_t<Action, const_ref_t<Observable>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename result_t<Observable, Action>; })
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The and_tap algorithm requires an action invocable with the nullable's value, as read from a const lvalue.");
                return false;
            }
            else if constexpr (!std::is_void_v<result_t<Observable, Action>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The and_tap algorithm requires an action returning void. Use and_map or and_then for transformation.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_value(Action&& action, Observable&& opt)
        {
            next::detail::invoke_with_value<const_ref_t<Observable>>(std::forward<Action>(action), opt);
            return std::forward<Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_null(Action&& /*action*/, Observable&& opt) noexcept
        {
            return std::forward<Observable>(opt);
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_tap_t = BasicAlgorithm<and_tap::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the contained value without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning `void`.
     * \return A Pipeline step containing the `and_tap` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value and then propagates the input as-is.
     * - **On Null**: Propagates the input as-is (i.e., `action` is not executed and the input keeps its null-state or error).
     *
     * The value is always read from a const lvalue of the input (independent of the input's actual value-category),
     * so the input is never accessed via a mutable or rvalue path; hence, the value must be readable from a const lvalue.
     * The result of that access is passed to the `action` as-is, as the nullable knows best, how its value shall be provided
     * without altering it (e.g., a view-type may be returned by value, as it may not be usable via const-ref).
     * E.g., for `std::optional<T>` the `action` receives a `T const&`, thus it may accept `T const&` or `T` by value,
     * but neither `T&` nor `T&&`.
     * If the value-type is `void`, the `action` is invoked without any arguments.
     *
     * `and_tap` is meant for side effects only (e.g., logging).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For transformation, use `and_map` or `and_then` instead. To consume the value, use `and_forward`.
     * To observe the null/error case, use `or_tap`.
     * \details
     * \snippet AndTap.cpp observe value
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_tap(Action&& action)
    {
        using Algorithm = detail::and_tap_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
