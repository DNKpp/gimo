//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONCEPTS_HPP
#define GIMO_CONCEPTS_HPP

#pragma once

#include "category.hpp"
#include "common.hpp"
#include "detail/core.hpp"
#include "detail/utility.hpp"

#include <concepts>
#include <type_traits>

namespace gimo
{
    /**
     * \brief Concept describing the relationship between a Nullable type and its *null* state.
     * \tparam Null The null type.
     * \tparam Nullable The nullable type.
     * \details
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
     * \brief Concept determining whether `T` can be created from the specified value, via the `from_value` of its `gimo::traits`.
     * \tparam T The type to check.
     * \tparam Arg The type to forward (`void`, if `T` is created without any value).
     * \details
     * `Arg` is not required to be the value-type of `T`; it's up to `from_value`, which arguments it accepts.
     *
     * Semantic requirements:
     * - A `T` created from an argument has a value, which is constructed from that argument.
     * - A `T` created without any value (i.e. its value-type is `void`) has a value.
     * \note Constructors of `T` are intentionally never considered, as they do not tell whether the result actually contains the given value.
     */
    template <typename T, typename Arg>
    concept constructible_from_value = detail::constructible_from_value<T, Arg>;

    /**
     * \brief Concept determining whether `T` can be created from the specified error, via the `from_error` of its `gimo::traits`.
     * \tparam T The type to check.
     * \tparam Error The type to forward.
     * \details
     * `Error` is not required to be the error-type of `T`; it's up to `from_error`, which arguments it accepts.
     *
     * Semantic requirement: A `T` created from an argument has no value, but an error, which is constructed from that argument.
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
     */
    template <typename T>
    concept fallible = observable<T>
                    && category::is_a<detail::category_t<T>, category::fallible>;

    /**
     * \brief Concept describing a `nullable`, which owns its value and can be created from it.
     * \tparam T The type to check.
     * \details
     * Semantic requirement: The optional-like owns its value, i.e. it never just refers to a value owned by someone else.
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
     */
    template <typename T>
    concept optional_like = nullable<T>
                         && category::is_a<detail::category_t<T>, category::optional_like>;

    /**
     * \brief Concept describing a `fallible`, which owns its value and error and can be created from either.
     * \tparam T The type to check.
     * \details
     * Semantic requirement: The expected-like owns its value and error, i.e. it never just refers to ones owned by someone else.
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
     */
    template <typename T>
    concept expected_like = fallible<T>
                         && category::is_a<detail::category_t<T>, category::expected_like>;

    /**
     * \brief Concept describing a `fallible` without a value, which owns its error and can be created from it.
     * \tparam T The type to check.
     * \details
     * Semantic requirement: The status-like owns its error, i.e. it never just refers to one owned by someone else.
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
     */
    template <typename T>
    concept status_like = fallible<T>
                       && category::is_a<detail::category_t<T>, category::status_like>;

    /**
     * \brief Helper alias to obtain the `Source` type with the rebound `Value` type.
     * \tparam Source The source type to adapt the new value-type.
     * \tparam Value The new value-type to rebind to. Any cv- and reference-qualifiers are removed.
     */
    template <observable Source, typename Value>
    using rebind_value_t = typename traits<std::remove_cvref_t<Source>>::template rebind_value<std::remove_cvref_t<Value>>;

    namespace detail
    {
        /**
         * \brief Determines whether `Rebound` (as yielded by `rebind_value`) has the requested value-type and can be created from it.
         */
        template <typename Rebound, typename Value>
        concept rebound_value =
            observable<Rebound>
            && std::same_as<std::remove_cvref_t<Value>, value_t<Rebound>>
            && gimo::constructible_from_value<Rebound, Value>;

        /**
         * \brief Determines whether `Rebound` (as yielded by `rebind_error`) has the requested error-type and can be created from it.
         */
        template <typename Rebound, typename Error>
        concept rebound_error =
            fallible<Rebound>
            && std::same_as<std::remove_cvref_t<Error>, error_t<Rebound>>
            && gimo::constructible_from_error<Rebound, Error>;
    }

    /**
     * \brief Concept determining whether the `Source` type supports rebinding its value-type.
     * \tparam Source The source type to adapt the new value-type.
     * \tparam Value The (possibly reference) type, from which the new value is constructed.
     * \details
     * Semantic requirement: The rebound type is the same kind of type as `Source`, just with the new value-type
     * (e.g. `std::optional<int>` is rebound to `std::optional<float>`). In particular, a fallible keeps its error-type.
     */
    template <typename Source, typename Value>
    concept rebindable_value_to =
        observable<Source>
        && detail::forwardable<Value>
        && detail::rebound_value<rebind_value_t<Source, Value>, Value>;

    /**
     * \brief Helper alias to obtain the `Fallible` type with the rebound `Error` type.
     * \tparam Fallible The source type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to. Any cv- and reference-qualifiers are removed.
     */
    template <fallible Fallible, typename Error>
    using rebind_error_t = typename traits<std::remove_cvref_t<Fallible>>::template rebind_error<std::remove_cvref_t<Error>>;

    /**
     * \brief Concept determining whether the `Fallible` type supports rebinding its error-type.
     * \tparam Fallible The source type to adapt the new error-type.
     * \tparam Error The (possibly reference) type, from which the new error is constructed.
     * \details
     * Semantic requirement: The rebound type is the same kind of type as `Fallible`, just with the new error-type
     * (e.g. `std::expected<int, E>` is rebound to `std::expected<int, F>`). In particular, it keeps its value-type.
     */
    template <typename Fallible, typename Error>
    concept rebindable_error_to =
        fallible<Fallible>
        && detail::forwardable<Error>
        && detail::rebound_error<rebind_error_t<Fallible, Error>, Error>;
}

#endif
