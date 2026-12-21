//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_HPP
#define GIMO_HPP


/*** Start of inlined file: Version.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_VERSION_HPP
#define GIMO_VERSION_HPP

#pragma once

namespace gimo
{
    inline constexpr int version_major{0};
    inline constexpr int version_minor{5};
    inline constexpr int version_patch{0};
}

#endif

/*** End of inlined file: Version.hpp ***/


/*** Start of inlined file: Config.hpp ***/
//           Copyright Dominic (DNKpp) Koepke 2025-2026
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONFIG_HPP
#define GIMO_CONFIG_HPP

#ifndef GIMO_ASSERT
    #include <cassert>
    #define GIMO_ASSERT(condition, msg, ...) assert((condition) && msg)
#endif

// msvc reports `C4702: unreachable code`, when an inlined user-action always throws (e.g., in `or_tap`).
// As that's a valid use-case, the warning is disabled around the affected code.
#if defined(_MSC_VER) && !defined(__clang__)
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN \
        __pragma(warning(push))                         \
        __pragma(warning(disable : 4702))
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END __pragma(warning(pop))
#else
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END
#endif

#endif

/*** End of inlined file: Config.hpp ***/


/*** Start of inlined file: Common.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_COMMON_HPP
#define GIMO_COMMON_HPP

#pragma once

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
     * \tparam Nullable The type to be adapted.
     * \details
     * To adapt a custom type for use with the monadic algorithms, you must specialize this struct.
     */
    template <typename Nullable>
    struct traits;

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

/*** End of inlined file: Common.hpp ***/


