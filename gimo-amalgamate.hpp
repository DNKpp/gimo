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

#define GIMO_VERSION_MAJOR 0
#define GIMO_VERSION_MINOR 4
#define GIMO_VERSION_PATCH 0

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

    template <typename T>
    concept transferable = !std::is_void_v<std::remove_cvref_t<T>>;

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

    template <typename T>
    concept forwardable = std::constructible_from<std::remove_cvref_t<T>, T>
                       && std::assignable_from<std::remove_cvref_t<T>&, T>;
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
            { traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure)) } -> transferable;
        };

        template <trait_readable_value T>
        constexpr decltype(auto) value_impl([[maybe_unused]] priority_tag<2u> const tag, T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure));
        }

        template <typename T>
        concept indirectly_readable_value = requires(T&& closure) {
            { *std::forward<T>(closure) } -> transferable;
        };

        template <indirectly_readable_value T>
        constexpr decltype(auto) value_impl([[maybe_unused]] priority_tag<1u> const tag, T&& closure)
        {
            return *std::forward<T>(closure);
        }

        template <typename T>
        concept adl_readable_value = requires(T&& closure) {
            { value(std::forward<T>(closure)) } -> transferable;
        };

        template <adl_readable_value T>
        constexpr decltype(auto) value_impl([[maybe_unused]] priority_tag<0u> const tag, T&& closure)
        {
            return value(std::forward<T>(closure));
        }

        inline constexpr priority_tag<2u> max_value_tag{};

        template <typename T>
        concept readable_value = requires(T&& closure) {
            { detail::value_impl(max_value_tag, std::forward<T>(closure)) } -> transferable;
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
     */
    template <typename T>
    concept nullable = requires {
        requires std::movable<std::remove_cvref_t<T>>;
        requires null_for<decltype(traits<std::remove_cvref_t<T>>::null), std::remove_cvref_t<T>>;
        requires detail::readable_value<T>;
    };

    namespace detail
    {
        template <typename Nullable, typename Value>
        concept trait_value_constructible = requires(Value&& value) {
            { traits<Nullable>::from_value(std::forward<Value>(value)) } -> std::same_as<Nullable>;
        };

        template <typename Nullable, typename Arg>
            requires trait_value_constructible<Nullable, Arg>
        constexpr Nullable construct_from_value_impl([[maybe_unused]] priority_tag<1u> const tag, Arg&& arg)
            noexcept(noexcept(traits<Nullable>::from_value(std::forward<Arg>(arg))))
        {
            return traits<Nullable>::from_value(std::forward<Arg>(arg));
        }

        template <typename Nullable, typename Arg>
            requires std::constructible_from<Nullable, Arg&&>
        constexpr Nullable construct_from_value_impl([[maybe_unused]] priority_tag<0u> const tag, Arg&& arg)
            noexcept(std::is_nothrow_constructible_v<Nullable, Arg&&>)
        {
            return Nullable{std::forward<Arg>(arg)};
        }

        inline constexpr priority_tag<1u> max_value_constructible_tag{};

        template <typename Nullable, typename Value>
        concept constructible_from_value = requires(Value&& value) {
            { detail::construct_from_value_impl<Nullable>(max_value_constructible_tag, std::forward<Value>(value)) } -> std::same_as<Nullable>;
        };

        template <typename Nullable, typename Value>
        concept nothrow_constructible_from_value = requires(Value&& value) {
            { detail::construct_from_value_impl<Nullable>(max_value_constructible_tag, std::forward<Value>(value)) } noexcept;
        };
    }

    /**
     * \brief Concept determining whether the `Nullable` is constructible with the specified argument.
     * \tparam T The type to check.
     * \tparam Arg The construction argument type to forward.
     * \details
     * A `nullable` is considered *constructible from value* if at least one of the following is true:
     * - **Priority 1:** Its `gimo::traits` specialization has an accessible `from_value` static function, which takes `Arg` as argument and returns `T`.
     * - **Priority 2:** It's (possibly explicitly) constructible from `Arg`.
     */
    template <typename T, typename Arg>
    concept constructible_from_value = nullable<T>
                                    && detail::unqualified<T>
                                    && detail::constructible_from_value<T, Arg&&>;

    /**
     * \brief Constructs the specified `Nullable` with the provided value.
     * \tparam Nullable The target-nullable type.
     * \tparam Arg The construction argument type to forward.
     * \param arg The argument forwarded to the actual construction strategy.
     * \return A newly created `Nullable` instance in a non-null state.
     * \note The exception specification matches the underlying construction strategy.
     * \details
     * The construction strategy is selected based on the following precedence:
     * - **Priority 1:** `gimo::traits<Nullable>::from_value`
     * - **Priority 2:** Direct initialization
     */
    template <nullable Nullable, typename Arg>
        requires constructible_from_value<Nullable, Arg&&>
    constexpr Nullable construct_from_value(Arg&& arg) noexcept(detail::nothrow_constructible_from_value<Nullable, Arg&&>)
    {
        return detail::construct_from_value_impl<Nullable>(detail::max_value_tag, std::forward<Arg>(arg));
    }

    /**
     * \brief Helper alias to obtain the `Nullable` type with the rebound `Value` type.
     * \tparam Nullable The source-nullable type to adapt the new value-type.
     * \tparam Value The new value-type to rebind to.
     */
    template <nullable Nullable, typename Value>
    using rebind_value_t = typename traits<std::remove_cvref_t<Nullable>>::template rebind_value<Value>;

    /**
     * \brief Concept determining whether the `Nullable` type supports rebinding its value-type.
     * \tparam Nullable The source-nullable type to adapt the new value-type.
     * \tparam Value The new value-type to rebind to.
     */
    template <typename Nullable, typename Value>
    concept rebindable_value_to =
        nullable<Nullable>
        && requires {
               requires constructible_from_value<rebind_value_t<Nullable, Value>, Value>;
               { detail::value(std::declval<rebind_value_t<Nullable, Value>>()) } -> std::convertible_to<Value const&>;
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
        template <nullable Nullable>
        using value_result_t = decltype(value(std::declval<Nullable&&>()));

        template <nullable Nullable>
        using value_t = std::remove_cvref_t<value_result_t<Nullable>>;

        template <typename Nullable>
        [[nodiscard]]
        constexpr bool has_value(Nullable const& target)
        {
            return target != null_v<Nullable>;
        }

        template <nullable T>
        constexpr decltype(auto) forward_value(std::remove_reference_t<T>& nullable)
        {
            GIMO_ASSERT(detail::has_value(nullable), "Nullable must contain a value.", nullable);

            return detail::value(std::forward<T>(nullable));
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
            return construct_from_value<Nullable>(forward_value<Source>(source));
        }

        template <typename Result, typename Nullable>
        concept constructible_from_input = std::same_as<Result, std::remove_cvref_t<Nullable>>
                                        && std::constructible_from<Result, Nullable>;

        template <typename Result, typename Nullable>
        concept constructible_from_input_value = std::same_as<value_t<Result>, value_t<Nullable>>
                                              && gimo::constructible_from_value<Result, value_result_t<Nullable>>;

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
                                           || constructible_from_input_value<Result, Nullable>);

        /**
         * \brief Propagates the value-state of the source as `Result`.
         * \return The forwarded source, if `Result` is constructible from it; a newly constructed `Result` otherwise.
         */
        template <nullable Result, nullable Nullable>
            requires value_propagatable_from<Result, Nullable>
        [[nodiscard]]
        constexpr decltype(auto) propagate_value(std::remove_reference_t<Nullable>& source)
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
            { traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure)) } -> transferable;
        };

        template <trait_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<2u> const tag, T&& closure)
        {
            return traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure));
        }

        template <typename T>
        concept member_readable_error = requires(T&& closure) {
            { std::forward<T>(closure).error() } -> transferable;
        };

        template <member_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<1u> const tag, T&& closure)
        {
            return std::forward<T>(closure).error();
        }

        template <typename T>
        concept adl_readable_error = requires(T&& closure) {
            { error(std::forward<T>(closure)) } -> transferable;
        };

        template <adl_readable_error T>
        constexpr decltype(auto) error_impl([[maybe_unused]] priority_tag<0u> const tag, T&& closure)
        {
            return error(std::forward<T>(closure));
        }

        inline constexpr priority_tag<2u> max_error_tag{};

        template <typename T>
        concept readable_error = requires(T&& closure) {
            { detail::error_impl(max_error_tag, std::forward<T>(closure)) } -> transferable;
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

    /**
     * \brief Concept determining whether the `Expected` type supports rebinding its error-type.
     * \tparam T The source-expected type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        expected_like<T>
        && detail::unqualified<T>
        && requires(Error&& e) {
               { traits<T>::from_error(std::forward<Error>(e)) } -> std::same_as<T>;
           };

    /**
     * \brief Helper alias to obtain the `Expected` type with the rebound `Error` type.
     * \tparam Expected The source-expected type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to.
     */
    template <expected_like Expected, typename Error>
    using rebind_error_t = typename traits<std::remove_cvref_t<Expected>>::template rebind_error<std::remove_cvref_t<Error>>;

    /**
     * \brief Concept determining whether the `Expected` type supports rebinding its error-type.
     * \tparam Expected The source-expected type to adapt the new error-type.
     * \tparam Error The new error-type to rebind to.
     */
    template <typename Expected, typename Error>
    concept rebindable_error_to =
        expected_like<Expected>
        && requires {
               requires constructible_from_error<rebind_error_t<Expected, Error>, Error>;
               { detail::error(std::declval<rebind_error_t<Expected, Error>&&>()) } -> std::convertible_to<Error const&>;
           };

    namespace detail
    {
        template <expected_like Expected>
        using error_result_t = decltype(error(std::declval<Expected&&>()));

        template <expected_like T>
        constexpr decltype(auto) forward_error(std::remove_reference_t<T>& expected)
        {
            GIMO_ASSERT(!detail::has_value(expected), "Expected must hold an error.", expected);

            return detail::error(std::forward<T>(expected));
        }

        template <expected_like Expected, typename Error>
        constexpr Expected construct_from_error(Error&& error)
        {
            return traits<Expected>::from_error(std::forward<Error>(error));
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
#include <type_traits>
#include <utility>

namespace gimo
{
    /**
     * \brief Monadic algorithms.
     * \defgroup ALGORITHM algorithm
     */

    namespace detail
    {
        template <typename Traits, typename Action, typename Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto test_and_execute(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            if (detail::has_value(opt))
            {
                return Traits::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }

            return Traits::on_null(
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

    /**
     * \brief The basic building block for every monadic operation.
     * \ingroup ALGORITHM
     * \tparam Traits The policy struct defining certain behavior.
     * \tparam Action The user-provided callable (e.g., lambda, function pointer).
     * \details
     * This class wraps a user-provided callable (`Action`) and associates it with specific behavior traits
     * that dictate how the action is applied to a Nullable input.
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

            return Traits::on_value(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return Traits::on_value(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return Traits::on_value(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Nullable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable must contain a value.", opt);

            return Traits::on_value(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) &
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return Traits::on_null(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return Traits::on_null(
                m_Action,
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return Traits::on_null(
                std::move(m_Action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Nullable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Nullable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable must not contain a value.", opt);

            return Traits::on_null(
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
    /**
     * \brief A composite object representing a sequence of monadic operations.
     * \tparam Steps The sequence of algorithm types contained in this pipeline.
     * \details
     * Pipelines are created by chaining algorithms (like `and_map` or `and_then`) and are executed by calling `apply` member-function,
     * or `gimo::apply`.
     */
    template <typename... Steps>
    class Pipeline
    {
        template <typename... Others>
        friend class Pipeline;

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
         * \brief Applies nullable input on the pipeline.
         * \tparam Nullable The input type.
         * \param opt The input value to process.
         * \return The result of the pipeline execution.
         */
        template <nullable Nullable>
        constexpr auto apply(Nullable&& opt) &
        {
            return apply(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc apply
         */
        template <nullable Nullable>
        constexpr auto apply(Nullable&& opt) const&
        {
            return apply(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc apply
         */
        template <nullable Nullable>
        constexpr auto apply(Nullable&& opt) &&
        {
            return apply(std::move(*this), std::forward<Nullable>(opt));
        }

        /**
         * \copydoc apply
         */
        template <nullable Nullable>
        constexpr auto apply(Nullable&& opt) const&&
        {
            return apply(std::move(*this), std::forward<Nullable>(opt));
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

        template <typename Self, typename Nullable>
        [[nodiscard]]
        static constexpr auto apply(Self&& self, Nullable&& opt)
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

    /**
     * \brief Applies nullable input on the pipeline.
     * \relates Pipeline
     * \tparam Nullable The input type.
     * \tparam Pipeline The pipeline type.
     * \param opt The input value to process.
     * \param steps The pipeline to execute.
     * \return The result of the pipeline execution.
     */
    template <nullable Nullable, pipeline Pipeline>
    [[nodiscard]]
    constexpr auto apply(Nullable&& opt, Pipeline&& steps)
    {
        return std::forward<Pipeline>(steps).apply(std::forward<Nullable>(opt));
    }

    namespace detail
    {
        template <typename Nullable, typename ConstRefSource, typename... Steps>
        struct is_processable_by_impl
            : public std::bool_constant<0u == sizeof...(Steps)>
        {
        };

        template <typename Nullable, typename ConstRefSource, typename First, typename... Rest>
            requires applicable_to<Nullable, const_ref_like_t<ConstRefSource, First>>
        struct is_processable_by_impl<Nullable, ConstRefSource, First, Rest...>
            : public is_processable_by_impl<
                  std::invoke_result_t<const_ref_like_t<ConstRefSource, First>, Nullable>,
                  ConstRefSource,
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
#include <utility>

namespace gimo::detail::and_forward
{
    template <typename Nullable, typename Action>
    consteval void print_diagnostics()
    {
        if constexpr (!std::invocable<Action, value_result_t<Nullable>>)
        {
            static_assert(always_false_v<Nullable>, "The and_forward algorithm requires an action invocable with the nullable's value.");
        }
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires std::invocable<Action, value_result_t<Nullable>>;
        };

        template <typename Action, nullable Nullable>
        static constexpr void on_value(Action&& action, Nullable&& opt)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                std::invoke(
                    std::forward<Action>(action),
                    detail::forward_value<Nullable>(opt));
            }
            else
            {
                and_forward::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable>
        static constexpr void on_null(Action&& /*action*/, [[maybe_unused]] Nullable&& opt)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (!is_applicable_on<Nullable, Action>)
            {
                and_forward::print_diagnostics<Nullable, Action>();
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

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_map
{
    template <typename Nullable, typename Action>
    using result_t = rebind_value_t<
        Nullable,
        std::invoke_result_t<Action, value_result_t<Nullable>>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires transferable<std::invoke_result_t<Action, value_result_t<Nullable>>>;
        requires rebindable_value_to<Nullable, std::invoke_result_t<Action, value_result_t<Nullable>>>;
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires transferable<std::invoke_result_t<Action, value_result_t<Expected>>>;
        requires rebindable_value_to<Expected, std::invoke_result_t<Action, value_result_t<Expected>>>;
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::is_invocable_v<Action, value_result_t<Nullable>>)
        {
            static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action invocable with the nullable's value.");
        }
        else if constexpr (std::is_void_v<std::invoke_result_t<Action, value_result_t<Nullable>>>)
        {
            static_assert(always_false_v<Nullable>, "The and_map algorithm requires an action returning a value. Use and_tap for side effects.");
        }
        else if constexpr (!rebindable_value_to<Nullable, std::invoke_result_t<Action, value_result_t<Nullable>>>)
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

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
    {
        return construct_from_value<result_t<Nullable, Action>>(
            std::invoke(
                std::forward<Action>(action),
                detail::forward_value<Nullable>(opt)));
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            and_map::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
    {
        return detail::construct_empty<result_t<Nullable, Action>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
    {
        return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
    }

    template <nullable Nullable, typename Action, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            and_map::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_map::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_map::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_map::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_map::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_map::print_diagnostics<Nullable, Action>();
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
     * while the decayed return-type will become the value-type of the resulting nullable.
     * \snippet AndMap.cpp map value
     *
     * Multiple steps can be chained; the null-check is then performed only once.
     * \snippet AndMap.cpp chain maps
     * \see https://en.wikipedia.org/wiki/Map_(higher-order_function)
     *
     * \note This algorithm is known as `transform` in the C++ standard library (e.g., `std::optional::transform`).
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

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_tap
{
    template <typename Nullable>
    using inspected_value_t = value_result_t<std::remove_cvref_t<Nullable> const&>;

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!nullable<std::remove_cvref_t<Nullable> const&>)
        {
            static_assert(always_false_v<Nullable>, "The and_tap algorithm requires a nullable whose value is readable from a const lvalue.");
        }
        else if constexpr (!std::invocable<Action, inspected_value_t<Nullable>>)
        {
            static_assert(
                always_false_v<Nullable>,
                "The and_tap algorithm requires an action invocable with the nullable's value, as read from a const lvalue.");
        }
        else
        {
            static_assert(
                std::is_void_v<std::invoke_result_t<Action, inspected_value_t<Nullable>>>,
                "The and_tap algorithm requires an action returning void. Use and_map or and_then for transformation.");
        }

        static_assert(forwardable<Nullable>, "The and_tap algorithm requires a forwardable nullable.");

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_value(Action&& action, Nullable&& opt)
    {
        std::invoke(
            std::forward<Action>(action),
            detail::forward_value<std::remove_cvref_t<Nullable> const&>(opt));
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            and_tap::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_null(Action&& /*action*/, Nullable&& opt) noexcept
    {
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(
        Action&& /*action*/,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            std::forward<Nullable>(opt),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires nullable<std::remove_cvref_t<Nullable> const&>;
            requires std::invocable<Action, inspected_value_t<Nullable>>;
            requires std::is_void_v<std::invoke_result_t<Action, inspected_value_t<Nullable>>>;
            requires forwardable<Nullable>;
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_tap::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_tap::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_tap::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_tap::print_diagnostics<Nullable, Action>();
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

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_then
{
    template <typename Nullable, typename Action>
    using result_t = std::invoke_result_t<
        Action,
        value_result_t<Nullable>>;

    template <nullable Nullable, typename Action>
    inline constexpr bool is_applicable_v = requires {
        requires constructible_from_null<result_t<Nullable, Action>>;
    };

    template <expected_like Expected, typename Action>
    inline constexpr bool is_applicable_v<Expected, Action> = requires {
        requires constructible_from_error<result_t<Expected, Action>, error_result_t<Expected>>;
    };

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::is_invocable_v<Action, value_result_t<Nullable>>)
        {
            static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action invocable with the nullable's value.");
        }
        else
        {
            using Result = result_t<Nullable, Action>;

            if constexpr (!nullable<Result>)
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action with a nullable return-type.");
            }
            else if constexpr (!unqualified<Result>)
            {
                static_assert(always_false_v<Nullable>, "The and_then algorithm requires an action returning a nullable by value.");
            }
            else if constexpr (expected_like<Nullable>)
            {
                static_assert(
                    expected_like<Result>,
                    "The and_then algorithm requires an action returning an expected-like type, when applied on an expected-like type.");
                static_assert(
                    constructible_from_error<Result, error_result_t<Nullable>>,
                    "The and_then algorithm requires an action returning an expected-like type, which is constructible from the input's error.");
            }
            else
            {
                static_assert(
                    constructible_from_null<Result>,
                    "The and_then algorithm requires an action returning a nullable, which is constructible from null.");
            }
        }

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_value(Action&& action, Nullable&& opt)
    {
        return std::invoke(
            std::forward<Action>(action),
            detail::forward_value<Nullable>(opt));
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::invoke(
            std::forward<Next>(next),
            and_then::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr result_t<Nullable, Action> on_null(Action&& /*action*/, Nullable&& /*opt*/)
    {
        return detail::construct_empty<result_t<Nullable, Action>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr result_t<Expected, Action> on_null(Action&& /*action*/, Expected&& expected)
    {
        return detail::rebind_error<result_t<Expected, Action>, Expected>(expected);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            and_then::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = and_then::is_applicable_v<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_then::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_then::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return and_then::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return and_then::print_diagnostics<Nullable, Action>();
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
     * \brief Creates a pipeline step that applies a function returning a nullable type.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `and_then` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the underlying value of the input.
     * The `action` **must** return a `nullable` type.
     * - **On Null**: Propagates the null (or error) state immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input nullable.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the decayed return-type will become the resulting nullable-type.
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
    template <typename Nullable, typename Action>
    concept applicable = std::invocable<Action>
                      && value_propagatable_from<std::invoke_result_t<Action>, Nullable>;

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::invocable<Action>)
        {
            if constexpr (expected_like<Nullable>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_else algorithm requires an action invocable without any arguments. Use or_else_error to receive the error.");
            }
            else
            {
                static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action invocable without any arguments.");
            }
        }
        else
        {
            using Result = std::invoke_result_t<Action>;

            if constexpr (std::is_void_v<Result>)
            {
                static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning a nullable. Use or_tap for side effects.");
            }
            else if constexpr (!nullable<Result> || !unqualified<Result>)
            {
                static_assert(always_false_v<Nullable>, "The or_else algorithm requires an action returning an unqualified nullable.");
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

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr decltype(auto) on_value(Action&& /*action*/, Nullable&& opt)
    {
        return detail::propagate_value<std::invoke_result_t<Action>, Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Nullable&& opt,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            or_else::on_value(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr std::invoke_result_t<Action> on_null(Action&& action, Nullable&& /*opt*/)
    {
        return std::invoke(std::forward<Action>(action));
    }

    template <nullable Nullable, typename Action, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::invoke(
            std::forward<Next>(next),
            or_else::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else::applicable<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else::print_diagnostics<Nullable, Action>();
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
     * - the **exact same** (unqualified) `nullable` type as the input
     * - a **different** (unqualified) `nullable` type, whose value-type is the same as the input's
     * (e.g., `std::shared_ptr<int>` may be recovered by `std::optional<int>`, but not by `std::optional<long>`).
     *
     * \snippet OrElse.cpp recover with fallback
     *
     * The `action` is always nullary, even for `expected_like` inputs, whose error is then simply not queried.
     * \note Use `or_else_error` to receive the error of an expected-like.
     * \details
     * The resulting type is the `action`'s return-type.
     * \note For side effects only (e.g., logging or throwing), use `or_tap` instead.
     * \details
     * On the value path, the resulting nullable must be constructible from the input or its value:
     * - If both types are the same and the input can be used to construct the result, the input itself is propagated.
     * - Otherwise, the result is constructed from the input's value.
     *
     * In both cases, the value-category of the input is respected, i.e. an lvalue is copied and an rvalue is moved.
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
    using result_t = std::invoke_result_t<Action, error_result_t<Expected>>;

    template <typename Nullable, typename Action>
    concept applicable = expected_like<Nullable>
                      && std::invocable<Action, error_result_t<Nullable>>
                      && value_propagatable_from<result_t<Nullable, Action>, Nullable>;

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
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
            else if constexpr (!nullable<Result> || !unqualified<Result>)
            {
                static_assert(always_false_v<Nullable>, "The or_else_error algorithm requires an action returning an unqualified nullable.");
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

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr decltype(auto) on_value(Action&& /*action*/, Expected&& expected)
    {
        return detail::propagate_value<result_t<Expected, Action>, Expected>(expected);
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Expected&& expected,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            or_else_error::on_value(std::forward<Action>(action), std::forward<Expected>(expected)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr result_t<Expected, Action> on_null(Action&& action, Expected&& expected)
    {
        return std::invoke(
            std::forward<Action>(action),
            detail::forward_error<Expected>(expected));
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Expected&& expected, Next&& next, Steps&&... steps)
    {
        return std::invoke(
            std::forward<Next>(next),
            or_else_error::on_null(std::forward<Action>(action), std::forward<Expected>(expected)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = detail::or_else_error::applicable<Nullable, Action>;

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else_error::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else_error::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_else_error::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_else_error::print_diagnostics<Nullable, Action>();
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
     * - the **exact same** (unqualified) type as the input
     * - a **different** (unqualified) `nullable` type, whose value-type is the same as the input's.
     * This may also be an expected-like with a different error-type.
     *
     * The resulting type is the `action`'s return-type.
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
                      && transferable<std::invoke_result_t<Action, error_result_t<Expected>>>
                      && rebindable_error_to<Expected, std::invoke_result_t<Action, error_result_t<Expected>>>
                      && value_propagatable_from<result_t<Expected, Action>, Expected>;

    template <typename Expected, typename Action>
    constexpr auto print_diagnostics()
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

        return make_dummy<std::remove_cvref_t<Expected>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr decltype(auto) on_value(Action&& /*action*/, Expected&& closure)
    {
        return detail::propagate_value<result_t<Expected, Action>, Expected>(closure);
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& action,
        Expected&& closure,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            or_map_error::on_value(std::forward<Action>(action), std::forward<Expected>(closure)),
            std::forward<Steps>(steps)...);
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr result_t<Expected, Action> on_null(Action&& action, Expected&& closure)
    {
        return detail::construct_from_error<result_t<Expected, Action>>(
            std::invoke(
                std::forward<Action>(action),
                detail::forward_error<Expected>(closure)));
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Expected&& closure, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            or_map_error::on_null(std::forward<Action>(action), std::forward<Expected>(closure)),
            std::forward<Steps>(steps)...);
    }

    struct traits
    {
        template <nullable Expected, typename Action>
        static constexpr bool is_applicable_on = or_map_error::applicable<Expected, Action>;

        template <typename Action, nullable Expected, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Expected&& closure, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(closure), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Expected, Action>)
            {
                return or_map_error::on_value(
                    std::forward<Action>(action),
                    std::forward<Expected>(closure),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_map_error::print_diagnostics<Expected, Action>();
            }
        }

        template <typename Action, nullable Expected, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Expected&& closure, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(closure), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Expected, Action>)
            {
                return or_map_error::on_null(
                    std::forward<Action>(action),
                    std::forward<Expected>(closure),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_map_error::print_diagnostics<Expected, Action>();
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
     * while the decayed return-type will become the error-type of the resulting nullable.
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
    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        if constexpr (!std::invocable<Action>)
        {
            if constexpr (expected_like<Nullable>)
            {
                static_assert(
                    always_false_v<Nullable>,
                    "The or_tap algorithm requires an action invocable without any arguments. Use or_tap_error to inspect the error.");
            }
            else
            {
                static_assert(always_false_v<Nullable>, "The or_tap algorithm requires an action invocable without any arguments.");
            }
        }
        else
        {
            static_assert(
                std::is_void_v<std::invoke_result_t<Action>>,
                "The or_tap algorithm requires an action returning void. Use or_else for recovery.");
        }

        static_assert(forwardable<Nullable>, "The or_tap algorithm requires a forwardable nullable.");

        return make_dummy<std::remove_cvref_t<Nullable>>();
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

    GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

    template <typename Action, nullable Nullable>
    [[nodiscard]]
    constexpr Nullable&& on_null(Action&& action, Nullable&& opt)
    {
        std::invoke(std::forward<Action>(action));
        return std::forward<Nullable>(opt);
    }

    template <typename Action, nullable Nullable, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Nullable&& opt, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            or_tap::on_null(std::forward<Action>(action), std::forward<Nullable>(opt)),
            std::forward<Steps>(steps)...);
    }

    GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires std::invocable<Action>;
            requires std::is_void_v<std::invoke_result_t<Action>>;
            requires forwardable<Nullable>;
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_tap::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_tap::print_diagnostics<Nullable, Action>();
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_tap::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_tap::print_diagnostics<Nullable, Action>();
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END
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

    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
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

        static_assert(forwardable<Nullable>, "The or_tap_error algorithm requires a forwardable expected-like.");

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr Expected&& on_value(Action&& /*action*/, Expected&& expected) noexcept
    {
        return std::forward<Expected>(expected);
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_value(
        Action&& /*action*/,
        Expected&& expected,
        Next&& next,
        Steps&&... steps)
    {
        return std::forward<Next>(next).on_value(
            std::forward<Expected>(expected),
            std::forward<Steps>(steps)...);
    }

    GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

    template <typename Action, expected_like Expected>
    [[nodiscard]]
    constexpr Expected&& on_null(Action&& action, Expected&& expected)
    {
        std::invoke(
            std::forward<Action>(action),
            detail::forward_error<std::remove_cvref_t<Expected> const&>(expected));
        return std::forward<Expected>(expected);
    }

    template <typename Action, expected_like Expected, typename Next, typename... Steps>
    [[nodiscard]]
    constexpr auto on_null(Action&& action, Expected&& expected, Next&& next, Steps&&... steps)
    {
        return std::forward<Next>(next).on_null(
            or_tap_error::on_null(std::forward<Action>(action), std::forward<Expected>(expected)),
            std::forward<Steps>(steps)...);
    }

    GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires expected_like<Nullable>;
            requires expected_like<std::remove_cvref_t<Nullable> const&>;
            requires std::invocable<Action, inspected_error_t<Nullable>>;
            requires std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Nullable>>>;
            requires forwardable<Nullable>;
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_tap_error::on_value(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_tap_error::print_diagnostics<Nullable, Action>();
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return or_tap_error::on_null(
                    std::forward<Action>(action),
                    std::forward<Nullable>(opt),
                    std::forward<Steps>(steps)...);
            }
            else
            {
                return or_tap_error::print_diagnostics<Nullable, Action>();
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END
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
#include <utility>

namespace gimo::detail::value_or_else
{
    template <typename Nullable, typename Action>
    constexpr auto print_diagnostics()
    {
        static_assert(
            forwardable<value_result_t<Nullable>>,
            "The value_or(_else) algorithm requires a nullable, whose value is forwardable.");

        if constexpr (!std::is_invocable_v<Action>)
        {
            static_assert(always_false_v<Nullable>, "The value_or_else algorithm requires an action invocable without any arguments.");
        }
        else
        {
            static_assert(
                std::convertible_to<std::invoke_result_t<Action>, value_t<Nullable>>,
                "The value_or(_else) algorithm requires an alternative that is convertible to the nullable's value-type.");
        }

        return make_dummy<std::remove_cvref_t<Nullable>>();
    }

    struct traits
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = requires {
            requires forwardable<value_result_t<Nullable>>;
            requires std::invocable<Action>;
            requires std::convertible_to<
                std::invoke_result_t<Action>,
                value_t<Nullable>>;
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_value(Action&& /*action*/, Nullable&& opt)
        {
            GIMO_ASSERT(detail::has_value(opt), "Nullable is empty while it's expected to contain a value.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return detail::forward_value<Nullable>(opt);
            }
            else
            {
                return value_or_else::print_diagnostics<Nullable, Action>();
            }
        }

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, [[maybe_unused]] Nullable&& opt)
        {
            GIMO_ASSERT(!detail::has_value(opt), "Nullable contains a value while it's expected to be empty.");

            if constexpr (is_applicable_on<Nullable, Action>)
            {
                return static_cast<value_t<Nullable>>(
                    std::invoke(std::forward<Action>(action)));
            }
            else
            {
                return value_or_else::print_diagnostics<Nullable, Action>();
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
     * - **On Null**: Invokes `action` and returns its result converted to the nullable's value type.
     *
     * The action is invoked only if the input nullable does not contain a value.
     * The return type of `action` must be convertible to the nullable's value type.
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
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
     * - **On Null**: Returns the specified alternative converted to the nullable's value type.
     *
     * `Alternative` must be convertible to the nullable's value type.
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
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

