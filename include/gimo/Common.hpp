//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_COMMON_HPP
#define GIMO_COMMON_HPP

#pragma once

#include "gimo/Config.hpp"

#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail
{
    template <typename...>
    struct always_false
        : public std::bool_constant<false>
    {
    };

    template <typename... Args>
    inline constexpr bool always_false_v = always_false<Args...>::value;

    /**
     * \brief Intentionally undefined function, which pretends to create an object of the given type.
     * \details This is used by the algorithm diagnostics to keep the return types of the failing paths well-formed,
     * so that the actual diagnostic is not accompanied by more unrelated errors.
     * As it's never defined, any accidental use outside an ill-formed path results in a linker error.
     */
    template <typename T>
    T make_dummy();

    template <std::size_t priority>
    struct priority_tag
        /** \cond Help doxygen with recursion.*/
        : public priority_tag<priority - 1u>
    /** \endcond */
    {
    };

    template <>
    struct priority_tag<0u>
    {
    };

    template <typename T, typename U>
    struct const_ref_like
    {
        using type = std::conditional_t<
            std::is_const_v<std::remove_reference_t<T>>,
            std::remove_reference_t<U> const&&,
            std::remove_reference_t<U>&&>;
    };

    template <typename T, typename U>
    struct const_ref_like<T&, U>
    {
        using type = std::conditional_t<
            std::is_const_v<std::remove_reference_t<T>>,
            std::remove_reference_t<U> const&,
            std::remove_reference_t<U>&>;
    };

    template <typename T, typename U>
    using const_ref_like_t = const_ref_like<T, U>::type;

    template <typename T, typename U>
    [[nodiscard]]
    constexpr auto&& forward_like(U&& x) noexcept
    {
        return static_cast<const_ref_like_t<T, U>>(x);
    }

    template <typename T>
    concept unqualified = std::same_as<T, std::remove_cvref_t<T>>;

    /**
     * \brief Determines whether a reference to `T` can be formed (i.e. `T` is not `void`).
     * \details This is equivalent to the exposition-only *can-reference* concept of the standard library.
     * \see https://eel.is/c++draft/iterator.synopsis
     */
    template <typename T>
    concept referenceable = requires { typename std::type_identity<T&>; };

    /**
     * \brief Determines whether an object can be constructed and assigned from the given (possibly reference) type.
     * \details Like `std::movable` and `std::copyable`, this requires both, even if only construction is syntactically needed.
     */
    template <typename T>
    concept forwardable = referenceable<T>
                       && std::constructible_from<std::remove_cvref_t<T>, T>
                       && std::assignable_from<std::remove_cvref_t<T>&, T>;

    /**
     * \brief Invokes `Fun` with the given arguments, followed by the stored value.
     * \details The value is always forwarded with the constness and value-category of this object.
     */
    template <std::default_initializable Fun, unqualified T>
    class BoundBack
    {
    public:
        [[nodiscard]]
        explicit constexpr BoundBack(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
            : m_Value{std::move(value)}
        {
        }

        template <typename... Args>
        [[nodiscard]]
        constexpr decltype(auto) operator()(Args&&... args) &
        {
            return Fun{}(std::forward<Args>(args)..., m_Value);
        }

        template <typename... Args>
        [[nodiscard]]
        constexpr decltype(auto) operator()(Args&&... args) const&
        {
            return Fun{}(std::forward<Args>(args)..., m_Value);
        }

        template <typename... Args>
        [[nodiscard]]
        constexpr decltype(auto) operator()(Args&&... args) &&
        {
            return Fun{}(std::forward<Args>(args)..., std::move(m_Value));
        }

        template <typename... Args>
        [[nodiscard]]
        constexpr decltype(auto) operator()(Args&&... args) const&&
        {
            return Fun{}(std::forward<Args>(args)..., std::move(m_Value));
        }

    private:
        T m_Value;
    };

    template <typename B>
    concept boolean_testable =
        std::convertible_to<B, bool>
        && requires(B&& b) {
               { !std::forward<B>(b) } -> std::convertible_to<bool>;
           };

    template <typename T, typename U>
    concept weakly_equality_comparable_with =
        requires(T const& t, U const& u) {
            { t == u } -> boolean_testable;
            { t != u } -> boolean_testable;
            { u == t } -> boolean_testable;
            { u != t } -> boolean_testable;
        };
}

namespace gimo
{
    /**
     * \brief The central customization point for the library.
     * \tparam Observable The type to be adapted.
     * \details
     * To adapt a custom type for use with the monadic algorithms, you must specialize this struct.
     * Types without a specialization are not observable.
     */
    template <typename Observable>
    struct traits
    {
        using is_unspecialized = void;
    };

    /**
     * \brief Concept describing the relationship between a Nullable type and its *null* state.
     * \tparam Null The null type.
     * \tparam Nullable the nullable type.
     * \details
     * Requires that the Nullable type can be compared to the Null type defined in its traits.
     * \note This does intentionally not require the Nullable to be constructible or assignable from its Null type,
     * as not every nullable has a meaningful *empty* state (e.g. `expected_like` types always require an error).
     * That is covered by `gimo::constructible_from_null`.
     */
    template <typename Null, typename Nullable>
    concept null_for = detail::weakly_equality_comparable_with<Null, Nullable>;

    namespace detail
    {
        template <typename T>
        concept trait_readable_value = requires(T&& closure) {
            traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure));
        };

        template <trait_readable_value T>
        constexpr decltype(auto) value_impl(priority_tag<2u> const /*tag*/, T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure));
        }

        template <typename T>
        concept indirectly_readable_value = requires(T&& closure) {
            { *std::forward<T>(closure) } -> referenceable;
        };

        template <indirectly_readable_value T>
        constexpr decltype(auto) value_impl(priority_tag<1u> const /*tag*/, T&& closure)
        {
            return *std::forward<T>(closure);
        }

        template <typename T>
        concept adl_readable_value = requires(T&& closure) {
            { value(std::forward<T>(closure)) } -> referenceable;
        };

        template <adl_readable_value T>
        constexpr decltype(auto) value_impl(priority_tag<0u> const /*tag*/, T&& closure)
        {
            return value(std::forward<T>(closure));
        }

        inline constexpr priority_tag<2u> max_value_tag{};

        template <typename T>
        concept readable_value = requires(T&& closure) {
            detail::value_impl(max_value_tag, std::forward<T>(closure));
        };

        template <readable_value T>
        constexpr decltype(auto) value(T&& closure)
        {
            return detail::value_impl(max_value_tag, std::forward<T>(closure));
        }
    }

    /**
     * \brief Concept describing a type that can be used as a monad in the pipeline.
     * \tparam T The type to check.
     * \details
     * A type is `nullable` if:
     * 1. Its unqualified type satisfies `std::movable`.
     * 2. It has a valid `gimo::traits` specialization defining a `null` data member.
     * 3. It satisfies the `null_for` relationship with that `null` (i.e. it is equality-comparable with it).
     * 4. It allows value extraction via `gimo::traits::value()`, member `operator*`, or ADL `value()` (in that priority).
     *
     * The value-type may be `void`, but this must be explicitly enabled by a `gimo::traits::value()` returning `void`.
     * A member `operator*` or ADL `value()` returning `void` is never considered, as that doesn't tell whether there is no value at all,
     * or whether it's just not accessible (e.g. `std::shared_ptr<void>`).
     */
    template <typename T>
    concept nullable = requires {
        requires std::movable<std::remove_cvref_t<T>>;
        requires null_for<decltype(traits<std::remove_cvref_t<T>>::null), std::remove_cvref_t<T>>;
        requires detail::readable_value<T>;
    };

    namespace detail
    {
        template <nullable Nullable>
        using value_result_t = decltype(value(std::declval<Nullable&&>()));

        template <nullable Nullable>
        using value_t = std::remove_cvref_t<value_result_t<Nullable>>;
    }

    /**
     * \brief Concept determining whether the `Nullable` is constructible from the specified value.
     * \tparam T The type to check.
     * \tparam Arg The value type to forward.
     * \details
     * A `nullable` must explicitly opt in, by providing a static `from_value` function in its `gimo::traits` specialization,
     * which accepts `Arg` and returns `T`.
     * Additionally, the unqualified `Arg` must be exactly the value-type of `T`, as a value is never implicitly converted.
     * If the value-type is `void`, `from_value` must be invocable without any arguments instead.
     * \note Constructors are intentionally never considered, as they do not tell whether the result actually contains the given value.
     */
    template <typename T, typename Arg>
    concept constructible_from_value =
        nullable<T>
        && detail::unqualified<T>
        && std::same_as<std::remove_cvref_t<Arg>, detail::value_t<T>>
        && (requires(Arg&& arg) { { traits<T>::from_value(std::forward<Arg>(arg)) } -> std::same_as<T>; }
            || requires {
                   requires std::is_void_v<Arg>;
                   { traits<T>::from_value() } -> std::same_as<T>;
               });

    /**
     * \brief Helper alias to obtain the `Nullable` type with the rebound `Value` type.
     * \tparam Nullable The source-nullable type to adapt the new value-type.
     * \tparam Value The new value-type to rebind to. Any cv- and reference-qualifiers are removed.
     * \note As the traits are only ever asked for unqualified types, the resulting nullable never refers to an existing value.
     */
    template <nullable Nullable, typename Value>
    using rebind_value_t = typename traits<std::remove_cvref_t<Nullable>>::template rebind_value<std::remove_cvref_t<Value>>;

    /**
     * \brief Concept determining whether the `Nullable` type supports rebinding its value-type.
     * \tparam Nullable The source-nullable type to adapt the new value-type.
     * \tparam Value The (possibly reference) type, from which the new value is constructed.
     * \details
     * The rebound type must be constructible from `Value` (see `gimo::constructible_from_value`).
     */
    template <typename Nullable, typename Value>
    concept rebindable_value_to =
        nullable<Nullable>
        && detail::forwardable<Value>
        && requires {
               requires constructible_from_value<rebind_value_t<Nullable, Value>, Value>;
           };

    /**
     * \brief Helper to obtain the `null` value for a specific Nullable type.
     * \tparam Nullable The type for which to retrieve the null value.
     */
    template <nullable Nullable>
    inline constexpr auto null_v{traits<std::remove_cvref_t<Nullable>>::null};

    /**
     * \brief Concept determining whether the `Nullable` can be constructed in its null-state.
     * \tparam T The type to check.
     * \details
     * A `nullable` is considered *constructible from null*, if it's constructible from the `null` object defined in its traits.
     * This is usually the case for types with a unique empty state (like `std::optional` or pointers),
     * but not for types like `expected_like`, whose non-value state always requires an actual error.
     */
    template <typename T>
    concept constructible_from_null = nullable<T>
                                   && detail::unqualified<T>
                                   && std::constructible_from<T, decltype(traits<T>::null) const&>;

    namespace detail
    {
        template <typename Nullable>
        [[nodiscard]]
        constexpr bool has_value(Nullable const& target)
        {
            return target != null_v<Nullable>;
        }

        /**
         * \brief Constructs the specified `Nullable` with the provided value.
         * \tparam Nullable The target-nullable type.
         * \tparam Arg The value type to forward.
         * \param arg The value forwarded to `gimo::traits<Nullable>::from_value`.
         * \return A newly created `Nullable` instance in a non-null state.
         */
        template <nullable Nullable, typename Arg>
            requires constructible_from_value<Nullable, Arg&&>
        constexpr Nullable construct_from_value(Arg&& arg)
        {
            Nullable result = traits<Nullable>::from_value(std::forward<Arg>(arg));
            GIMO_ASSERT(detail::has_value(result), "Nullable constructed from a value must contain a value.", result);

            return result;
        }

        /**
         * \brief Constructs the specified `Nullable` with `void` value-type in a non-null state.
         * \tparam Nullable The target-nullable type.
         * \return A newly created `Nullable` instance in a non-null state.
         */
        template <nullable Nullable>
            requires constructible_from_value<Nullable, void>
        constexpr Nullable construct_from_value()
        {
            Nullable result = traits<Nullable>::from_value();
            GIMO_ASSERT(detail::has_value(result), "Nullable constructed from a value must contain a value.", result);

            return result;
        }

        template <nullable T>
        constexpr decltype(auto) forward_value(std::remove_reference_t<T>& nullable)
        {
            GIMO_ASSERT(detail::has_value(nullable), "Nullable must contain a value.", nullable);

            return detail::value(std::forward<T>(nullable));
        }

        /**
         * \brief The type yielded by `invoke_with_value`. It's ill-formed, if the `Action` is not invocable with the value.
         */
        template <typename Action, nullable Nullable>
        using value_invoke_result_t = typename std::conditional_t<
            std::is_void_v<value_result_t<Nullable>>,
            std::invoke_result<Action>,
            std::invoke_result<Action, value_result_t<Nullable>>>::type;

        /**
         * \brief Invokes the action with the value of the source, or without any arguments, if its value-type is `void`.
         */
        template <nullable Nullable, typename Action>
        constexpr value_invoke_result_t<Action, Nullable> invoke_with_value(
            Action&& action,
            [[maybe_unused]] std::remove_reference_t<Nullable>& source)
        {
            GIMO_ASSERT(detail::has_value(source), "Nullable must contain a value.", source);

            if constexpr (std::is_void_v<value_result_t<Nullable>>)
            {
                return std::invoke(std::forward<Action>(action));
            }
            else
            {
                return std::invoke(
                    std::forward<Action>(action),
                    detail::forward_value<Nullable>(source));
            }
        }

        template <constructible_from_null Nullable>
        [[nodiscard]]
        constexpr auto construct_empty()
        {
            return Nullable{null_v<Nullable>};
        }

        template <nullable Nullable, nullable Source>
        [[nodiscard]]
        constexpr Nullable rebind_value(std::remove_reference_t<Source>& source)
        {
            return detail::invoke_with_value<Source>(
                []<typename... Value>(Value&&... value) { return construct_from_value<Nullable>(std::forward<Value>(value)...); },
                source);
        }

        template <typename Result, typename Nullable>
        concept constructible_from_input = std::same_as<Result, std::remove_cvref_t<Nullable>>
                                        && std::constructible_from<Result, Nullable>;

        /**
         * \brief Determines whether the value-state of the `Nullable` can be propagated as `Result`.
         * \details This is the case, if `Result` is constructible from either the input itself (only considered for the same type) or its value.
         * Conversions between different nullable types are intentionally never considered, as these may alter the value-state
         * (e.g., `std::expected<bool, E>` is constructible from `std::optional<bool>`, but doesn't receive the contained value).
         */
        template <typename Result, typename Nullable>
        concept value_propagatable_from = nullable<Nullable>
                                       && nullable<Result>
                                       && unqualified<Result>
                                       && (constructible_from_input<Result, Nullable>
                                           || gimo::constructible_from_value<Result, value_result_t<Nullable>>);

        /**
         * \brief The type yielded by `propagate_value`, i.e. either a reference to the source or a newly constructed `Result`.
         */
        template <nullable Result, nullable Nullable>
            requires value_propagatable_from<Result, Nullable>
        using propagated_value_t = std::conditional_t<
            constructible_from_input<Result, Nullable>,
            Nullable&&,
            Result>;

        /**
         * \brief Propagates the value-state of the source as `Result`.
         * \return The forwarded source, if `Result` is constructible from it; a newly constructed `Result` otherwise.
         */
        template <nullable Result, nullable Nullable>
            requires value_propagatable_from<Result, Nullable>
        [[nodiscard]]
        constexpr propagated_value_t<Result, Nullable> propagate_value(std::remove_reference_t<Nullable>& source)
        {
            if constexpr (constructible_from_input<Result, Nullable>)
            {
                return std::forward<Nullable>(source);
            }
            else
            {
                return detail::rebind_value<Result, Nullable>(source);
            }
        }
    }

    namespace detail
    {
        template <typename T>
        concept trait_readable_error = requires(T&& closure) {
            { traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure)) } -> referenceable;
        };

        template <trait_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<2u> const tag, T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure));
        }

        template <typename T>
        concept member_readable_error = requires(T&& closure) {
            { std::forward<T>(closure).error() } -> referenceable;
        };

        template <member_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<1u> const tag, T&& closure)
        {
            return std::forward<T>(closure).error();
        }

        template <typename T>
        concept adl_readable_error = requires(T&& closure) {
            { error(std::forward<T>(closure)) } -> referenceable;
        };

        template <adl_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<0u> const tag, T&& closure)
        {
            return error(std::forward<T>(closure));
        }

        inline constexpr priority_tag<2u> max_error_tag{};

        template <typename T>
        concept readable_error = requires(T&& closure) {
            detail::error_impl(max_error_tag, std::forward<T>(closure));
        };

        template <readable_error T>
        constexpr decltype(auto) error(T&& closure)
        {
            return detail::error_impl(max_error_tag, std::forward<T>(closure));
        }
    }

    /**
     * \brief Concept describing a type that acts like `std::expected` (has both a value and an error channel).
     * \tparam T The type to check.
     * \details
     * An `expected_like` type must satisfy `nullable` and additionally support error extraction
     * via `gimo::traits::error()`, member `.error()`, or ADL `error()` (in that priority).
     */
    template <typename T>
    concept expected_like = nullable<T>
                         && detail::readable_error<T>;

    namespace detail
    {
        template <expected_like Expected>
        using error_result_t = decltype(error(std::declval<Expected&&>()));

        template <expected_like Expected>
        using error_t = std::remove_cvref_t<error_result_t<Expected>>;
    }

    /**
     * \brief Concept determining whether the `expected_like` type is constructible from the specified error.
     * \tparam T The type to check.
     * \tparam Error The error type to forward.
     * \details
     * The `gimo::traits` specialization must provide a static `from_error` function, which accepts `Error` and returns `T`.
     * Additionally, the unqualified `Error` must be exactly the error-type of `T`, as an error is never implicitly converted.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        expected_like<T>
        && detail::unqualified<T>
        && std::same_as<std::remove_cvref_t<Error>, detail::error_t<T>>
        && requires(Error&& e) {
               { traits<T>::from_error(std::forward<Error>(e)) } -> std::same_as<T>;
           };

    /**
     * \brief Helper alias to obtain the `Expected` type with the rebound `Error` type.
     * \tparam Expected The source-expected type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to. Any cv- and reference-qualifiers are removed.
     * \note As the traits are only ever asked for unqualified types, the resulting expected never refers to an existing error.
     */
    template <expected_like Expected, typename Error>
    using rebind_error_t = typename traits<std::remove_cvref_t<Expected>>::template rebind_error<std::remove_cvref_t<Error>>;

    /**
     * \brief Concept determining whether the `Expected` type supports rebinding its error-type.
     * \tparam Expected The source-expected type to adapt the new error-type.
     * \tparam Error The (possibly reference) type, from which the new error is constructed.
     * \details
     * The rebound type must be constructible from `Error` (see `gimo::constructible_from_error`).
     */
    template <typename Expected, typename Error>
    concept rebindable_error_to =
        expected_like<Expected>
        && detail::forwardable<Error>
        && requires {
               requires constructible_from_error<rebind_error_t<Expected, Error>, Error>;
           };

    namespace detail
    {
        template <expected_like T>
        constexpr decltype(auto) forward_error(std::remove_reference_t<T>& expected)
        {
            GIMO_ASSERT(!detail::has_value(expected), "Expected must hold an error.", expected);

            return detail::error(std::forward<T>(expected));
        }

        template <expected_like Expected, typename Error>
        constexpr Expected construct_from_error(Error&& error)
        {
            Expected result = traits<Expected>::from_error(std::forward<Error>(error));
            GIMO_ASSERT(!detail::has_value(result), "Expected constructed from an error must not contain a value.", result);

            return result;
        }

        template <expected_like Expected, expected_like Source>
        [[nodiscard]]
        constexpr Expected rebind_error(std::remove_reference_t<Source>& source)
        {
            return detail::construct_from_error<Expected>(forward_error<Source>(source));
        }
    }
}

#endif
