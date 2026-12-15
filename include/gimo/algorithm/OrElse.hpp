//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_HPP
#define GIMO_ALGORITHM_OR_ELSE_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else
{
    template <typename Nullable, typename Action>
    using result_t = std::conditional_t<
        std::is_void_v<std::invoke_result_t<Action>>,
        std::remove_cvref_t<Nullable>,
        std::invoke_result_t<Action>>;

    template <typename Result, typename Nullable>
    concept propagating_result = std::is_void_v<Result>
                              || std::same_as<Result, std::remove_cvref_t<Nullable>>;

    template <typename Result, typename Nullable>
    concept rebinding_result = !propagating_result<Result, Nullable>
                            && nullable<Result>
                            && unqualified<Result>
                            && std::same_as<
                                std::remove_cvref_t<value_result_t<Nullable>>,
                                std::remove_cvref_t<value_result_t<Result>>>
                            && constructible_from_value<Result, value_result_t<Nullable>>;

    template <typename Nullable, typename Action>
    concept applicable = std::invocable<Action>
                      && ((propagating_result<std::invoke_result_t<Action>, Nullable> && forwardable<Nullable>)
                          || rebinding_result<std::invoke_result_t<Action>, Nullable>);

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::invocable<Action>)
        {
            static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action invocable without any arguments.");
        }
        else
        {
            using Result = std::invoke_result_t<Action>;
            if constexpr (propagating_result<Result, Nullable>)
            {
                static_assert(forwardable<Nullable>, "The or_else algorithm requires a forwardable nullable.");
            }
            else
            {
                if constexpr (!nullable<Result>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else algorithm requires an action returning void, the same nullable type or a nullable with the same value-type.");
                }
                else
                {
                    static_assert(unqualified<Result>, "The or_else algorithm requires an action returning an unqualified type (no reference or const).");

                    if constexpr (std::same_as<std::remove_cvref_t<value_result_t<Nullable>>, std::remove_cvref_t<value_result_t<Result>>>)
                    {
                        static_assert(
                            constructible_from_value<std::remove_cvref_t<Result>, value_result_t<Nullable>>,
                            "The or_else algorithm requires the returned nullable to be constructible from the input's value.");
                    }
                    else
                    {
                        static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable with the same value-type.");
                    }
                }
            }
        }

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr decltype(auto) on_value(Action&& /*action*/, Nullable&& opt)
    {
        if constexpr (propagating_result<std::invoke_result_t<Action>, Nullable>)
        {
            return std::forward<Nullable>(opt);
        }
        else
        {
            return detail::rebind_value<result_t<Nullable, Action>, Nullable>(opt);
        }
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
            or_else::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr decltype(auto) on_null(Action&& action, Nullable&& opt)
    {
        if constexpr (std::is_void_v<std::invoke_result_t<Action>>)
        {
            // msvc release builds issues `C4702: unreachable code` false-positive warnings, if an action always throws.
#if GIMO_DETAIL_HAS_EXCEPTIONS
            try
            {
                std::invoke(std::forward<Action>(action));
                return std::forward<Nullable>(opt);
            }
            catch (...)
            {
                throw;
            }
#else
            std::invoke(std::forward<Action>(action));
            return std::forward<Nullable>(opt);
#endif
        }
        else
        {
            return std::invoke(std::forward<Action>(action));
        }
    }

    template <nullable Nullable, typename Action, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::invoke(
            std::forward<Next>(next),
            or_else::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <nullable Nullable, typename Action, typename Next, typename... Steps>
        requires std::is_void_v<std::invoke_result_t<Action>>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            or_else::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else::applicable<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else::print_diagnostics<Nullable, Action>();
            }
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
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed),
     * converted to the resulting nullable-type if necessary (see below).
     * - **On Null**: Invokes the `action` and yields its result.
     * If `void` is returned, the input is propagated as-is (i.e., it keeps its null-state or error).
     *
     * `or_else` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - `void`
     * - the **exact same** (unqualified) `nullable` type as the input
     * - a **different** (unqualified) `nullable` type, whose value-type is the same as the input's
     * (e.g., `std::optional<int>` may be recovered by `std::shared_ptr<int>`, but not by `std::optional<long>`).
     *
     * The resulting type is the `action`'s return-type, or the input's type, if `void` is returned.
     *
     * In the first two cases, the input itself is propagated on the value path (and on the null path, if `void` is returned).
     * As the result is returned by value, the input must then be forwardable,
     * i.e. the nullable type must be constructible and assignable from the input's value-category
     * (e.g. an lvalue of a move-only nullable is not supported).
     *
     * In the latter case, the value state is propagated by constructing the resulting nullable from the input's value
     * (forwarded with the input's value-category, i.e. copied from an lvalue and moved from an rvalue), instead of forwarding the input itself.
     * Therefore, the input does not have to be forwardable, but the resulting nullable must be constructible from the input's value
     * (e.g. an lvalue `std::unique_ptr<int>` may be recovered by a `std::optional<int>`, which receives a copy of the contained `int`).
     *
     * This also enables promoting a nullable to an expected-like: on null, the `action` may either recover with a fallback value
     * or explain the absence with an error.
     * \code{.cpp}
     * std::expected<int, std::string> const result = gimo::apply(
     *     std::optional<int>{},
     *     gimo::or_else([] { return std::expected<int, std::string>{std::unexpect, "No value."}; }));
     * \endcode
     * \note Two value-types are considered the same, if they are equal after removing references and cv-qualifiers.
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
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
