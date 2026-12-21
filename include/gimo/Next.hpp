//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_NEXT_HPP
#define GIMO_NEXT_HPP

#pragma once

#include "gimo/Common.hpp"

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo::next
{
    /**
     * \brief Concept describing the relationship between a Nullable type and its *null* state.
     * \tparam Null The null type.
     * \tparam Nullable the nullable type.
     * \details
     * Requires that the Nullable type is equality-comparable with, constructible from and assignable from the Null type.
     *
     * Semantic requirements:
     * - Given `Nullable n{null}`, then `n == null`.
     * - Given `n = null`, then `n == null`.
     * - For every `Nullable n`, `n == null` holds if, and only if, `n` has no value.
     */
    template <typename Null, typename Nullable>
    concept null_for = gimo::detail::weakly_equality_comparable_with<Null, Nullable>
                    && std::constructible_from<Nullable, Null const&>
                    && requires(Nullable& nullable, Null const& null) {
                           { nullable = null } -> std::same_as<Nullable&>;
                       };

    namespace detail
    {
        template <typename T>
        concept defines_null = requires { traits<T>::null; };

        template <typename T>
        concept defines_has_value = requires(T const& closure) {
            traits<T>::has_value(closure);
        };
    }

    /**
     * \brief Concept describing a type, whose state can be observed.
     * \tparam T The type to check.
     * \details
     * A type is `observable`, if its unqualified type satisfies `std::movable`
     * and its `gimo::traits` specialization defines either a `null` data member or a static `has_value` function.
     * Both are equally applicable, but mutually exclusive.
     * - A `null` must satisfy the `null_for` relationship. The state is then determined by comparing with it.
     * - A `has_value` function must accept the object as const-ref and return a boolean-testable result.
     *
     * Violations of these requirements are reported as hard errors, when the state is actually tested.
     */
    template <typename T>
    concept observable = std::movable<std::remove_cvref_t<T>>
                      && (detail::defines_null<std::remove_cvref_t<T>>
                          || detail::defines_has_value<std::remove_cvref_t<T>>);

    namespace detail
    {
        template <observable T>
        [[nodiscard]]
        constexpr bool has_value(T const& closure)
        {
            static_assert(
                !(defines_null<T> && defines_has_value<T>),
                "The traits must define either a null or a has_value function, but not both.");

            if constexpr (defines_null<T>)
            {
                static_assert(
                    null_for<std::remove_cvref_t<decltype(traits<T>::null)>, T>,
                    "The null defined by the traits must satisfy gimo::next::null_for.");

                return closure != traits<T>::null;
            }
            else
            {
                static_assert(
                    gimo::detail::boolean_testable<decltype(traits<T>::has_value(closure))>,
                    "The has_value function defined by the traits must return a boolean-testable result.");

                return traits<T>::has_value(closure);
            }
        }
    }

    /**
     * \brief Concept determining whether the value can be read from the given (possibly qualified) type.
     * \tparam T The type to check.
     * \details
     * Requires that the `gimo::traits` specialization of the unqualified type defines a static `value` function,
     * which accepts the forwarded `T` and yields a non-void result.
     */
    template <typename T>
    concept readable_value = requires(T&& closure) {
        { traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure)) } -> gimo::detail::referenceable;
    };

    /**
     * \brief Concept describing a type, which either has a value or is *null*.
     * \tparam T The type to check.
     * \details
     * A type is `nullable`, if:
     * 1. It is `observable`.
     * 2. Its `gimo::traits` specialization defines a `null` data member, which satisfies the `null_for` relationship.
     * 3. Its `gimo::traits` specialization defines a static `value` function, which yields a non-void result.
     *
     * Semantic requirements:
     * - The state of the nullable is solely determined by comparing with its `null`.
     * - The value can only be accessed, if the nullable is not equal to its `null`.
     */
    template <typename T>
    concept nullable = observable<T>
                    && detail::defines_null<std::remove_cvref_t<T>>
                    && null_for<std::remove_cvref_t<decltype(traits<std::remove_cvref_t<T>>::null)>, std::remove_cvref_t<T>>
                    && readable_value<T>;

    /**
     * \brief Concept determining whether the error can be read from the given (possibly qualified) type.
     * \tparam T The type to check.
     * \details
     * Requires that the `gimo::traits` specialization of the unqualified type defines a static `error` function,
     * which accepts the forwarded `T` and yields a non-void result.
     */
    template <typename T>
    concept readable_error = requires(T&& closure) {
        { traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure)) } -> gimo::detail::referenceable;
    };

    /**
     * \brief Concept describing a type, which either has a value or an error.
     * \tparam T The type to check.
     * \details
     * A type is `fallible`, if:
     * 1. It is `observable`, but its `gimo::traits` specialization does not define a `null` (i.e. it is never `nullable`).
     * 2. Its `gimo::traits` specialization defines a static `error` function, which yields a non-void result.
     *
     * A value is optional. If the `gimo::traits` specialization does not define a static `value` function,
     * which yields a non-void result, the value-type is considered to be `void`.
     *
     * Semantic requirements:
     * - The error can only be accessed, if the fallible has no value.
     * - The value can only be accessed, if the fallible has a value.
     */
    template <typename T>
    concept fallible = observable<T>
                    && !detail::defines_null<std::remove_cvref_t<T>>
                    && readable_error<T>;
}

#endif
