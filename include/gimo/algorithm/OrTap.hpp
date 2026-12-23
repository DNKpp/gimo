//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_TAP_HPP
#define GIMO_ALGORITHM_OR_TAP_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Concepts.hpp"
#include "gimo/Config.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"
#include "gimo/algorithm/Common.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_tap
{
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_tap algorithm requires an action invocable without any arguments. To receive the error of an expected-like, use or_tap_error.");
                return false;
            }
            else if constexpr (!std::is_void_v<std::invoke_result_t<Action>>)
            {
                static_assert(
                    next::detail::dry_v<Observable, loud>,
                    "The or_tap algorithm requires an action returning void. Use or_else for recovery.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_value(Action&& /*action*/, Observable&& opt) noexcept
        {
            return std::forward<Observable>(opt);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_null(Action&& action, Observable&& opt)
        {
            std::invoke(std::forward<Action>(action));
            return std::forward<Observable>(opt);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_tap_t = BasicAlgorithm<or_tap::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the null/error case without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A nullary operation returning `void`.
     * \return A Pipeline step containing the `or_tap` algorithm.
     * \details
     * - **On Value**: Propagates the input as-is (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` and then propagates the input as-is (i.e., it keeps its null-state or error).
     *
     * The `action` is always invoked without any arguments, independent of the actual nullable type.
     * Hence, `or_tap` is applicable on any nullable, including `expected_like` types, whose error is simply not queried.
     * \note Use `or_tap_error` to receive the error of an expected-like.
     * \details
     * `or_tap` is meant for side effects only (e.g., logging or throwing).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For recovery, use `or_else` instead.
     * \details
     * \snippet OrTap.cpp observe null
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_tap(Action&& action)
    {
        using Algorithm = detail::or_tap_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