/*** Start of inlined file: Pipeline.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_PIPELINE_HPP
#define GIMO_PIPELINE_HPP

#pragma once


/*** Start of inlined file: BasicAlgorithm.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_COMMON_HPP
#define GIMO_ALGORITHM_COMMON_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo
{
    /**
     * \brief Monadic algorithms.
     * \defgroup ALGORITHM algorithm
     */

    /**
     * \brief Describes what is known about the state of a nullable, after it has been processed by an algorithm.
     * \ingroup ALGORITHM
     */
    enum class state
    {
        unknown = 0, //!< The next step has to check the state.
        value,       //!< The nullable is guaranteed to hold a value.
        null         //!< The nullable is guaranteed to be null (or to hold an error).
    };

    namespace detail
    {
        template <auto declared>
        consteval state validate_state()
        {
            static_assert(
                std::same_as<state, std::remove_cvref_t<decltype(declared)>>,
                "The declared state of an algorithm must be of type `gimo::state`.");

            if constexpr (std::same_as<state, std::remove_cvref_t<decltype(declared)>>)
            {
                static_assert(
                    declared == state::unknown || declared == state::value || declared == state::null,
                    "The declared state of an algorithm must be one of the `gimo::state` enumerators.");

                return declared;
            }
            else
            {
                return state::unknown;
            }
        }

        template <typename Traits>
        inline constexpr state state_after_value_v = state::unknown;

        template <typename Traits>
            requires requires { Traits::state_after_value; }
        inline constexpr state state_after_value_v<Traits> = detail::validate_state<Traits::state_after_value>();

        template <typename Traits>
        inline constexpr state state_after_null_v = state::unknown;

        template <typename Traits>
            requires requires { Traits::state_after_null; }
        inline constexpr state state_after_null_v<Traits> = detail::validate_state<Traits::state_after_null>();

        template <typename Traits>
        inline constexpr bool is_terminal_v = false;

        template <typename Traits>
            requires requires { Traits::is_terminal; }
        inline constexpr bool is_terminal_v<Traits> = Traits::is_terminal;

        /**
         * \brief The type, which is received by the next step, when both paths yield the given types.
         * \details As this is always a reference, no path has to create a new object just to please the other one.
         * E.g., if one path yields the lvalue input itself and the other one a new object, the next step receives a const-ref.
         */
        template <typename ValuePath, typename NullPath>
            requires std::same_as<std::remove_cvref_t<ValuePath>, std::remove_cvref_t<NullPath>>
        using common_output_t = std::common_reference_t<ValuePath&&, NullPath&&>;

        template <typename Traits, typename Nullable, typename Action>
        using value_path_t = decltype(Traits::on_value(std::declval<Action>(), std::declval<Nullable>()));

        template <typename Traits, typename Nullable, typename Action>
        using null_path_t = decltype(Traits::on_null(std::declval<Action>(), std::declval<Nullable>()));

        template <typename Traits, typename Nullable, typename Action>
        concept yields_same_type = std::same_as<
            std::remove_cvref_t<value_path_t<Traits, Nullable, Action>>,
            std::remove_cvref_t<null_path_t<Traits, Nullable, Action>>>;

        /**
         * \brief The type, which is received by the step after the given algorithm.
         */
        template <typename Traits, typename Nullable, typename Action>
            requires yields_same_type<Traits, Nullable, Action>
        using output_t = common_output_t<
            value_path_t<Traits, Nullable, Action>,
            null_path_t<Traits, Nullable, Action>>;

        /**
         * \brief Determines whether the given type can be the result of a pipeline, which is always returned by value.
         */
        template <typename T>
        concept returnable = std::is_void_v<T> || forwardable<T>;

        template <typename Traits, typename Nullable, typename Action>
        concept yields_returnable = returnable<value_path_t<Traits, Nullable, Action>>
                                 && returnable<null_path_t<Traits, Nullable, Action>>;

        // The following helpers continue with code, which is unreachable if the action always throws.
        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <state current, typename Nullable, typename Next, typename... Steps>
        [[nodiscard]]
        constexpr auto invoke_next(Nullable&& opt, Next&& next, Steps&&... steps)
        {
            if constexpr (current == state::value)
            {
                return std::forward<Next>(next).on_value(std::forward<Nullable>(opt), std::forward<Steps>(steps)...);
            }
            else if constexpr (current == state::null)
            {
                return std::forward<Next>(next).on_null(std::forward<Nullable>(opt), std::forward<Steps>(steps)...);
            }
            else
            {
                return std::invoke(std::forward<Next>(next), std::forward<Nullable>(opt), std::forward<Steps>(steps)...);
            }
        }

        template <state path, typename Traits, typename Action, typename Nullable, typename... Steps>
        constexpr auto execute_path(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            constexpr bool hasNext = 0u < sizeof...(Steps);

            if constexpr (hasNext && is_terminal_v<Traits>)
            {
                static_assert(always_false_v<Traits>, "A terminal algorithm must be the last step of a pipeline.");

                return make_dummy<std::remove_cvref_t<Nullable>>();
            }
            else if constexpr (!Traits::template is_applicable_on<Nullable, Action>)
            {
                Traits::template print_diagnostics<Nullable, Action>();

                return make_dummy<std::remove_cvref_t<Nullable>>();
            }
            else if constexpr (!yields_same_type<Traits, Nullable, Action>)
            {
                static_assert(always_false_v<Traits>, "Both paths of an algorithm must yield the same type (except for its value-category).");

                return make_dummy<std::remove_cvref_t<Nullable>>();
            }
            else if constexpr (!hasNext && !yields_returnable<Traits, Nullable, Action>)
            {
                static_assert(
                    always_false_v<Traits>,
                    "The last step of a pipeline must yield a forwardable result, as the pipeline returns it by value.");

                return make_dummy<std::remove_cvref_t<Nullable>>();
            }
            else if constexpr (hasNext)
            {
                using Output = output_t<Traits, Nullable, Action>;

                if constexpr (path == state::value)
                {
                    return detail::invoke_next<state_after_value_v<Traits>>(
                        static_cast<Output>(Traits::on_value(std::forward<Action>(action), std::forward<Nullable>(opt))),
                        std::forward<Steps>(steps)...);
                }
                else
                {
                    static_assert(path == state::null, "The path must be known.");

                    return detail::invoke_next<state_after_null_v<Traits>>(
                        static_cast<Output>(Traits::on_null(std::forward<Action>(action), std::forward<Nullable>(opt))),
                        std::forward<Steps>(steps)...);
                }
            }
            else if constexpr (path == state::value)
            {
                return Traits::on_value(std::forward<Action>(action), std::forward<Nullable>(opt));
            }
            else
            {
                static_assert(path == state::null, "The path must be known.");

                return Traits::on_null(std::forward<Action>(action), std::forward<Nullable>(opt));
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

        template <typename Traits, typename Action, typename Nullable, typename... Steps>
        constexpr auto test_and_execute(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            if (detail::has_value(opt))
            {
                return detail::execute_path<state::value, Traits>(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }

            return detail::execute_path<state::null, Traits>(
                std::forward<Action>(action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename Traits, typename Action>
        concept applicable_to_impl = Traits::template is_applicable_on<Nullable, Action>;
    }

    /**
     * \brief Evaluates whether a `Nullable` type is compatible with the specific `Algorithm`.
     * \ingroup ALGORITHM
     * \tparam Nullable The nullable type.
     * \tparam Algorithm The monadic operation to be performed.
     */
    template <typename Nullable, typename Algorithm>
    concept applicable_to = requires {
        requires detail::applicable_to_impl<
            Nullable,
            typename std::remove_cvref_t<Algorithm>::traits_type,
            detail::const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>;
    };

    namespace detail
    {
        /**
         * \brief The type, which is received by the step after the specific `Algorithm`.
         */
        template <typename Nullable, typename Algorithm>
        using step_output_t = output_t<
            typename std::remove_cvref_t<Algorithm>::traits_type,
            Nullable,
            const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>;

        /**
         * \brief Determines whether the specific `Algorithm` can process the `Nullable` and may be followed by another step.
         */
        template <typename Nullable, typename Algorithm>
        concept applicable_as_intermediate_step = applicable_to<Nullable, Algorithm>
                                               && !is_terminal_v<typename std::remove_cvref_t<Algorithm>::traits_type>
                                               && requires { typename step_output_t<Nullable, Algorithm>; };

        /**
         * \brief Determines whether the specific `Algorithm` can process the `Nullable` as the last step of a pipeline.
         */
        template <typename Nullable, typename Algorithm>
        concept applicable_as_final_step = applicable_to<Nullable, Algorithm>
                                        && yields_same_type<
                                               typename std::remove_cvref_t<Algorithm>::traits_type,
                                               Nullable,
                                               const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>
                                        && yields_returnable<
                                               typename std::remove_cvref_t<Algorithm>::traits_type,
                                               Nullable,
                                               const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>;
    }

    /**
     * \brief The basic building block for every monadic operation.
     * \ingroup ALGORITHM
     * \tparam Traits The policy struct defining certain behavior.
     * \tparam Action The user-provided callable (e.g., lambda, function pointer).
     * \details
     * This class wraps a user-provided callable (`Action`) and associates it with specific behavior traits
     * that dictate how the action is applied to a Nullable input.
     *
     * The `Traits` only describe a single step; invoking the next one is up to this class. They must provide:
     * - `is_applicable_on<Nullable, Action>`: whether the algorithm can process the input.
     * - `on_value(action, nullable)` and `on_null(action, nullable)`: the actual behavior for each state.
     * - `print_diagnostics<Nullable, Action>()`: explains why the algorithm is not applicable.
     *
     * Both paths must yield the same type, but one may yield a reference to its input, while the other one yields a new object.
     * It's up to this class to keep that object alive and to determine the common type, which is received by the next step.
     * \attention The return-types of `on_value` and `on_null` should be explicitly specified (i.e. no placeholders like `auto`).
     * Otherwise, their bodies must be instantiated, just to determine whether the next step is applicable.
     * \details
     *
     * Additionally, they may declare:
     * - `state_after_value` and `state_after_null`: the `gimo::state` of the result of the respective path.
     * The next step only checks the state, if it's `unknown` (the default).
     * - `is_terminal`: `true`, if the algorithm must be the last step of a pipeline (`false` by default).
     *
     * As the result of a pipeline is returned by value, the last step must yield a forwardable type (or `void`).
     * This is checked here, so that algorithms, which just pass on their input, don't have to require that.
     */
    template <detail::unqualified Traits, detail::unqualified Action>
    class BasicAlgorithm
    {
    public:
        using traits_type = Traits;
        using action_type = Action;

        template <typename... Args>
            requires std::constructible_from<Action, Args&&...>
        [[nodiscard]] //
        explicit constexpr BasicAlgorithm(Args&&... args) noexcept(std::is_nothrow_constructible_v<Action, Args&&...>)
            : m_Action{std::forward<Args>(args)...}
        {
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt, Steps&&... steps) &
        {
            return detail::test_and_execute<Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt, Steps&&... steps) const&
        {
            return detail::test_and_execute<Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt, Steps&&... steps) &&
        {
            return detail::test_and_execute<Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt, Steps&&... steps) const&&
        {
            return detail::test_and_execute<Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) &
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) &
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

    private:
        [[no_unique_address]] Action m_Action;
    };
}

#endif

/*** End of inlined file: BasicAlgorithm.hpp ***/

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo
{
    template <typename... Steps>
    class Pipeline;

    namespace detail
    {
        template <typename T>
        struct is_pipeline
            : public std::false_type
        {
        };

        template <typename... Steps>
        struct is_pipeline<Pipeline<Steps...>>
            : public std::true_type
        {
        };
    }

    /**
     * \brief Checks whether the given type is a specialization of `gimo::Pipeline`.
     * \tparam T The type to check.
     */
    template <typename T>
    concept pipeline = detail::is_pipeline<std::remove_cvref_t<T>>::value;

    namespace detail
    {
        template <typename Nullable, typename ConstRefSource, typename... Steps>
        struct is_processable_by_impl
            : public std::bool_constant<0u == sizeof...(Steps)>
        {
        };

        template <typename Nullable, typename ConstRefSource, typename Last>
            requires applicable_as_final_step<Nullable, const_ref_like_t<ConstRefSource, Last>>
        struct is_processable_by_impl<Nullable, ConstRefSource, Last>
            : public std::true_type
        {
        };

        template <typename Nullable, typename ConstRefSource, typename First, typename Next, typename... Rest>
            requires applicable_as_intermediate_step<Nullable, const_ref_like_t<ConstRefSource, First>>
        struct is_processable_by_impl<Nullable, ConstRefSource, First, Next, Rest...>
            : public is_processable_by_impl<
                  step_output_t<Nullable, const_ref_like_t<ConstRefSource, First>>,
                  ConstRefSource,
                  Next,
                  Rest...>
        {
        };

        template <typename Nullable, typename Pipeline, typename StepList = std::remove_cvref_t<Pipeline>>
        struct is_processable_by;

        template <typename Nullable, typename ConstRefSource, typename... Steps>
        struct is_processable_by<Nullable, ConstRefSource, Pipeline<Steps...>>
            : public is_processable_by_impl<Nullable, ConstRefSource, Steps...>
        {
        };
    }

    /**
     * \brief Evaluates whether a `Nullable` type can be processed by the entire pipeline.
     * \tparam Nullable The nullable type.
     * \tparam Pipeline A `Pipeline` specialization.
     */
    template <typename Nullable, typename Pipeline>
    concept processable_by = nullable<Nullable>
                          && pipeline<Pipeline>
                          && detail::is_processable_by<Nullable, Pipeline>::value;

    namespace detail
    {
        struct apply_fn;
    }

    /**
     * \brief A composite object representing a sequence of monadic operations.
     * \tparam Steps The sequence of algorithm types contained in this pipeline.
     * \details
     * Pipelines are created by chaining algorithms (like `and_map` or `and_then`) and are executed by `gimo::apply`.
     *
     * A pipeline is also an invocable object, which accepts exactly those nullables it can process (see `gimo::processable_by`).
     * Thus, it can be used like any other function object (e.g. as an action of another pipeline).
     * \note Prefer `gimo::apply` for the direct execution, as it explains why an input can not be processed.
     * \details
     *
     * The result of a pipeline is always returned by value, but all steps in between just pass on references.
     * Thus, an input is never copied or moved, unless an algorithm or one of the actions actually requires that.
     * A step may either pass on its input or a new object, depending on the state. In that case, the next step receives
     * - an rvalue-ref, if the input is an rvalue,
     * - a const lvalue-ref, if the input is an lvalue.
     */
    template <typename... Steps>
    class Pipeline
    {
        template <typename... Others>
        friend class Pipeline;

        friend struct detail::apply_fn;

    public:
        /**
         * \brief Constructs a pipeline from a tuple of steps.
         * \param steps The tuple containing the algorithm instances.
         */
        [[nodiscard]]
        explicit constexpr Pipeline(std::tuple<Steps...> steps)
            : m_Steps{std::move(steps)}
        {
        }

        /**
         * \brief Executes the pipeline with the given input.
         * \tparam Nullable The input type.
         * \param opt The input value to process.
         * \return The result of the pipeline execution.
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) &
        {
            return execute(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()(Nullable &&) &
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline const&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) const&
        {
            return execute(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()(Nullable &&) &
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline&&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) &&
        {
            return execute(std::move(*this), std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()(Nullable &&) &
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline const&&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) const&&
        {
            return execute(std::move(*this), std::forward<Nullable>(opt));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) const&
        {
            return append(*this, std::move(suffix.m_Steps));
        }

        /**
         * \copydoc append
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) &&
        {
            return append(std::move(*this), std::move(suffix.m_Steps));
        }

        /**
         * \brief Appends the right-hand-side pipeline to the end of the left-hand-side pipeline.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline const& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return prefix.append(std::move(suffix));
        }

        /**
         * \copydoc operator|
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline&& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return std::move(prefix).append(std::move(suffix));
        }

    private:
        std::tuple<Steps...> m_Steps{};

        // Does intentionally not require `processable_by`, so that the diagnostics become visible.
        template <typename Self, typename Nullable>
        [[nodiscard]]
        static constexpr auto execute(Self&& self, Nullable&& opt)
        {
            return std::apply(
                [&]<typename First, typename... Others>(First&& first, Others&&... steps) {
                    return std::invoke(
                        std::forward<First>(first),
                        std::forward<Nullable>(opt),
                        std::forward<Others>(steps)...);
                },
                std::forward<Self>(self).m_Steps);
        }

        template <typename Self, typename... SuffixSteps>
        [[nodiscard]]
        static constexpr auto append(Self&& self, std::tuple<SuffixSteps...>&& suffixSteps)
        {
            using Appended = Pipeline<Steps..., SuffixSteps...>;

            return Appended{
                std::tuple_cat(std::forward<Self>(self).m_Steps, std::move(suffixSteps))};
        }
    };

    namespace detail
    {
        struct apply_fn
        {
            template <nullable Nullable, pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt, Pipeline&& steps) const
            {
                return std::remove_cvref_t<Pipeline>::execute(std::forward<Pipeline>(steps), std::forward<Nullable>(opt));
            }

            template <pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Pipeline&& steps) const
            {
                return BoundBack<apply_fn, std::remove_cvref_t<Pipeline>>{std::forward<Pipeline>(steps)};
            }
        };
    }

    /**
     * \brief Function object, which applies a nullable input on a pipeline.
     * \relates Pipeline
     * \details
     * It supports the following forms:
     * - `gimo::apply(input, pipeline)`: Executes the pipeline with the given input and returns its result.
     * - `gimo::apply(pipeline)`: Returns a function object, which stores the pipeline and executes it for each input it's invoked with.
     *
     * If any step is not applicable on the input, the compilation fails with a message explaining the reason.
     * This is the major difference to directly invoking the pipeline, which is just not invocable with such inputs.
     * Hence, `gimo::apply(pipeline)` is a good choice for passing a pipeline to another function (e.g. `std::ranges::transform`),
     * while the plain pipeline should be used, if that function has to determine, whether it's invocable.
     */
    inline constexpr detail::apply_fn apply{};

    /**
     * \brief Applies a nullable input on a pipeline.
     * \relates Pipeline
     * \tparam Nullable The input type.
     * \tparam Pipeline The pipeline type.
     * \param opt The input value to process.
     * \param steps The pipeline to execute.
     * \return The result of the pipeline execution.
     * \details
     * This is equivalent to `gimo::apply(opt, steps)`. In particular, the input is not assigned to, despite the look of the operator.
     *
     * As `operator>>=` has a lower precedence than `operator|`, the whole pipeline is composed before it's executed:
     * \snippet Pipeline.cpp execution operator
     *
     * \note It also has a lower precedence than most other operators; thus, parentheses are required when the result is directly used
     * as an operand (e.g. `(input >>= pipeline) == 42`).
     */
    template <nullable Nullable, pipeline Pipeline>
    [[nodiscard]]
    constexpr auto operator>>=(Nullable&& opt, Pipeline&& steps)
    {
        return apply(std::forward<Nullable>(opt), std::forward<Pipeline>(steps));
    }
}

#endif

/*** End of inlined file: Pipeline.hpp ***/


/*** Start of inlined file: AndForward.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_FORWARD_HPP
#define GIMO_ALGORITHM_AND_FORWARD_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_forward
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires std::invocable<Action, value_result_t<Nullable>>;
        };

        template <typename Action, nullable Nullable>
        static constexpr void on_value(Action&& action, Nullable&& opt)
        {
            std::invoke(
                std::forward<Action>(action),
                detail::forward_value<Nullable>(opt));
        }

        template <typename Action, nullable Nullable>
        static constexpr void on_null(Action&& /*action*/, Nullable&& /*opt*/)
        {
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (std::is_void_v<value_result_t<Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The and_forward algorithm requires a nullable with a non-void value-type.");
            }
            else if constexpr (!std::invocable<Action, value_result_t<Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The and_forward algorithm requires an action invocable with the nullable's value.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_forward_t = BasicAlgorithm<
            and_forward::traits,
            std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a terminating pipeline step that forwards the contained value to the specified action.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_forward` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     *      Any returned value by `action` will be discarded, thus `action` may return `void`.
     * - **On Null**: Silently terminates the pipeline.
     *
     * As there is nothing to forward, nullables with a `void` value-type are not supported.
     * \note To just react to the value-state, use `and_tap`.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_forward(Action&& action)
    {
        using Algorithm = detail::and_forward_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: AndForward.hpp ***/


/*** Start of inlined file: AndMap.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_HPP
#define GIMO_ALGORITHM_AND_MAP_HPP

#pragma once

#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_map
{
    template <typename Nullable, typename Action>
    using result_t = rebind_value_t<
        Nullable,
        value_invoke_result_t<Action, Nullable>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires rebindable_value_to<Nullable, value_invoke_result_t<Action, Nullable>>;
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires rebindable_value_to<Expected, value_invoke_result_t<Action, Expected>>;
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_map::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
        {
            return construct_from_value<result_t<Nullable, Action>>(
                detail::invoke_with_value<Nullable>(std::forward<Action>(action), opt));
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
        {
            return detail::construct_empty<result_t<Nullable, Action>>();
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
        {
            return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!requires { typename value_invoke_result_t<Action, Nullable>; })
            {
                static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action invocable with the nullable's value.");
            }
            else if constexpr (std::is_void_v<value_invoke_result_t<Action, Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action returning a value. Use and_tap for side effects.");
            }
            else if constexpr (!forwardable<value_invoke_result_t<Action, Nullable>>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The and_map algorithm requires an action whose result can be forwarded into an independent object.");
            }
            else if constexpr (!rebindable_value_to<Nullable, value_invoke_result_t<Action, Nullable>>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The and_map algorithm requires a nullable whose value-type can be rebound. Use and_then to choose the resulting nullable explicitly.");
            }
            else if constexpr (expected_like<Nullable>)
            {
                static_assert(
                    constructible_from_error<result_t<Nullable, Action>, error_result_t<Nullable>>,
                    "The and_map algorithm requires an expected-like whose rebound type is constructible from the input's error.");
            }
            else
            {
                static_assert(
                    constructible_from_null<result_t<Nullable, Action>>,
                    "The and_map algorithm requires a nullable whose rebound type is constructible from null.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_map_t = BasicAlgorithm<and_map::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the underlying value.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_map` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     * The result of this invocation is wrapped into a new instance of the nullable container.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`,
     * while the return-type without any cv- and reference-qualifiers will become the value-type of the resulting nullable.
     * The result always owns its value: a returned reference is just forwarded into the new value.
     * \snippet AndMap.cpp map value
     *
     * Multiple steps can be chained; the null-check is then performed only once.
     * \snippet AndMap.cpp chain maps
     * \see https://en.wikipedia.org/wiki/Map_(higher-order_function)
     *
     * \note This algorithm is known as `transform` in the C++ standard library (e.g., `std::optional::transform`).
     * In contrast to `std::optional::transform` since C++26, a returned reference never leads to a nullable, which just refers to a value.
     * If that is desired, use `and_then` and let the `action` choose the resulting nullable explicitly.
     * \note The `nullable` type must support value-type rebinding (see `gimo::traits::rebind_value`).
     * Additionally, to propagate the null-state, the rebound type must be constructible from null (see `gimo::constructible_from_null`).
     * For `expected_like` inputs, the rebound type must instead be constructible from the input's error (see `gimo::constructible_from_error`).
     *
     * Pointer-like types (e.g., raw-pointers, `std::unique_ptr` and `std::shared_ptr`) do intentionally not support this,
     * as storing the transformed value would require a hidden allocation.
     * Use `and_then` for such inputs and let the `action` choose the resulting nullable explicitly (e.g., `std::optional`).
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_map(Action&& action)
    {
        using Algorithm = detail::and_map_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: AndMap.hpp ***/


/*** Start of inlined file: AndTap.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_TAP_HPP
#define GIMO_ALGORITHM_AND_TAP_HPP

#pragma once

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_tap
{
    template <typename Nullable, typename Action>
    using result_t = value_invoke_result_t<Action, std::remove_cvref_t<Nullable> const&>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires nullable<std::remove_cvref_t<Nullable> const&>;
            requires std::is_void_v<result_t<Nullable, Action>>;
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr Nullable&& on_value(Action&& action, Nullable&& opt)
        {
            detail::invoke_with_value<std::remove_cvref_t<Nullable> const&>(std::forward<Action>(action), opt);
            return std::forward<Nullable>(opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr Nullable&& on_null(Action&& /*action*/, Nullable&& opt) noexcept
        {
            return std::forward<Nullable>(opt);
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!nullable<std::remove_cvref_t<Nullable> const&>)
            {
                static_assert(always_false_v<Nullable>, "The and_tap algorithm requires a nullable whose value is readable from a const lvalue.");
            }
            else if constexpr (!requires { typename result_t<Nullable, Action>; })
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The and_tap algorithm requires an action invocable with the nullable's value, as read from a const lvalue.");
            }
            else
            {
                static_assert(
                    std::is_void_v<result_t<Nullable, Action>>,
                    "The and_tap algorithm requires an action returning void. Use and_map or and_then for transformation.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using and_tap_t = BasicAlgorithm<and_tap::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the contained value without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning `void`.
     * \return A Pipeline step containing the `and_tap` algorithm.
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
     * If the value-type is `void`, the `action` is invoked without any arguments.
     *
     * `and_tap` is meant for side effects only (e.g., logging).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For transformation, use `and_map` or `and_then` instead. To consume the value, use `and_forward`.
     * To observe the null/error case, use `or_tap`.
     * \details
     * \snippet AndTap.cpp observe value
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_tap(Action&& action)
    {
        using Algorithm = detail::and_tap_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: AndTap.hpp ***/


/*** Start of inlined file: AndThen.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_THEN_HPP
#define GIMO_ALGORITHM_AND_THEN_HPP

#pragma once

#include <concepts>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_then
{
    template <typename Nullable, typename Action>
    using result_t = std::remove_cvref_t<value_invoke_result_t<Action, Nullable>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires forwardable<value_invoke_result_t<Action, Nullable>>;
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires forwardable<value_invoke_result_t<Action, Expected>>;
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    struct traits
    {
        static constexpr state state_after_value = state::unknown;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_then::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
        {
            return detail::invoke_with_value<Nullable>(std::forward<Action>(action), opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
        {
            return detail::construct_empty<result_t<Nullable, Action>>();
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
        {
            return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!requires { typename result_t<Nullable, Action>; })
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action invocable with the nullable's value.");
            }
            else
            {
                using Result = result_t<Nullable, Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable. Use and_tap for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<value_invoke_result_t<Action, Nullable>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The and_then algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (expected_like<Nullable> && !expected_like<Result>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The and_then algorithm requires an action returning an expected-like type, when applied on an expected-like type.");
                }
                else if constexpr (expected_like<Nullable>)
                {
                    if constexpr (!std::same_as<error_t<Result>, error_t<Nullable>>)
                    {
                        static_assert(
                            always_false_v<Nullable>,
                            "The and_then algorithm requires an action returning an expected-like type with the same error-type. Use or_map_error to change it.");
                    }
                    else
                    {
                        static_assert(
                            constructible_from_error<Result, error_result_t<Nullable>>,
                            "The and_then algorithm requires an action returning an expected-like type, which is constructible from the input's error.");
                    }
                }
                else
                {
                    static_assert(
                        constructible_from_null<Result>,
                        "The and_then algorithm requires an action returning a nullable, which is constructible from null.");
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
        using and_then_t = BasicAlgorithm<and_then::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that continues with the nullable returned by the specified action.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning a nullable.
     * \return A Pipeline step containing the `and_then` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input and yields its result.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers, which must be a `nullable`.
     * A returned reference is just forwarded into the new nullable.
     * It's neither required to have the same value-type as the input, nor to be the same kind of nullable.
     * \snippet AndThen.cpp chain fallible operations
     *
     * This is especially useful for pointer-like inputs, as they are not supported by `and_map`.
     * \snippet AndThen.cpp choose the nullable
     *
     * To propagate the null-state, the returned type must be
     * - constructible from null (see `gimo::constructible_from_null`), if the input is a plain nullable.
     * - an `expected_like` type with the **exact same** error-type, which is constructible from the input's error
     * (see `gimo::constructible_from_error`), if the input is `expected_like`.
     *
     * \note `and_then` is meant for altering the value; use `or_map_error` beforehand to change the error-type.
     * \note If the `action` can not fail, use `and_map` instead. For side effects only (e.g., logging), use `and_tap`.
     *
     * \attention The `action` may return a nullable, which just refers to the received value (e.g., a `std::string_view` inside a `std::optional`).
     * It's up to the user to ensure that the value outlives the result. Be aware that the value may be owned by a temporary,
     * even if the pipeline is executed with an lvalue (e.g., when a previous step yielded a new object).
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_then(Action&& action)
    {
        using Algorithm = detail::and_then_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: AndThen.hpp ***/


/*** Start of inlined file: OrElse.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_HPP
#define GIMO_ALGORITHM_OR_ELSE_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else
{
    template <typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action>>;

    template <typename Nullable, typename Action>
    concept applicable = std::invocable<Action>
                      && forwardable<std::invoke_result_t<Action>>
                      && value_propagatable_from<result_t<Action>, Nullable>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else::applicable<Nullable, Action>;

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Action>, Nullable> on_value(Action&& /*action*/, Nullable&& opt)
        {
            return detail::propagate_value<result_t<Action>, Nullable>(opt);
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr result_t<Action> on_null(Action&& action, Nullable&& /*opt*/)
        {
            return std::invoke(std::forward<Action>(action));
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_else algorithm requires an action invocable without any arguments. To receive the error of an expected-like, use or_else_error.");
            }
            else
            {
                using Result = result_t<Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable. Use or_tap for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<std::invoke_result_t<Action>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (!std::same_as<value_t<Result>, value_t<Nullable>>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable with the same value-type.");
                }
                else
                {
                    static_assert(
                        value_propagatable_from<Result, Nullable>,
                        "The or_else algorithm requires the input's value to be propagatable to the returned nullable.");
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
        using or_else_t = BasicAlgorithm<or_else::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that handles the null/error case.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A nullary operation.
     * \return A Pipeline step containing the `or_else` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` and yields its result.
     *
     * `or_else` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - the **exact same** `nullable` type as the input
     * - a **different** `nullable` type, whose value-type is the same as the input's
     * (e.g., `std::shared_ptr<int>` may be recovered by `std::optional<int>`, but not by `std::optional<long>`).
     *
     * \snippet OrElse.cpp recover with fallback
     *
     * The `action` is always nullary, even for `expected_like` inputs, whose error is then simply not queried.
     * \note Use `or_else_error` to receive the error of an expected-like.
     * \details
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new nullable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap` instead.
     * \details
     * On the value path, the resulting nullable must be constructible from the input or its value:
     * - If both types are the same and the input can be used to construct the result, the input itself is propagated.
     * - Otherwise, the result is constructed from the input's value.
     *
     * In both cases, the value-category of the input is respected, i.e. an lvalue is copied and an rvalue is moved.
     * If the input itself is propagated to another step, it's neither copied nor moved;
     * an lvalue is then received as const-ref by that step, regardless of which path has been taken.
     * E.g., an lvalue `std::unique_ptr<int>` can not be recovered by another `std::unique_ptr<int>`,
     * but by a `std::optional<int>`, which receives a copy of the contained `int`.
     * \snippet OrElse.cpp recover with different nullable
     *
     * This also enables promoting a nullable to an expected-like: on null, the `action` may either recover with a fallback value
     * or explain the absence with an error.
     * \snippet OrElse.cpp promote to expected
     * \note Two value-types are considered the same, if they are equal after removing references and cv-qualifiers.
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else(Action&& action)
    {
        using Algorithm = detail::or_else_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: OrElse.hpp ***/


/*** Start of inlined file: OrElseError.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_ERROR_HPP
#define GIMO_ALGORITHM_OR_ELSE_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else_error
{
    template <typename Expected, typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action, error_result_t<Expected>>>;

    template <typename Nullable, typename Action>
    concept applicable = expected_like<Nullable>
                      && std::invocable<Action, error_result_t<Nullable>>
                      && forwardable<std::invoke_result_t<Action, error_result_t<Nullable>>>
                      && value_propagatable_from<result_t<Nullable, Action>, Nullable>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else_error::applicable<Nullable, Action>;

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Expected, Action>, Expected> on_value(Action&& /*action*/, Expected&& expected)
        {
            return detail::propagate_value<result_t<Expected, Action>, Expected>(expected);
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& action, Expected&& expected)
        {
            return std::invoke(
                std::forward<Action>(action),
                detail::forward_error<Expected>(expected));
        }

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!expected_like<Nullable>)
            {
                static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an expected-like input. Use or_else for plain nullables.");
            }
            else if constexpr (!std::invocable<Action, error_result_t<Nullable>>)
            {
                static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action invocable with the expected's error.");
            }
            else
            {
                using Result = result_t<Nullable, Action>;

                if constexpr (std::is_void_v<Result>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else_error algorithm requires an action returning a nullable. Use or_tap_error for side effects.");
                }
                else if constexpr (!nullable<Result>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action returning a nullable.");
                }
                else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Nullable>>>)
                {
                    static_assert(
                        always_false_v<Nullable>,
                        "The or_else_error algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else if constexpr (!std::same_as<value_t<Result>, value_t<Nullable>>)
                {
                    static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action returning a nullable with the same value-type.");
                }
                else
                {
                    static_assert(
                        value_propagatable_from<Result, Nullable>,
                        "The or_else_error algorithm requires the input's value to be propagatable to the returned nullable.");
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
        using or_else_error_t = BasicAlgorithm<or_else_error::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that handles the error case of an expected-like, based on its error.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation receiving the error.
     * \return A Pipeline step containing the `or_else_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error and yields its result.
     *
     * \note This algorithm is only applicable on `expected_like` inputs; use `or_else` for plain nullables
     * or when the error is not of interest.
     * \details
     * The error is forwarded with the input's value-category, i.e. the `action` may move the error from an rvalue input.
     *
     * `or_else_error` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - the **exact same** type as the input
     * - a **different** `nullable` type, whose value-type is the same as the input's.
     * This may also be an expected-like with a different error-type.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new nullable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap_error` instead.
     * To just transform the error, use `or_map_error`.
     * \details
     * On the value path, the same requirements apply as for `or_else`, i.e. the resulting nullable must be constructible
     * from the input or its value; see `gimo::or_else` for details.
     *
     * \snippet OrElseError.cpp recover from error
     * \note Two value-types are considered the same, if they are equal after removing references and cv-qualifiers.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else_error(Action&& action)
    {
        using Algorithm = detail::or_else_error_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: OrElseError.hpp ***/


/*** Start of inlined file: OrMapError.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_map_error
{
    template <typename Expected, typename Action>
    using result_t = rebind_error_t<
        Expected,
        std::invoke_result_t<Action, error_result_t<Expected>>>;

    template <typename Expected, typename Action>
    concept applicable = expected_like<Expected>
                      && std::invocable<Action, error_result_t<Expected>>
                      && rebindable_error_to<Expected, std::invoke_result_t<Action, error_result_t<Expected>>>
                      && value_propagatable_from<result_t<Expected, Action>, Expected>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <nullable Expected, typename Action>
        static constexpr bool is_applicable_on = or_map_error::applicable<Expected, Action>;

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Expected, Action>, Expected> on_value(Action&& /*action*/, Expected&& closure)
        {
            return detail::propagate_value<result_t<Expected, Action>, Expected>(closure);
        }

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr result_t<Expected, Action> on_null(Action&& action, Expected&& closure)
        {
            return detail::construct_from_error<result_t<Expected, Action>>(
                std::invoke(
                    std::forward<Action>(action),
                    detail::forward_error<Expected>(closure)));
        }

        template <typename Expected, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!expected_like<Expected>)
            {
                static_assert(always_false_v<Expected>, "The or_map_error algorithm requires an expected-like input.");
            }
            else if constexpr (!std::invocable<Action, error_result_t<Expected>>)
            {
                static_assert(always_false_v<Expected>, "The or_map_error algorithm requires an action invocable with the expected's error.");
            }
            else if constexpr (std::is_void_v<std::invoke_result_t<Action, error_result_t<Expected>>>)
            {
                static_assert(always_false_v<Expected>, "The or_map_error algorithm requires an action returning a value. Use or_tap_error for side effects.");
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Expected>>>)
            {
                static_assert(
                    always_false_v<Expected>,
                    "The or_map_error algorithm requires an action whose result can be forwarded into an independent object.");
            }
            else if constexpr (!rebindable_error_to<Expected, std::invoke_result_t<Action, error_result_t<Expected>>>)
            {
                static_assert(always_false_v<Expected>, "The or_map_error algorithm requires an expected-like whose error-type can be rebound.");
            }
            else
            {
                static_assert(
                    value_propagatable_from<result_t<Expected, Action>, Expected>,
                    "The or_map_error algorithm requires the input's value to be propagatable to the rebound expected-like.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_map_error_t = BasicAlgorithm<or_map_error::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the error of an expected-like type.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` with the underlying error of the input.
     * The result of this invocation is wrapped as an error into a new instance of the `expected_like` container.
     *
     * Let `T` be the (possibly cv-qualified) reference to the error extracted from the input `expected_like`.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the return-type without any cv- and reference-qualifiers will become the error-type of the resulting `expected_like`.
     * The result always owns its error: a returned reference is just forwarded into the new error.
     * \snippet OrMapError.cpp map error
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     *
     * \note This algorithm is known as `transform_error` in the C++ standard library (e.g., `std::expected::transform_error`).
     * \note The `expected_like` type must support error-type rebinding (see `gimo::traits::rebind_error`),
     * and the input's value must be propagatable to the rebound type. The same requirements apply as for `or_else`,
     * i.e. the rebound type must be constructible from the input (only if the error-type remains unchanged) or its value.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_map_error(Action&& action)
    {
        using Algorithm = detail::or_map_error_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: OrMapError.hpp ***/


/*** Start of inlined file: OrTap.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_TAP_HPP
#define GIMO_ALGORITHM_OR_TAP_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_tap
{
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires std::invocable<Action>;
            requires std::is_void_v<std::invoke_result_t<Action>>;
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr Nullable&& on_value(Action&& /*action*/, Nullable&& opt) noexcept
        {
            return std::forward<Nullable>(opt);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr Nullable&& on_null(Action&& action, Nullable&& opt)
        {
            std::invoke(std::forward<Action>(action));
            return std::forward<Nullable>(opt);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_tap algorithm requires an action invocable without any arguments. To receive the error of an expected-like, use or_tap_error.");
            }
            else
            {
                static_assert(
                    std::is_void_v<std::invoke_result_t<Action>>,
                    "The or_tap algorithm requires an action returning void. Use or_else for recovery.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_tap_t = BasicAlgorithm<or_tap::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the null/error case without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A nullary operation returning `void`.
     * \return A Pipeline step containing the `or_tap` algorithm.
     * \details
     * - **On Value**: Propagates the input as-is (i.e., `action` is not executed).
     * - **On Null**: Invokes the `action` and then propagates the input as-is (i.e., it keeps its null-state or error).
     *
     * The `action` is always invoked without any arguments, independent of the actual nullable type.
     * Hence, `or_tap` is applicable on any nullable, including `expected_like` types, whose error is simply not queried.
     * \note Use `or_tap_error` to receive the error of an expected-like.
     * \details
     * `or_tap` is meant for side effects only (e.g., logging or throwing).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For recovery, use `or_else` instead.
     * \details
     * \snippet OrTap.cpp observe null
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_tap(Action&& action)
    {
        using Algorithm = detail::or_tap_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: OrTap.hpp ***/


/*** Start of inlined file: OrTapError.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_TAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_TAP_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_tap_error
{
    template <typename Expected>
    using inspected_error_t = error_result_t<std::remove_cvref_t<Expected> const&>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires expected_like<Nullable>;
            requires expected_like<std::remove_cvref_t<Nullable> const&>;
            requires std::invocable<Action, inspected_error_t<Nullable>>;
            requires std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Nullable>>>;
        };

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr Expected&& on_value(Action&& /*action*/, Expected&& expected) noexcept
        {
            return std::forward<Expected>(expected);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, expected_like Expected>
        [[nodiscard]]
        static constexpr Expected&& on_null(Action&& action, Expected&& expected)
        {
            std::invoke(
                std::forward<Action>(action),
                detail::forward_error<std::remove_cvref_t<Expected> const&>(expected));
            return std::forward<Expected>(expected);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

        template <typename Nullable, typename Action>
        static consteval void print_diagnostics()
        {
            if constexpr (!expected_like<Nullable>)
            {
                static_assert(always_false_v<Nullable>, "The or_tap_error algorithm requires an expected-like input. Use or_tap for plain nullables.");
            }
            else if constexpr (!expected_like<std::remove_cvref_t<Nullable> const&>)
            {
                static_assert(always_false_v<Nullable>, "The or_tap_error algorithm requires an expected-like whose error is readable from a const lvalue.");
            }
            else if constexpr (!std::invocable<Action, inspected_error_t<Nullable>>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_tap_error algorithm requires an action invocable with the expected's error, as read from a const lvalue.");
            }
            else
            {
                static_assert(
                    std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Nullable>>>,
                    "The or_tap_error algorithm requires an action returning void. Use or_else_error for recovery.");
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Action>
        using or_tap_error_t = BasicAlgorithm<or_tap_error::traits, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that observes the error of an expected-like without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning `void`.
     * \return A Pipeline step containing the `or_tap_error` algorithm.
     * \details
     * - **On Value**: Propagates the input as-is (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error and then propagates the input as-is (i.e., it keeps its error).
     *
     * \note This algorithm is only applicable on `expected_like` inputs; use `or_tap` for plain nullables
     * or when the error is not of interest.
     * \details
     * The error is always read from a const lvalue of the input (independent of the input's actual value-category),
     * so the input is never accessed via a mutable or rvalue path; hence, the error must be readable from a const lvalue.
     * The result of that access is passed to the `action` as-is, as the expected-like knows best, how its error shall be provided
     * without altering it (e.g., a view-type may be returned by value, as it may not be usable via const-ref).
     * E.g., for `std::expected<T, E>` the `action` receives an `E const&`, thus it may accept `E const&` or `E` by value,
     * but neither `E&` nor `E&&`.
     *
     * `or_tap_error` is meant for side effects only (e.g., logging or throwing).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For recovery, use `or_else_error` instead.
     * \details
     * \snippet OrTapError.cpp observe error
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_tap_error(Action&& action)
    {
        using Algorithm = detail::or_tap_error_t<Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif

/*** End of inlined file: OrTapError.hpp ***/


/*** Start of inlined file: ValueOrElse.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_VALUE_OR_ELSE_HPP
#define GIMO_ALGORITHM_VALUE_OR_ELSE_HPP

#pragma once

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
            requires forwardable<std::invoke_result_t<Action>>;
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
                        forwardable<std::invoke_result_t<Action>>,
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

        template <typename Alternative>
        using value_or_t = value_or_else_t<
            BoundBack<std::identity, std::decay_t<Alternative>>>;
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

/*** End of inlined file: ValueOrElse.hpp ***/

#endif

