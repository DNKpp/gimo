//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONCEPTS_HPP
#define GIMO_CONCEPTS_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Next.hpp"

#include <concepts>
#include <type_traits>

namespace gimo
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
    concept null_for = next::detail::null_for<Null, Nullable>;

    /**
     * \brief Concept describing a type, whose state can be observed.
     * \tparam T The type to check.
     * \details
     * This is the common ground of every type, which can be processed by the library.
     * A type is observable, if its `gimo::traits` specialization declares one of the `gimo::category` tags
     * and the type keeps the promise of that category, as it is used.
     * \note The `nullable` and `fallible` concepts describe the fundamental kinds of observable types.
     */
    template <typename T>
    concept observable = requires { typename next::detail::category_t<T>; };

    /**
     * \brief Concept describing a type, which either has a value or is *null*.
     * \tparam T The type to check.
     * \details
     * Semantic requirements:
     * - The state is solely determined by comparing with its `null`.
     * - The value is only accessed, if the nullable is not equal to its `null`.
     * \note The `optional_like` concept describes nullables, which can be created from their value.
     */
    template <typename T>
    concept nullable = observable<T>
                    && next::category::is_a<next::detail::category_t<T>, next::category::nullable>;

    /**
     * \brief Concept describing a type, which either has a value or an error.
     * \tparam T The type to check.
     * \details
     * A value is optional: if the declared value-type is `void`, the value-state carries no value.
     *
     * Semantic requirements:
     * - The state is solely determined by `has_value`.
     * - The value (if any) is only accessed, if the fallible has a value.
     * - The error is only accessed, if the fallible has no value.
     * \note The `expected_like` and `status_like` concepts describe fallibles, which can be created from their value and error.
     */
    template <typename T>
    concept fallible = observable<T>
                    && next::category::is_a<next::detail::category_t<T>, next::category::fallible>;

    /**
     * \brief Concept describing a `nullable`, which owns its value and can be created from it.
     * \tparam T The type to check.
     * \details
     * Semantic requirements:
     * - The value is readable in every value-category.
     * - A newly created optional-like from a value has a value equal to it.
     */
    template <typename T>
    concept optional_like = nullable<T>
                         && next::category::is_a<next::detail::category_t<T>, next::category::optional_like>;

    /**
     * \brief Concept describing a `fallible`, which owns its value and error and can be created from either.
     * \tparam T The type to check.
     * \details
     * Semantic requirements:
     * - The value and the error are readable in every value-category.
     * - A newly created expected-like from a value (or an error) has a value (or an error) equal to it.
     */
    template <typename T>
    concept expected_like = fallible<T>
                         && next::category::is_a<next::detail::category_t<T>, next::category::expected_like>;

    /**
     * \brief Concept describing a `fallible` without a value, which owns its error and can be created from it.
     * \tparam T The type to check.
     * \details
     * Semantic requirements:
     * - The error is readable in every value-category.
     * - A newly created status-like from its error has an error equal to it.
     * - A newly created status-like from nothing has a value.
     */
    template <typename T>
    concept status_like = fallible<T>
                       && next::category::is_a<next::detail::category_t<T>, next::category::status_like>;

    /**
     * \brief Helper alias to obtain the `Source` type with the rebound `Value` type.
     * \tparam Source The source type to adapt the new value-type.
     * \tparam Value The new value-type to rebind to. Any cv- and reference-qualifiers are removed.
     * \note As the traits are only ever asked for unqualified types, the result never refers to an existing value.
     */
    template <observable Source, typename Value>
    using rebind_value_t = typename traits<std::remove_cvref_t<Source>>::template rebind_value<std::remove_cvref_t<Value>>;

    /**
     * \brief Concept determining whether the `Source` type supports rebinding its value-type.
     * \tparam Source The source type to adapt the new value-type.
     * \tparam Value The (possibly reference) type, from which the new value is constructed.
     * \details
     * The rebound type must be an `observable`, which is constructible from `Value` (see `gimo::next::constructible_from_value`).
     */
    template <typename Source, typename Value>
    concept rebindable_value_to =
        observable<Source>
        && detail::forwardable<Value>
        && requires {
               requires observable<rebind_value_t<Source, Value>>;
               requires next::constructible_from_value<rebind_value_t<Source, Value>, Value>;
           };

    /**
     * \brief Helper alias to obtain the `Fallible` type with the rebound `Error` type.
     * \tparam Fallible The source type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to. Any cv- and reference-qualifiers are removed.
     * \note As the traits are only ever asked for unqualified types, the result never refers to an existing error.
     */
    template <fallible Fallible, typename Error>
    using rebind_error_t = typename traits<std::remove_cvref_t<Fallible>>::template rebind_error<std::remove_cvref_t<Error>>;

    /**
     * \brief Concept determining whether the `Fallible` type supports rebinding its error-type.
     * \tparam Fallible The source type to adapt the new error-type.
     * \tparam Error The (possibly reference) type, from which the new error is constructed.
     * \details
     * The rebound type must be a `fallible`, which is constructible from `Error` (see `gimo::next::constructible_from_error`).
     */
    template <typename Fallible, typename Error>
    concept rebindable_error_to =
        fallible<Fallible>
        && detail::forwardable<Error>
        && requires {
               requires fallible<rebind_error_t<Fallible, Error>>;
               requires next::constructible_from_error<rebind_error_t<Fallible, Error>, Error>;
           };
}

#endif
