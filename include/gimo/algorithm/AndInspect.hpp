//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_INSPECT_HPP
#define GIMO_ALGORITHM_AND_INSPECT_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_inspect
{
    template <typename Nullable>
    using inspected_value_t = value_result_t<std::remove_cvref_t<Nullable> const&>;

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!nullable<std::remove_cvref_t<Nullable> const&>)
        {
            static_assert(always_false_v<Nullable>, "The and_inspect algorithm requires a nullable whose value is readable from a const lvalue.");
        }
        else if constexpr (!std::invocable<Action, inspected_value_t<Nullable>>)
        {
            static_assert(
                always_false_v<Nullable>,
                "The and_inspect algorithm requires an action invocable with the nullable's value, as read from a const lvalue.");
        }
        else
        {
            static_assert(
                std::is_void_v<std::invoke_result_t<Action, inspected_value_t<Nullable>>>,
                "The and_inspect algorithm requires an action returning void. Use transform or and_then for transformation.");
        }

        static_assert(forwardable<Nullable>, "The and_inspect algorithm requires a forwardable nullable.");

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_value(Action&& action, Nullable&& opt)
    {
        std::invoke(
            std::forward<Action>(action),
            detail::forward_value<std::remove_cvref_t<Nullable> const&>(opt));
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            and_inspect::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_null(Action&& /*action*/, Nullable&& opt) noexcept
    {
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(
        Action&& /*action*/,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            std::forward<Nullable>(opt),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires nullable<std::remove_cvref_t<Nullable> const&>;
            requires std::invocable<Action, inspected_value_t<Nullable>>;
            requires std::is_void_v<std::invoke_result_t<Action, inspected_value_t<Nullable>>>;
            requires forwardable<Nullable>;
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_inspect::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_inspect::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_inspect::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_inspect::print_diagnostics<Nullable, Action>();
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_inspect_t = BasicAlgorithm<and_inspect::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the contained value without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning `void`.
     * \return A Pipeline step containing the `and_inspect` algorithm.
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
     *
     * `and_inspect` is meant for side effects only (e.g., logging), not for transformation;
     * use `transform` or `and_then` for that.
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     *
     * \code{.cpp}
     * std::optional<int> const result = gimo::apply(
     *     std::optional{42},
     *     gimo::and_inspect([](int const value) { std::cout << value << "\n"; }));
     * \endcode
     * \see gimo::and_forward
     * \see gimo::or_inspect
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_inspect(Action&& action)
    {
        using Algorithm = detail::and_inspect_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
