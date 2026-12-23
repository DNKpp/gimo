//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_NEXT_HPP
#define GIMO_NEXT_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/detail/Core.hpp"
#include "gimo/detail/Utility.hpp"

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo
{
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
     * \note This does intentionally not require `T` to be `observable`, as it is also used to verify the promise of a category.
     */
    template <typename T, typename Arg>
    concept constructible_from_value =
        detail::unqualified<T>
        && ((std::is_void_v<Arg>
             && std::is_void_v<detail::value_t<T>>
             && requires { { traits<T>::from_value() } -> std::same_as<T>; })
            || (std::same_as<std::remove_cvref_t<Arg>, detail::value_t<T>>
                && requires(Arg&& arg) { { traits<T>::from_value(std::forward<Arg>(arg)) } -> std::same_as<T>; }));

    /**
     * \brief Concept determining whether `T` is constructible from the specified error.
     * \tparam T The type to check.
     * \tparam Error The error type to forward.
     * \details
     * The `gimo::traits` specialization must provide a static `from_error` function, which accepts `Error` and returns `T`.
     * Additionally, the unqualified `Error` must be exactly the error-type of `T`, as an error is never implicitly converted.
     * \note This does intentionally not require `T` to be `fallible`, as it is also used to verify the promise of a category.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        detail::unqualified<T>
        && std::same_as<std::remove_cvref_t<Error>, detail::error_t<T>>
        && requires(Error&& e) {
               { traits<T>::from_error(std::forward<Error>(e)) } -> std::same_as<T>;
           };

    /**
     * \brief Contains the category tags, by which a `gimo::traits` specialization declares the kind of its type.
     * \details
     * A `gimo::traits` specialization declares exactly one category via `using category = gimo::category::<tag>;`,
     * which also states the value- and error-type of the type (e.g. `gimo::category::optional_like<T>`).
     * It shall declare the most specific category, whose promise the type keeps.
     * Every tag states its promise via its `verify` function.
     * A tag may also be derived from one of these tags (e.g. to fixate its value-type), which then has to keep the same promise.
     */
    namespace category
    {
        /**
         * \brief Declares a type, which either has a value of type `Value` or is *null*.
         * \tparam Value The value-type, which must not be `void`.
         * \note The promise is verified by the `nullable` concept.
         */
        template <typename Value>
        struct nullable
            : public detail::category_base,
              public detail::base_category<nullable>
        {
            using value_type = Value;

            /**
             * \brief Verifies, whether `T` keeps the promise of this category, as used in its value-category.
             * \tparam loud Whether a broken promise shall be reported as hard error.
             * \return `true`, if the promise is kept, `false` otherwise (only possible, if not `loud`).
             */
            template <typename T, bool loud>
            [[nodiscard]]
            static consteval bool verify()
            {
                using Traits = traits<std::remove_cvref_t<T>>;

                if constexpr (std::is_void_v<Value>)
                {
                    static_assert(detail::dry_v<T, loud>, "A nullable requires a non-void value-type.");
                    return false;
                }
                else if constexpr (!requires { Traits::null; })
                {
                    static_assert(detail::dry_v<T, loud>, "A nullable requires a null in the gimo::traits.");
                    return false;
                }
                else if constexpr (!detail::null_for<decltype(Traits::null), std::remove_cvref_t<T>>)
                {
                    static_assert(detail::dry_v<T, loud>, "A nullable requires a null, which satisfies gimo::null_for.");
                    return false;
                }
                else if constexpr (!detail::value_readable_as<T, Value>)
                {
                    static_assert(detail::dry_v<T, loud>, "A nullable requires a value, which is readable as its declared value-type.");
                    return false;
                }
                else
                {
                    return true;
                }
            }
        };

        /**
         * \brief Declares a type, which either has a value of type `Value` or an error of type `Error`.
         * \tparam Value The value-type, which is `void`, if the type never carries a value.
         * \tparam Error The error-type.
         * \note The promise is verified by the `fallible` concept.
         */
        template <typename Value, typename Error>
        struct fallible
            : public detail::category_base,
              public detail::base_category<fallible>
        {
            using value_type = Value;
            using error_type = Error;

            /**
             * \brief Verifies, whether `T` keeps the promise of this category, as used in its value-category.
             * \tparam loud Whether a broken promise shall be reported as hard error.
             * \return `true`, if the promise is kept, `false` otherwise (only possible, if not `loud`).
             */
            template <typename T, bool loud>
            [[nodiscard]]
            static consteval bool verify()
            {
                if constexpr (!detail::has_value_testable<std::remove_cvref_t<T>>)
                {
                    static_assert(detail::dry_v<T, loud>, "A fallible requires a has_value, which returns a boolean-testable result.");
                    return false;
                }
                else if constexpr (!detail::error_readable_as<T, Error>)
                {
                    static_assert(detail::dry_v<T, loud>, "A fallible requires an error, which is readable as its declared error-type.");
                    return false;
                }
                else if constexpr (std::is_void_v<Value> && readable_value<T>)
                {
                    static_assert(detail::dry_v<T, loud>, "A fallible with a void value-type requires a value, which is not readable.");
                    return false;
                }
                else if constexpr (!std::is_void_v<Value> && !detail::value_readable_as<T, Value>)
                {
                    static_assert(detail::dry_v<T, loud>, "A fallible requires a value, which is readable as its declared value-type.");
                    return false;
                }
                else
                {
                    return true;
                }
            }
        };

        /**
         * \brief Declares a `nullable`, whose value is readable in every value-category and from which it can be constructed.
         * \tparam Value The value-type, which must not be `void`.
         * \note The promise is verified by the `optional_like` concept.
         */
        template <typename Value>
        struct optional_like
            : public nullable<Value>,
              public detail::base_category<optional_like>
        {
            /**
             * \brief Verifies, whether `T` keeps the promise of this category, as used in its value-category.
             * \tparam loud Whether a broken promise shall be reported as hard error.
             * \return `true`, if the promise is kept, `false` otherwise (only possible, if not `loud`).
             */
            template <typename T, bool loud>
            [[nodiscard]]
            static consteval bool verify()
            {
                using Optional = std::remove_cvref_t<T>;

                if constexpr (!nullable<Value>::template verify<T, loud>())
                {
                    static_assert(detail::dry_v<T, loud>, "An optional-like requires all requirements of a nullable.");
                    return false;
                }
                else if constexpr (!(detail::value_readable_as<Optional&, Value>
                                     && detail::value_readable_as<Optional const&, Value>
                                     && detail::value_readable_as<Optional&&, Value>
                                     && detail::value_readable_as<Optional const&&, Value>))
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An optional-like requires a value, which is readable as its declared value-type in every value-category.");
                    return false;
                }
                else if constexpr (!constructible_from_value<Optional, Value>)
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An optional-like requires a from_value in the gimo::traits, which accepts the value and returns the optional-like.");
                    return false;
                }
                else
                {
                    return true;
                }
            }
        };

        /**
         * \brief Declares a `fallible`, whose value and error are readable in every value-category and from either of which it can be constructed.
         * \tparam Value The value-type, which must not be `void`.
         * \tparam Error The error-type.
         * \note The promise is verified by the `expected_like` concept.
         */
        template <typename Value, typename Error>
        struct expected_like
            : public fallible<Value, Error>,
              public detail::base_category<expected_like>
        {
            /**
             * \brief Verifies, whether `T` keeps the promise of this category, as used in its value-category.
             * \tparam loud Whether a broken promise shall be reported as hard error.
             * \return `true`, if the promise is kept, `false` otherwise (only possible, if not `loud`).
             */
            template <typename T, bool loud>
            [[nodiscard]]
            static consteval bool verify()
            {
                using Expected = std::remove_cvref_t<T>;

                if constexpr (std::is_void_v<Value>)
                {
                    static_assert(detail::dry_v<T, loud>, "An expected-like requires a non-void value-type. Use gimo::category::status_like instead.");
                    return false;
                }
                else if constexpr (!fallible<Value, Error>::template verify<T, loud>())
                {
                    static_assert(detail::dry_v<T, loud>, "An expected-like requires all requirements of a fallible.");
                    return false;
                }
                else if constexpr (!(detail::value_readable_as<Expected&, Value>
                                     && detail::value_readable_as<Expected const&, Value>
                                     && detail::value_readable_as<Expected&&, Value>
                                     && detail::value_readable_as<Expected const&&, Value>))
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An expected-like requires a value, which is readable as its declared value-type in every value-category.");
                    return false;
                }
                else if constexpr (!(detail::error_readable_as<Expected&, Error>
                                     && detail::error_readable_as<Expected const&, Error>
                                     && detail::error_readable_as<Expected&&, Error>
                                     && detail::error_readable_as<Expected const&&, Error>))
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An expected-like requires an error, which is readable as its declared error-type in every value-category.");
                    return false;
                }
                else if constexpr (!constructible_from_value<Expected, Value>)
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An expected-like requires a from_value in the gimo::traits, which accepts the value and returns the expected-like.");
                    return false;
                }
                else if constexpr (!constructible_from_error<Expected, Error>)
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "An expected-like requires a from_error in the gimo::traits, which accepts the error and returns the expected-like.");
                    return false;
                }
                else
                {
                    return true;
                }
            }
        };

        /**
         * \brief Declares a `fallible` without a value, whose error is readable in every value-category
         * and which can be constructed from its error or from nothing (i.e. into the value state).
         * \tparam Error The error-type.
         * \note The promise is verified by the `status_like` concept.
         */
        template <typename Error>
        struct status_like
            : public fallible<void, Error>,
              public detail::base_category<status_like>
        {
            /**
             * \brief Verifies, whether `T` keeps the promise of this category, as used in its value-category.
             * \tparam loud Whether a broken promise shall be reported as hard error.
             * \return `true`, if the promise is kept, `false` otherwise (only possible, if not `loud`).
             */
            template <typename T, bool loud>
            [[nodiscard]]
            static consteval bool verify()
            {
                using Status = std::remove_cvref_t<T>;

                if constexpr (!fallible<void, Error>::template verify<T, loud>())
                {
                    static_assert(detail::dry_v<T, loud>, "A status-like requires all requirements of a fallible.");
                    return false;
                }
                else if constexpr (readable_value<Status&> || readable_value<Status const&> || readable_value<Status&&> || readable_value<Status const&&>)
                {
                    static_assert(detail::dry_v<T, loud>, "A status-like requires a value, which is readable in no value-category.");
                    return false;
                }
                else if constexpr (!(detail::error_readable_as<Status&, Error>
                                     && detail::error_readable_as<Status const&, Error>
                                     && detail::error_readable_as<Status&&, Error>
                                     && detail::error_readable_as<Status const&&, Error>))
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "A status-like requires an error, which is readable as its declared error-type in every value-category.");
                    return false;
                }
                else if constexpr (!constructible_from_value<Status, void>)
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "A status-like requires a nullary from_value in the gimo::traits, which returns the status-like.");
                    return false;
                }
                else if constexpr (!constructible_from_error<Status, Error>)
                {
                    static_assert(
                        detail::dry_v<T, loud>,
                        "A status-like requires a from_error in the gimo::traits, which accepts the error and returns the status-like.");
                    return false;
                }
                else
                {
                    return true;
                }
            }
        };

        /**
         * \brief Determines whether the category tag `Category` is an instance of the tag template `Tag` or of one of its refinements.
         * \tparam Category The category tag to check.
         * \tparam Tag The tag template (e.g. `gimo::category::nullable`).
         */
        template <typename Category, template <typename...> typename Tag>
        concept is_a = std::derived_from<Category, detail::base_category<Tag>>;
    }

    namespace detail
    {
        /**
         * \brief Determines whether `Category` is a category tag, which is able to verify `T`.
         */
        template <typename Category, typename T>
        concept verifiable_category = std::derived_from<Category, category_base>
                                   && requires {
                                          { Category::template verify<T, false>() } -> std::same_as<bool>;
                                      };

        template <typename T, bool loud>
        [[nodiscard]]
        consteval auto verify_category()
        {
            using Traits = traits<std::remove_cvref_t<T>>;
            if constexpr (!requires { typename Traits::category; })
            {
                static_assert(
                    dry_v<T, loud>,
                    "The gimo::traits specialization must declare its category (e.g. `using category = gimo::category::optional_like<T>;`).");
            }
            else if constexpr (!verifiable_category<typename Traits::category, T>)
            {
                static_assert(
                    dry_v<T, loud>,
                    "The category declared by the gimo::traits specialization does not satisfy the requirements of a category tag. "
                    "It must be (derived from) one of the tags from the gimo::category namespace.");
            }
            else if constexpr (!std::movable<std::remove_cvref_t<T>>)
            {
                static_assert(dry_v<T, loud>, "An observable requires a movable type.");
            }
            else if constexpr (!Traits::category::template verify<T, loud>())
            {
                // The broken promise has already been reported, if requested.
            }
            else
            {
                return typename Traits::category{};
            }
        }

        /**
         * \brief Yields the category declared by the `gimo::traits` specialization of `T`, after verifying its promise.
         * \details
         * If `gimo::traits` is not specialized for `T`, there is no `type` member.
         * Otherwise, a missing or unknown category, or a broken promise, is reported as hard error.
         */
        template <typename T>
        struct verified
        {
        };

        template <typename T>
            requires(!requires { typename traits<std::remove_cvref_t<T>>::is_unspecialized; })
        struct verified<T>
        {
            using type = decltype(detail::verify_category<T, true>());
        };

        /**
         * \brief The verified category of `T`, as used in its value-category.
         */
        template <typename T>
        using category_t = typename verified<T>::type;

        /**
         * \brief Determines, without any hard errors, whether `T` declares (a refinement of) `Tag` and keeps its promise,
         * as used in its value-category.
         */
        template <typename T, template <typename...> typename Tag>
        concept verified_as = category::is_a<decltype(detail::verify_category<T, false>()), Tag>;
    }

    namespace detail
    {
        /**
         * \brief Tests the value-state, depending on the declared category.
         * \details
         * Testing the state only depends on how it is determined, which the declared category decides.
         * The model guarantees that every observable can be tested as `const&`,
         * thus the category is intentionally not verified for that value-category.
         */
        template <typename T>
            requires requires { typename traits<T>::category; }
        [[nodiscard]]
        constexpr bool has_value(T const& closure)
        {
            if constexpr (category::is_a<typename traits<T>::category, category::nullable>)
            {
                return closure != traits<T>::null;
            }
            else
            {
                return detail::has_value_impl(max_has_value_tag, closure);
            }
        }
    }
}

#endif
