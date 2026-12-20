//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_VALUE_OR_ELSE_HPP
#define GIMO_ALGORITHM_VALUE_OR_ELSE_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Pipeline.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::value_or_else
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires forwardable<value_result_t<Nullable>>;
            requires std::invocable<Action>;
            requires std::same_as<
                std::remove_cvref_t<std::invoke_result_t<Action>>,
                value_t<Nullable>>;
            requires storable<std::invoke_result_t<Action>>;
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_value(Action&& /*action*/, Nullable&& opt)
        {
            return detail::forward_value<Nullable>(opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& /*opt*/)
        {
            return static_cast<value_t<Nullable>>(
                std::invoke(std::forward<Action>(action)));
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (std::is_void_v<value_result_t<Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The value_or(_else) algorithm requires a nullable with a non-void value-type.");
            }
            else
            {
                static_assert(
                    forwardable<value_result_t<Nullable>>,
                    "The value_or(_else) algorithm requires a nullable, whose value is forwardable.");

                if constexpr (!std::invocable<Action>)
                {
                    static_assert(always_false_v<Nullable>, "The value_or_else algorithm requires an action invocable without any arguments.");
                }
                else if constexpr (!std::same_as<std::remove_cvref_t<std::invoke_result_t<Action>>, value_t<Nullable>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The value_or(_else) algorithm requires an alternative of exactly the nullable's value-type.");
                }
                else
                {
                    static_assert(
                        storable<std::invoke_result_t<Action>>,
                        "The value_or(_else) algorithm requires an alternative that can be forwarded into an independent object.");
                }
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using value_or_else_t = BasicAlgorithm<
            value_or_else::traits,
            std::remove_cvref_t<Action>>;

        template <unqualified T>
        class ValueStorageFun
        {
        public:
            [[nodiscard]]
            explicit constexpr ValueStorageFun(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
                : m_value{std::move(value)}
            {
            }

            [[nodiscard]]
            constexpr T& operator()() & noexcept
            {
                return m_value;
            }

            [[nodiscard]]
            constexpr T const& operator()() const& noexcept
            {
                return m_value;
            }

            [[nodiscard]]
            constexpr T&& operator()() && noexcept
            {
                return std::move(m_value);
            }

            [[nodiscard]]
            constexpr T const&& operator()() const&& noexcept
            {
                return std::move(m_value);
            }

        private:
            T m_value;
        };

        template <typename Alternative>
        using value_or_t = value_or_else_t<
            ValueStorageFun<std::decay_t<Alternative>>>;
    }

    /**
     * \brief Creates a terminating pipeline step that returns the contained value or invokes a fallback action if the nullable is null.
     * \ingroup ALGORITHM
     * \tparam Action The fallback action type.
     * \param action A nullary operation that produces an alternative value.
     * \return A Pipeline step containing the `value_or_else` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Invokes `action` and returns its result.
     *
     * The action is invoked only if the input nullable does not contain a value; thus, the alternative is only created when it's actually needed.
     * The `action` must return exactly the nullable's value-type (or a reference to it), as the alternative is never implicitly converted.
     * \snippet ValueOrElse.cpp create alternative on demand
     *
     * \note If the alternative already exists or is cheap to create, `value_or` is more convenient.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Nullables with a `void` value-type are not supported, as there is no value to return.
     */
    template <std::invocable Action>
    [[nodiscard]]
    constexpr auto value_or_else(Action&& action)
    {
        using Algorithm = detail::value_or_else_t<Action>;

        return Pipeline{
            std::tuple<Algorithm>{std::forward<Action>(action)}};
    }

    /**
     * \brief Creates a terminating pipeline step that returns the contained value or a specified alternative if the nullable is null.
     * \ingroup ALGORITHM
     * \tparam Alternative The alternative value type.
     * \param alternative The alternative value to use if the nullable is null.
     * \return A Pipeline step containing the `value_or` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Returns the specified alternative.
     *
     * The unqualified `Alternative` must be exactly the nullable's value-type, as the alternative is never implicitly converted.
     * \note The alternative is stored in the pipeline and thus always created, even if it's never needed.
     * Use `value_or_else` to defer an expensive construction.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Nullables with a `void` value-type are not supported, as there is no value to return.
     */
    template <typename Alternative>
    [[nodiscard]]
    constexpr auto value_or(Alternative&& alternative)
    {
        using Algorithm = detail::value_or_t<Alternative>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Alternative>(alternative)}};
    }
}

#endif
