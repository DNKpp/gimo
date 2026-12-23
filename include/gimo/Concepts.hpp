//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONCEPTS_HPP
#define GIMO_CONCEPTS_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/Category.hpp"
#include "gimo/detail/Utility.hpp"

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
    concept null_for = detail::null_for<Null, Nullable>;

    /**
     * \brief Concept determining whether the value can be read from the given (possibly qualified) type.
     * \tparam T The type to check.
     * \details
     * The value is read via the `gimo::traits` specialization of the unqualified type, via the member `operator*`,
     * or via an ADL-found `value` function (in that priority). The result must be non-void.
     */
    template <typename T>
    concept readable_value = detail::readable_value<T>;

    /**
     * \brief Concept determining whether the error can be read from the given (possibly qualified) type.
     * \tparam T The type to check.
     * \details
     * The error is read via the `gimo::traits` specialization of the unqualified type, via the member `error` function,
     * or via an ADL-found `error` function (in that priority). The result must be non-void.
     */
    template <typename T>
    concept readable_error = detail::readable_error<T>;

    /**
     * \brief Concept determining whether `T` is constructible from the specified value.
     * \tparam T The type to check.
     * \tparam Arg The value type to forward.
     * \details
     * `T` must explicitly opt in, by providing a static `from_value` function in its `gimo::traits` specialization,
     * which accepts `Arg` and returns `T`.
     * Additionally, the unqualified `Arg` must be exactly the value-type of `T`, as a value is never implicitly converted.
     * If the declared value-type of `T` is `void`, `Arg` must be `void` and `from_value` must be invocable without any arguments instead.
     * \note Constructors are intentionally never considered, as they do not tell whether the result actually contains the given value.
     */
    template <typename T, typename Arg>
    concept constructible_from_value = detail::constructible_from_value<T, Arg>;

    /**
     * \brief Concept determining whether `T` is constructible from the specified error.
     * \tparam T The type to check.
     * \tparam Error The error type to forward.
     * \details
     * The `gimo::traits` specialization must provide a static `from_error` function, which accepts `Error` and returns `T`.
     * Additionally, the unqualified `Error` must be exactly the error-type of `T`, as an error is never implicitly converted.
     */
    template <typename T, typename Error>
    concept constructible_from_error = detail::constructible_from_error<T, Error>;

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
    concept observable = requires { typename detail::category_t<T>; };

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
                    && category::is_a<detail::category_t<T>, category::nullable>;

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
                    && category::is_a<detail::category_t<T>, category::fallible>;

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
                         && category::is_a<detail::category_t<T>, category::optional_like>;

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
                         && category::is_a<detail::category_t<T>, category::expected_like>;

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
                       && category::is_a<detail::category_t<T>, category::status_like>;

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
     * The rebound type must be an `observable`, which is constructible from `Value` (see `gimo::constructible_from_value`).
     */
    template <typename Source, typename Value>
    concept rebindable_value_to =
        observable<Source>
        && detail::forwardable<Value>
        && requires {
               requires observable<rebind_value_t<Source, Value>>;
               requires constructible_from_value<rebind_value_t<Source, Value>, Value>;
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
     * The rebound type must be a `fallible`, which is constructible from `Error` (see `gimo::constructible_from_error`).
     */
    template <typename Fallible, typename Error>
    concept rebindable_error_to =
        fallible<Fallible>
        && detail::forwardable<Error>
        && requires {
               requires fallible<rebind_error_t<Fallible, Error>>;
               requires constructible_from_error<rebind_error_t<Fallible, Error>, Error>;
           };
}

#endif
