//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_INSPECT_HPP
#define GIMO_ALGORITHM_OR_INSPECT_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Config.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_inspect
{
    template <typename Expected>
    using inspected_error_t = error_result_t<std::remove_cvref_t<Expected> const&>;

    template <typename Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires std::invocable<Action>;
        requires std::is_void_v<std::invoke_result_t<Action>>;
        requires forwardable<Nullable>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires expected_like<std::remove_cvref_t<Expected> const&>;
        requires std::invocable<Action, inspected_error_t<Expected>>;
        requires std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Expected>>>;
        requires forwardable<Expected>;
    };

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (expected_like<Nullable>)
        {
            if constexpr (!expected_like<std::remove_cvref_t<Nullable> const&>)
            {
                static_assert(always_false_v<Nullable>, "The or_inspect algorithm requires an expected-like whose error is readable from a const lvalue.");
            }
            else if constexpr (!std::invocable<Action, inspected_error_t<Nullable>>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_inspect algorithm requires an action invocable with the expected's error, as read from a const lvalue.");
            }
            else
            {
                static_assert(
                    std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Nullable>>>,
                    "The or_inspect algorithm requires an action returning void. Use or_else for recovery.");
            }
        }
        else if constexpr (!std::invocable<Action>)
        {
            static_assert(always_false_v<Nullable>, "The or_inspect algorithm requires an action invocable without any arguments.");
        }
        else
        {
            static_assert(
                std::is_void_v<std::invoke_result_t<Action>>,
                "The or_inspect algorithm requires an action returning void. Use or_else for recovery.");
        }

        static_assert(forwardable<Nullable>, "The or_inspect algorithm requires a forwardable nullable.");

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Nullable, typename Action>
    constexpr void invoke(Action&& action, std::remove_cvref_t<Nullable> const& opt)
    {
        if constexpr (expected_like<Nullable>)
        {
            // Explicitly access via const lvalue, so the error can never be moved out of the input.
            std::invoke(
                std::forward<Action>(action),
                detail::forward_error<std::remove_cvref_t<Nullable> const&>(opt));
        }
        else
        {
            std::invoke(std::forward<Action>(action));
        }
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_value(Action&& /*action*/, Nullable&& opt) noexcept
    {
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& /*action*/,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            std::forward<Nullable>(opt),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_null(Action&& action, Nullable&& opt)
    {
        // msvc release builds issues `C4702: unreachable code` false-positive warnings, if an action always throws.
#if GIMO_DETAIL_HAS_EXCEPTIONS
        try
        {
            or_inspect::invoke<Nullable>(std::forward<Action>(action), opt);
            return std::forward<Nullable>(opt);
        }
        catch (...)
        {
            throw;
        }
#else
        or_inspect::invoke<Nullable>(std::forward<Action>(action), opt);
        return std::forward<Nullable>(opt);
#endif
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            or_inspect::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = or_inspect::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_inspect::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_inspect::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_inspect::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_inspect::print_diagnostics<Nullable, Action>();
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_inspect_t = BasicAlgorithm<or_inspect::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the null/error case without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action An operation returning `void`; nullary for plain nullables, unary for expected-likes.
     * \return A Pipeline step containing the `or_inspect` algorithm.
     * \details
     * - **On Value**: Propagates the input as-is (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` and then propagates the input as-is (i.e., it keeps its null-state or error).
     *
     * For `expected_like` inputs, the `action` must accept the error.
     * The error is always read from a const lvalue of the input (independent of the input's actual value-category),
     * so the input is never accessed via a mutable or rvalue path; hence, the error must be readable from a const lvalue.
     * The result of that access is passed to the `action` as-is, as the expected-like knows best, how its error shall be provided
     * without altering it (e.g., a view-type may be returned by value, as it may not be usable via const-ref).
     * E.g., for `std::expected<T, E>` the `action` receives an `E const&`, thus it may accept `E const&` or `E` by value,
     * but neither `E&` nor `E&&`.
     *
     * `or_inspect` is meant for side effects only (e.g., logging or throwing), not for recovery; use `or_else` for that.
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     *
     * \code{.cpp}
     * std::optional<int> const result = gimo::apply(
     *     std::optional<int>{},
     *     gimo::or_inspect([] { std::cerr << "No value.\n"; }));
     *
     * std::expected<int, std::string> const other = gimo::apply(
     *     std::expected<int, std::string>{std::unexpect, "An error."},
     *     gimo::or_inspect([](std::string const& error) { std::cerr << error << "\n"; }));
     * \endcode
     * \see gimo::or_else
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_inspect(Action&& action)
    {
        using Algorithm = detail::or_inspect_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
