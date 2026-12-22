//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_NEXT_HPP
#define GIMO_NEXT_HPP

#pragma once

#include "gimo/Common.hpp"

#include <concepts>
#include <functional>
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

    /**
     * \brief Contains the category tags, by which a `gimo::traits` specialization declares the kind of its type.
     * \details
     * A `gimo::traits` specialization declares exactly one category via `using category = gimo::category::<tag>;`.
     * It shall declare the most specific category, whose promise the type keeps.
     */
    namespace category
    {
        /**
         * \brief Declares a type, which either has a value or is *null*.
         * \note The promise is verified by the `nullable` concept.
         */
        struct nullable
        {
        };

        /**
         * \brief Declares a type, which either has a value or an error.
         * \note The promise is verified by the `fallible` concept.
         */
        struct fallible
        {
        };

        /**
         * \brief Declares a `nullable`, whose value is readable in every value-category and from which it can be constructed.
         * \note The promise is verified by the `optional_like` concept.
         */
        struct optional_like
            : public nullable
        {
        };

        /**
         * \brief Declares a `fallible`, whose value and error are readable in every value-category and from either of which it can be constructed.
         * \note The promise is verified by the `expected_like` concept.
         */
        struct expected_like
            : public fallible
        {
        };

        /**
         * \brief Declares a `fallible` without a value, whose error is readable in every value-category
         * and which can be constructed from its error or from nothing (i.e. into the value state).
         * \note The promise is verified by the `status_like` concept.
         */
        struct status_like
            : public fallible
        {
        };
    }

    namespace detail
    {
        template <typename T>
        concept defines_null = requires { traits<T>::null; };

        template <typename Nullable>
            requires defines_null<std::remove_cvref_t<Nullable>>
        inline constexpr auto null_v{traits<std::remove_cvref_t<Nullable>>::null};

        template <typename T>
        concept defines_has_value = requires(T const& closure) {
            traits<T>::has_value(closure);
        };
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

    namespace detail
    {
        template <typename T>
        concept testable = defines_null<T> || defines_has_value<T>;
    }

    /**
     * \brief Concept describing a type, whose state can be observed.
     * \details
     * This is the common ground of every type, which can be processed by the library.
     * Whether such a type has a value is either determined by comparing it with its `null`,
     * or by asking the `has_value` function of its traits, but never both.
     * Violations of the latter, or a `null`, which does not satisfy `null_for`, are reported as hard errors,
     * when the state is actually tested.
     *
     * Semantic requirements:
     * - The type carries some content besides its state (e.g. a value or an error).
     * \note The `nullable` and `fallible` concepts describe the observable types, which the algorithms most commonly work with.
     */
    template <typename T>
    concept observable = std::movable<std::remove_cvref_t<T>>
                      && detail::testable<std::remove_cvref_t<T>>;

    /**
     * \brief Concept describing an `observable` type, which carries a value.
     * \details This is a property of the type: the value is readable in every value-category.
     */
    template <typename T>
    concept value_carrying = observable<T>
                          && readable_value<std::remove_cvref_t<T>&>
                          && readable_value<std::remove_cvref_t<T> const&>
                          && readable_value<std::remove_cvref_t<T>&&>
                          && readable_value<std::remove_cvref_t<T> const&&>;

    /**
     * \brief Concept describing an `observable` type, which carries an error.
     * \details This is a property of the type: the error is readable in every value-category.
     */
    template <typename T>
    concept error_carrying = observable<T>
                          && readable_error<std::remove_cvref_t<T>&>
                          && readable_error<std::remove_cvref_t<T> const&>
                          && readable_error<std::remove_cvref_t<T>&&>
                          && readable_error<std::remove_cvref_t<T> const&&>;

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
                    null_for<std::remove_cvref_t<decltype(null_v<T>)>, T>,
                    "The null defined by the traits must satisfy gimo::next::null_for.");

                return closure != null_v<T>;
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
     * \brief Concept describing a type, which either has a value or is *null*.
     * \tparam T The type to check.
     * \details
     * A type is `nullable`, if:
     * 1. It is `observable`.
     * 2. Its `gimo::traits` specialization defines a `null` data member, which satisfies the `null_for` relationship.
     * 3. It carries a value, i.e. its value is readable.
     *
     * This is a property of the type and thus independent of the qualification of `T`.
     *
     * Semantic requirements:
     * - The state of the nullable is solely determined by comparing with its `null`.
     * - The value can only be accessed, if the nullable is not equal to its `null`.
     * - The value is readable in every value-category.
     */
    template <typename T>
    concept nullable = value_carrying<T>
                    && detail::defines_null<std::remove_cvref_t<T>>
                    && null_for<std::remove_cvref_t<decltype(null_v<T>)>, std::remove_cvref_t<T>>;

    /**
     * \brief Concept describing a type, which either has a value or an error.
     * \tparam T The type to check.
     * \details
     * A type is `fallible`, if:
     * 1. It is `observable` via a static `has_value` function in its `gimo::traits` specialization (i.e. it is never `nullable`).
     * 2. It carries an error, i.e. its error is readable.
     *
     * A value is optional. A `fallible`, which is not `value_carrying`, has a `void` value.
     * This is a property of the type and thus independent of the qualification of `T`.
     *
     * Semantic requirements:
     * - The error can only be accessed, if the fallible has no value.
     * - The value can only be accessed, if the fallible has a value.
     * - The error and the value (if any) are readable in every value-category.
     */
    template <typename T>
    concept fallible = error_carrying<T>
                    && detail::defines_has_value<std::remove_cvref_t<T>>;

    namespace detail
    {
        template <readable_value T>
        [[nodiscard]]
        constexpr decltype(auto) value(T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure));
        }

        template <readable_error T>
        [[nodiscard]]
        constexpr decltype(auto) error(T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure));
        }

        /**
         * \brief The type yielded by reading the value.
         */
        template <readable_value T>
        using value_result_t = decltype(detail::value(std::declval<T&&>()));

        template <readable_value T>
        using value_t = std::remove_cvref_t<value_result_t<T>>;

        template <readable_error T>
        using error_result_t = decltype(detail::error(std::declval<T&&>()));

        template <readable_error T>
        using error_t = std::remove_cvref_t<error_result_t<T>>;
    }

    namespace detail
    {
        template <typename T>
        consteval auto verify_promise(auto const tag)
        {
            static_assert(
                gimo::detail::always_false_v<T>,
                "Unknown category.");

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_promise(category::nullable const tag)
        {
            using Traits = traits<std::remove_cvref_t<T>>;

            if constexpr (!requires { Traits::null; })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::nullable requires a null in the gimo::traits.");
            }
            else if constexpr (!null_for<decltype(Traits::null), std::remove_cvref_t<T>>)
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::nullable requires a null, which satisfies gimo::null_for.");
            }
            else if constexpr (!readable_value<T>)
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::nullable requires a readable value.");
            }

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_promise(category::fallible const tag)
        {
            using Traits = traits<std::remove_cvref_t<T>>;

            if constexpr (!requires(T const& closure) { { Traits::has_value(closure) } -> gimo::detail::boolean_testable; })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::fallible requires a has_value in the gimo::traits, which returns a boolean-testable result.");
            }
            else if constexpr (!readable_error<T>)
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::fallible requires a readable error.");
            }

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_promise(category::optional_like const tag)
        {
            [[maybe_unused]] constexpr auto base = detail::verify_promise<T>(category::nullable{});

            using Optional = std::remove_cvref_t<T>;
            if constexpr (!(readable_value<Optional&>
                            && readable_value<Optional const&>
                            && readable_value<Optional&&>
                            && readable_value<Optional const&&>))
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::optional_like requires a value, which is readable in every value-category.");
            }
            else if constexpr (!requires(value_t<Optional> value) {
                                   { traits<Optional>::from_value(std::move(value)) } -> std::same_as<Optional>;
                               })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::optional_like requires a from_value in the gimo::traits, which accepts the value and returns the optional-like.");
            }

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_promise(category::expected_like const tag)
        {
            [[maybe_unused]] constexpr auto base = detail::verify_promise<T>(category::fallible{});

            using Expected = std::remove_cvref_t<T>;
            if constexpr (!(readable_value<Expected&>
                            && readable_value<Expected const&>
                            && readable_value<Expected&&>
                            && readable_value<Expected const&&>))
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::expected_like requires a value, which is readable in every value-category.");
            }
            else if constexpr (!(readable_error<Expected&>
                                 && readable_error<Expected const&>
                                 && readable_error<Expected&&>
                                 && readable_error<Expected const&&>))
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::expected_like requires an error, which is readable in every value-category.");
            }
            else if constexpr (!requires(value_t<Expected> value) {
                                   { traits<Expected>::from_value(std::move(value)) } -> std::same_as<Expected>;
                               })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::expected_like requires a from_value in the gimo::traits, which accepts the value and returns the expected-like.");
            }
            else if constexpr (!requires(error_t<Expected> value) {
                                   { traits<Expected>::from_error(std::move(value)) } -> std::same_as<Expected>;
                               })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::expected_like requires a from_error in the gimo::traits, which accepts the error and returns the expected-like.");
            }

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_promise(category::status_like const tag)
        {
            [[maybe_unused]] constexpr auto base = detail::verify_promise<T>(category::fallible{});

            using Status = std::remove_cvref_t<T>;
            if constexpr (
                readable_value<Status&>
                || readable_value<Status const&>
                || readable_value<Status&&>
                || readable_value<Status const&&>)
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::status_like requires a value, which is readable in no value-category.");
            }
            else if constexpr (!(readable_error<Status&>
                                 && readable_error<Status const&>
                                 && readable_error<Status&&>
                                 && readable_error<Status const&&>))
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::status_like requires an error, which is readable in every value-category.");
            }
            else if constexpr (!requires { { traits<Status>::from_value() } -> std::same_as<Status>; })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::status_like requires a nullary from_value in the gimo::traits, which returns the status-like.");
            }
            else if constexpr (!requires(error_t<Status> value) {
                                   { traits<Status>::from_error(std::move(value)) } -> std::same_as<Status>;
                               })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "gimo::category::status_like requires a from_error in the gimo::traits, which accepts the error and returns the status-like.");
            }

            return tag;
        }

        template <typename T>
        [[nodiscard]]
        consteval auto verify_category()
        {
            using Traits = traits<std::remove_cvref_t<T>>;
            if constexpr (!requires { typename Traits::category; })
            {
                static_assert(
                    gimo::detail::always_false_v<T>,
                    "The gimo::traits specialization must declare its category (e.g. `using category = gimo::category::optional_like;`).");
            }
            else
            {
                using Category = typename Traits::category;
                return detail::verify_promise<T>(Category{});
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
            using type = decltype(detail::verify_category<T>());
        };

        /**
         * \brief The verified category of `T`, independent of its qualification.
         */
        template <typename T>
        using category_t = typename verified<T>::type;
    }

    /**
     * \brief Concept determining whether `T` is constructible from the specified value.
     * \tparam T The type to check.
     * \tparam Arg The value type to forward.
     * \details
     * `T` must explicitly opt in, by providing a static `from_value` function in its `gimo::traits` specialization,
     * which accepts `Arg` and returns `T`.
     * Additionally, the unqualified `Arg` must be exactly the value-type of `T`, as a value is never implicitly converted.
     * If `T` does not carry a value, `Arg` must be `void` and `from_value` must be invocable without any arguments instead.
     * \note Constructors are intentionally never considered, as they do not tell whether the result actually contains the given value.
     */
    template <typename T, typename Arg>
    concept constructible_from_value =
        observable<T>
        && gimo::detail::unqualified<T>
        && ((readable_value<T>
             && std::same_as<std::remove_cvref_t<Arg>, detail::value_t<T>>
             && requires(Arg&& arg) { { traits<T>::from_value(std::forward<Arg>(arg)) } -> std::same_as<T>; })
            || (std::is_void_v<Arg>
                && !value_carrying<T>
                && requires { { traits<T>::from_value() } -> std::same_as<T>; }));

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
     * The rebound type must be constructible from `Value` (see `gimo::next::constructible_from_value`).
     */
    template <typename Source, typename Value>
    concept rebindable_value_to =
        observable<Source>
        && gimo::detail::forwardable<Value>
        && requires {
               requires constructible_from_value<rebind_value_t<Source, Value>, Value>;
           };

    /**
     * \brief Concept determining whether `T` is constructible from the specified error.
     * \tparam T The type to check.
     * \tparam Error The error type to forward.
     * \details
     * The `gimo::traits` specialization must provide a static `from_error` function, which accepts `Error` and returns `T`.
     * Additionally, the unqualified `Error` must be exactly the error-type of `T`, as an error is never implicitly converted.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        fallible<T>
        && gimo::detail::unqualified<T>
        && std::same_as<std::remove_cvref_t<Error>, detail::error_t<T>>
        && requires(Error&& e) {
               { traits<T>::from_error(std::forward<Error>(e)) } -> std::same_as<T>;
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
     * The rebound type must be constructible from `Error` (see `gimo::next::constructible_from_error`).
     */
    template <typename Fallible, typename Error>
    concept rebindable_error_to =
        fallible<Fallible>
        && gimo::detail::forwardable<Error>
        && requires {
               requires constructible_from_error<rebind_error_t<Fallible, Error>, Error>;
           };

    namespace detail
    {
        /**
         * \brief Constructs the specified `T` with the provided value.
         * \tparam T The target type.
         * \tparam Arg The value type to forward.
         * \param arg The value forwarded to `gimo::traits<T>::from_value`.
         * \return A newly created `T` instance, which has a value.
         */
        template <typename T, typename Arg>
            requires constructible_from_value<T, Arg&&>
        constexpr T construct_from_value(Arg&& arg)
        {
            T result = traits<T>::from_value(std::forward<Arg>(arg));
            GIMO_ASSERT(detail::has_value(result), "Object constructed from a value must contain a value.", result);

            return result;
        }

        /**
         * \brief Constructs the specified `T` with `void` value-type, which has a value.
         * \tparam T The target type.
         * \return A newly created `T` instance, which has a value.
         */
        template <typename T>
            requires constructible_from_value<T, void>
        constexpr T construct_from_value()
        {
            T result = traits<T>::from_value();
            GIMO_ASSERT(detail::has_value(result), "Object constructed from a value must contain a value.", result);

            return result;
        }

        template <fallible T, typename Error>
            requires constructible_from_error<T, Error&&>
        constexpr T construct_from_error(Error&& error)
        {
            T result = traits<T>::from_error(std::forward<Error>(error));
            GIMO_ASSERT(!detail::has_value(result), "Object constructed from an error must not contain a value.", result);

            return result;
        }

        template <nullable T>
        [[nodiscard]]
        constexpr T construct_empty()
        {
            T result{null_v<T>};
            GIMO_ASSERT(!detail::has_value(result), "Object constructed from null must not contain a value.", result);

            return result;
        }

        template <readable_value T>
        constexpr decltype(auto) forward_value(std::remove_reference_t<T>& source)
        {
            GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);

            return detail::value(std::forward<T>(source));
        }

        template <fallible T>
            requires readable_error<T>
        constexpr decltype(auto) forward_error(std::remove_reference_t<T>& source)
        {
            GIMO_ASSERT(!detail::has_value(source), "Object must hold an error.", source);

            return detail::error(std::forward<T>(source));
        }

        /**
         * \brief Invokes the action with the value of the source.
         */
        template <readable_value Source, std::invocable<value_result_t<Source>> Action>
        [[nodiscard]]
        constexpr std::invoke_result_t<Action, value_result_t<Source>> invoke_with_value(Action&& action, std::remove_reference_t<Source>& source)
        {
            GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);

            return std::invoke(
                std::forward<Action>(action),
                detail::forward_value<Source>(source));
        }

        /**
         * \brief Invokes the action without any arguments, as the source does not have any value.
         */
        template <fallible Source, std::invocable Action>
            requires(!value_carrying<Source>)
        [[nodiscard]]
        constexpr std::invoke_result_t<Action> invoke_with_value(Action&& action, [[maybe_unused]] std::remove_reference_t<Source>& source)
        {
            GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);

            return std::invoke(std::forward<Action>(action));
        }

        template <typename Action, typename Source>
        using value_invoke_result_t = decltype(invoke_with_value<Source>(std::declval<Action>(), std::declval<Source&>()));

        template <observable Result, readable_value Source>
            requires constructible_from_value<Result, value_result_t<Source>>
        [[nodiscard]]
        constexpr Result rebind_value(std::remove_reference_t<Source>& source)
        {
            return detail::construct_from_value<Result>(detail::forward_value<Source>(source));
        }

        template <observable Result, fallible Source>
            requires(!value_carrying<Source>)
        [[nodiscard]]
        constexpr Result rebind_value([[maybe_unused]] std::remove_reference_t<Source>& source)
        {
            GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);

            return detail::construct_from_value<Result>();
        }

        template <fallible Result, fallible Source>
        [[nodiscard]]
        constexpr Result rebind_error(std::remove_reference_t<Source>& source)
        {
            return detail::construct_from_error<Result>(detail::forward_error<Source>(source));
        }

        template <typename Result, typename Source>
        concept constructible_from_input = std::same_as<Result, std::remove_cvref_t<Source>>
                                        && std::constructible_from<Result, Source>;

        /**
         * \brief Propagates the value-state of the source by forwarding it, as `Result` is the same type.
         */
        template <observable Result, observable Source>
            requires constructible_from_input<Result, Source>
        [[nodiscard]]
        constexpr Source&& propagate_value(std::remove_reference_t<Source>& source) noexcept
        {
            return std::forward<Source>(source);
        }

        /**
         * \brief Propagates the value-state of the source, by constructing a new `Result` from its value.
         * \details Conversions between different types are intentionally never considered, as these may alter the value-state
         * (e.g., `std::expected<bool, E>` is constructible from `std::optional<bool>`, but doesn't receive the contained value).
         */
        template <observable Result, observable Source>
            requires(!constructible_from_input<Result, Source>)
                 && requires(std::remove_reference_t<Source>& source) {
                        { detail::rebind_value<Result, Source>(source) } -> std::same_as<Result>;
                    }
        [[nodiscard]]
        constexpr Result propagate_value(std::remove_reference_t<Source>& source)
        {
            return detail::rebind_value<Result, Source>(source);
        }

        /**
         * \brief Determines whether the value-state of the `Source` can be propagated as `Result`.
         */
        template <typename Result, typename Source>
        concept value_propagatable_from = requires(std::remove_reference_t<Source>& source) {
            detail::propagate_value<Result, Source>(source);
        };

        /**
         * \brief The type yielded by `propagate_value`, i.e. either a reference to the source or a newly constructed `Result`.
         */
        template <typename Result, typename Source>
        using propagated_value_t = decltype(detail::propagate_value<Result, Source>(std::declval<std::remove_reference_t<Source>&>()));

        /**
         * \brief Propagates the null-state of a `nullable` source, by constructing an empty `Result`.
         */
        template <nullable Result, nullable Source>
            requires gimo::detail::unqualified<Result>
        [[nodiscard]]
        constexpr Result propagate_null([[maybe_unused]] std::remove_reference_t<Source>& source)
        {
            GIMO_ASSERT(!detail::has_value(source), "Object must not contain a value.", source);

            return detail::construct_empty<Result>();
        }

        /**
         * \brief Propagates the null-state of a `fallible` source, by constructing a `Result` from its error.
         */
        template <fallible Result, fallible Source>
            requires readable_error<Source>
                  && constructible_from_error<Result, error_result_t<Source>>
        [[nodiscard]]
        constexpr Result propagate_null(std::remove_reference_t<Source>& source)
        {
            return detail::rebind_error<Result, Source>(source);
        }

        /**
         * \brief Determines whether the null-state of the `Source` can be propagated as `Result`.
         */
        template <typename Result, typename Source>
        concept null_propagatable_from = requires(std::remove_reference_t<Source>& source) {
            { detail::propagate_null<Result, Source>(source) } -> std::same_as<Result>;
        };
    }
}

#endif
