//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_HPP
#define GIMO_HPP

// IWYU pragma: begin_exports

/*** Start of inlined file: version.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_VERSION_HPP
#define GIMO_VERSION_HPP

#pragma once

namespace gimo
{
    /**
     * \brief The major version of the library.
     */
    inline constexpr int version_major{0};

    /**
     * \brief The minor version of the library.
     */
    inline constexpr int version_minor{5};

    /**
     * \brief The patch version of the library.
     */
    inline constexpr int version_patch{0};
}

#endif

/*** End of inlined file: version.hpp ***/



/*** Start of inlined file: config.hpp ***/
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

// The msvc abi ignores the standard attribute and, by default, doesn't fully apply the empty-base-class optimization
// to classes with multiple bases.
#if defined(_MSC_VER)
    #define GIMO_DETAIL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
    #define GIMO_DETAIL_EMPTY_BASES __declspec(empty_bases)
#else
    #define GIMO_DETAIL_NO_UNIQUE_ADDRESS [[no_unique_address]]
    #define GIMO_DETAIL_EMPTY_BASES
#endif

#endif

/*** End of inlined file: config.hpp ***/


/*** Start of inlined file: Pipeline.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_PIPELINE_HPP
#define GIMO_PIPELINE_HPP

#pragma once


/*** Start of inlined file: BasicAlgorithm.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_BASIC_ALGORITHM_HPP
#define GIMO_ALGORITHM_BASIC_ALGORITHM_HPP

#pragma once


/*** Start of inlined file: concepts.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONCEPTS_HPP
#define GIMO_CONCEPTS_HPP

#pragma once


/*** Start of inlined file: category.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CATEGORY_HPP
#define GIMO_CATEGORY_HPP

#pragma once


/*** Start of inlined file: common.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_COMMON_HPP
#define GIMO_COMMON_HPP

#pragma once

namespace gimo
{
    /**
     * \brief Support for third-party types, which is available via the headers in `gimo_ext`.
     * \defgroup INTEGRATION Integrations
     */

    /**
     * \brief The central customization point for the library.
     * \tparam Observable The type to be adapted.
     * \details
     * To adapt a custom type for use with the monadic algorithms, you must specialize this struct.
     * The specialization declares the kind of the type via one of the `gimo::category` tags
     * (always fully qualified, e.g. `using category = gimo::category::optional_like<T>;`)
     * and provides the hooks, which that category requires.
     * Types without a specialization are not observable.
     */
    template <typename Observable>
    struct traits
    {
        using is_unspecialized = void;
    };
}

#endif

/*** End of inlined file: common.hpp ***/


/*** Start of inlined file: core.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_CORE_HPP
#define GIMO_DETAIL_CORE_HPP

#pragma once


/*** Start of inlined file: utility.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_UTILITY_HPP
#define GIMO_DETAIL_UTILITY_HPP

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

    /**
     * \brief Declares a function, whose return-type is the given template instantiated with the given arguments.
     * \details It's intended to be used in unevaluated contexts only.
     * If the template doesn't accept the arguments, it's always a substitution failure.
     * Directly naming `Target<Args...>` would be a hard error, when `Target` is already known (e.g., as parameter of an enclosing class).
     */
    template <template <typename...> typename Target, typename First>
    Target<First> instantiate_template();

    // The arity is intentionally fixed, instead of accepting a pack: compilers reject the expansion of a pack into the
    // fixed parameters of an alias template (e.g., `template <typename T, typename E = int> using Alias = ...`).
    // see: https://cplusplus.github.io/CWG/issues/1430.html
    /**
     * \copydoc instantiate_template
     */
    template <template <typename...> typename Target, typename First, typename Second>
    Target<First, Second> instantiate_template();
}

#endif

/*** End of inlined file: utility.hpp ***/

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo::detail
{
    /**
     * \brief The actual check of `gimo::null_for`, which is needed before the public concept can be declared.
     */
    template <typename Null, typename Nullable>
    concept null_for = weakly_equality_comparable_with<Null, Nullable>
                    && std::constructible_from<Nullable, Null const&>
                    && requires(Nullable& nullable, Null const& null) {
                           { nullable = null } -> std::same_as<Nullable&>;
                       };

    template <typename T>
    concept trait_readable_value = requires(T&& closure) {
        { traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure)) } -> referenceable;
    };

    template <trait_readable_value T>
    constexpr decltype(auto) value_impl(priority_tag<2u> const /*tag*/, T&& closure)
    {
        return traits<std::remove_cvref_t<T>>::value(std::forward<T>(closure));
    }

    template <typename T>
    concept member_readable_value = requires(T&& closure) {
        { *std::forward<T>(closure) } -> referenceable;
    };

    template <member_readable_value T>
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
    concept trait_readable_error = requires(T&& closure) {
        { traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure)) } -> referenceable;
    };

    template <trait_readable_error T>
    constexpr decltype(auto) error_impl(priority_tag<2u> const /*tag*/, T&& closure)
    {
        return traits<std::remove_cvref_t<T>>::error(std::forward<T>(closure));
    }

    template <typename T>
    concept member_readable_error = requires(T&& closure) {
        { std::forward<T>(closure).error() } -> referenceable;
    };

    template <member_readable_error T>
    constexpr decltype(auto) error_impl(priority_tag<1u> const /*tag*/, T&& closure)
    {
        return std::forward<T>(closure).error();
    }

    template <typename T>
    concept adl_readable_error = requires(T&& closure) {
        { error(std::forward<T>(closure)) } -> referenceable;
    };

    template <adl_readable_error T>
    constexpr decltype(auto) error_impl(priority_tag<0u> const /*tag*/, T&& closure)
    {
        return error(std::forward<T>(closure));
    }

    inline constexpr priority_tag<2u> max_error_tag{};

    template <typename T>
    concept trait_has_value_testable = requires(T const& closure) {
        { traits<T>::has_value(closure) } -> boolean_testable;
    };

    template <trait_has_value_testable T>
    constexpr bool has_value_impl(priority_tag<2u> const /*tag*/, T const& closure)
    {
        return traits<T>::has_value(closure);
    }

    template <typename T>
    concept member_has_value_testable = requires(T const& closure) {
        { closure.has_value() } -> boolean_testable;
    };

    template <member_has_value_testable T>
    constexpr bool has_value_impl(priority_tag<1u> const /*tag*/, T const& closure)
    {
        return closure.has_value();
    }

    template <typename T>
    concept adl_has_value_testable = requires(T const& closure) {
        { has_value(closure) } -> boolean_testable;
    };

    template <adl_has_value_testable T>
    constexpr bool has_value_impl(priority_tag<0u> const /*tag*/, T const& closure)
    {
        return has_value(closure);
    }

    inline constexpr priority_tag<2u> max_has_value_tag{};

    /**
     * \brief Determines whether the value-state of the given (unqualified) type can be tested via a `has_value` hook.
     */
    template <typename T>
    concept has_value_testable = requires(T const& closure) {
        detail::has_value_impl(max_has_value_tag, closure);
    };

    /**
     * \brief The actual check of `gimo::readable_value`, which is needed before the public concept can be declared.
     */
    template <typename T>
    concept readable_value = requires(T&& closure) {
        detail::value_impl(max_value_tag, std::forward<T>(closure));
    };

    /**
     * \brief The actual check of `gimo::readable_error`, which is needed before the public concept can be declared.
     */
    template <typename T>
    concept readable_error = requires(T&& closure) {
        detail::error_impl(max_error_tag, std::forward<T>(closure));
    };

    template <readable_value T>
    [[nodiscard]]
    constexpr decltype(auto) value(T&& closure)
    {
        return detail::value_impl(max_value_tag, std::forward<T>(closure));
    }

    template <readable_error T>
    [[nodiscard]]
    constexpr decltype(auto) error(T&& closure)
    {
        return detail::error_impl(max_error_tag, std::forward<T>(closure));
    }

    /**
     * \brief The type yielded by reading the value.
     */
    template <readable_value T>
    using value_result_t = decltype(detail::value(std::declval<T&&>()));

    template <readable_error T>
    using error_result_t = decltype(detail::error(std::declval<T&&>()));

    /**
     * \brief The category declared by the `gimo::traits` specialization of `T`, without any verification.
     */
    template <typename T>
    using declared_category_t = typename traits<std::remove_cvref_t<T>>::category;

    /**
     * \brief The value-type declared by the category of `T` (`void`, if `T` never carries a value).
     */
    template <typename T>
    using value_t = typename declared_category_t<T>::value_type;

    /**
     * \brief The error-type declared by the category of `T`.
     */
    template <typename T>
    using error_t = typename declared_category_t<T>::error_type;

    /**
     * \brief Determines whether the value of `T` is readable in its value-category as the given (unqualified) `Value` type.
     */
    template <typename T, typename Value>
    concept value_readable_as = readable_value<T>
                             && std::same_as<std::remove_cvref_t<value_result_t<T>>, Value>;

    /**
     * \brief Determines whether the error of `T` is readable in its value-category as the given (unqualified) `Error` type.
     */
    template <typename T, typename Error>
    concept error_readable_as = readable_error<T>
                             && std::same_as<std::remove_cvref_t<error_result_t<T>>, Error>;

    /**
     * \brief The actual check of `gimo::constructible_from_value`, which is needed before the public concept can be declared.
     */
    template <typename T, typename Arg>
    concept constructible_from_value =
        unqualified<T>
        && (std::is_void_v<value_t<T>>
            || (std::constructible_from<value_t<T>, Arg>
                && requires { { traits<T>::from_value(std::declval<Arg>()) } -> std::same_as<T>; }))
        && (!std::is_void_v<value_t<T>>
            || (std::is_void_v<Arg>
                && requires { { traits<T>::from_value() } -> std::same_as<T>; }));

    /**
     * \brief The actual check of `gimo::constructible_from_error`, which is needed before the public concept can be declared.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        unqualified<T>
        && std::constructible_from<error_t<T>, Error>
        && requires(Error&& e) {
               { traits<T>::from_error(std::forward<Error>(e)) } -> std::same_as<T>;
           };

    /**
     * \brief Yields `true` for dry verifications and `false` otherwise, while still naming the verified type.
     */
    template <typename T, bool loud>
    inline constexpr bool dry_v = !loud;

    /**
     * \brief The common base of every category tag.
     */
    struct category_base
    {
    };

    /**
     * \brief Marks a category tag as instance of the template `Self`.
     * \details Every category tag inherits from this, with itself as argument. Refinements thus inherit the marks of their bases.
     */
    template <template <typename...> typename Self>
    struct base_category
    {
    };
}

#endif

/*** End of inlined file: core.hpp ***/

#include <concepts>
#include <type_traits>

/**
 * \brief Contains the category tags, by which a `gimo::traits` specialization declares the kind of its type.
 * \details
 * A `gimo::traits` specialization declares exactly one category via `using category = gimo::category::<tag>;`,
 * which also states the value- and error-type of the type (e.g. `gimo::category::optional_like<T>`).
 * It shall declare the most specific category, whose promise the type keeps.
 * Every tag states its promise via its `verify` function.
 * A tag may also be derived from one of these tags (e.g. to fixate its value-type), which then has to keep the same promise.
 */
namespace gimo::category
{
    /**
     * \brief Declares a type, which either has a value of type `Value` or is *null*.
     * \tparam Value The value-type, which must not be `void`.
     * \note The promise is verified by the `nullable` concept.
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
            else if constexpr (!detail::unqualified<Value>)
            {
                static_assert(detail::dry_v<T, loud>, "A nullable requires an unqualified value-type.");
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
            if constexpr (!detail::unqualified<Value>)
            {
                static_assert(detail::dry_v<T, loud>, "A fallible requires an unqualified value-type.");
                return false;
            }
            else if constexpr (!detail::unqualified<Error>)
            {
                static_assert(detail::dry_v<T, loud>, "A fallible requires an unqualified error-type.");
                return false;
            }
            else if constexpr (!detail::has_value_testable<std::remove_cvref_t<T>>)
            {
                static_assert(detail::dry_v<T, loud>, "A fallible requires a has_value, which returns a boolean-testable result.");
                return false;
            }
            else if constexpr (!detail::error_readable_as<T, Error>)
            {
                static_assert(detail::dry_v<T, loud>, "A fallible requires an error, which is readable as its declared error-type.");
                return false;
            }
            else if constexpr (std::is_void_v<Value> && detail::readable_value<T>)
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
            else if constexpr (!detail::constructible_from_value<Optional, Value>)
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
            else if constexpr (!detail::constructible_from_value<Expected, Value>)
            {
                static_assert(
                    detail::dry_v<T, loud>,
                    "An expected-like requires a from_value in the gimo::traits, which accepts the value and returns the expected-like.");
                return false;
            }
            else if constexpr (!detail::constructible_from_error<Expected, Error>)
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
     * \see [Requirements of the categories](https://dnkpp.github.io/gimo/guide/custom-types.html#categories)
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
            else if constexpr (
                detail::readable_value<Status&>
                || detail::readable_value<Status const&>
                || detail::readable_value<Status&&>
                || detail::readable_value<Status const&&>)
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
            else if constexpr (!detail::constructible_from_value<Status, void>)
            {
                static_assert(
                    detail::dry_v<T, loud>,
                    "A status-like requires a nullary from_value in the gimo::traits, which returns the status-like.");
                return false;
            }
            else if constexpr (!detail::constructible_from_error<Status, Error>)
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

namespace gimo::detail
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

#endif

/*** End of inlined file: category.hpp ***/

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

/*** End of inlined file: concepts.hpp ***/


/*** Start of inlined file: compressed.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_COMPRESSED_HPP
#define GIMO_DETAIL_COMPRESSED_HPP

#pragma once

#include <type_traits>
#include <utility>

namespace gimo::detail
{
    /**
     * \brief Stores an object, without requiring any space for empty types, when it's used as a base-class.
     * \tparam T The type of the stored object.
     */
    template <typename T, typename Tag = void>
    struct compressed
    {
        GIMO_DETAIL_NO_UNIQUE_ADDRESS T value;

        [[nodiscard]]
        constexpr T& get() & noexcept
        {
            return value;
        }

        [[nodiscard]]
        constexpr T const& get() const& noexcept
        {
            return value;
        }

        [[nodiscard]]
        constexpr T&& get() && noexcept
        {
            return std::move(value);
        }

        [[nodiscard]]
        constexpr T const&& get() const&& noexcept
        {
            return std::move(value);
        }
    };

    template <typename T, typename Tag>
        requires std::is_empty_v<T>
              && (!std::is_final_v<T>)
    struct compressed<T, Tag>
        : public T
    {
        [[nodiscard]]
        constexpr T& get() & noexcept
        {
            return *this;
        }

        [[nodiscard]]
        constexpr T const& get() const& noexcept
        {
            return *this;
        }

        [[nodiscard]]
        constexpr T&& get() && noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        constexpr T const&& get() const&& noexcept
        {
            return std::move(*this);
        }
    };
}

#endif

/*** End of inlined file: compressed.hpp ***/


/*** Start of inlined file: common.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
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

namespace gimo::detail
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

    template <nullable Nullable>
    inline constexpr auto null_v{traits<std::remove_cvref_t<Nullable>>::null};

    /**
     * \brief Determines whether `T` can be created with a value, which is constructed from the given argument.
     */
    template <typename Arg, typename T>
    concept value_argument_for = std::constructible_from<value_t<T>, Arg>
                              && constructible_from_value<T, value_t<T>>;

    /**
     * \brief Constructs the specified `T` with a value, which is constructed from the provided argument.
     * \tparam T The target type.
     * \tparam Arg The argument type to forward.
     * \param arg The argument, from which the value is constructed.
     * \return A newly created `T` instance, which has a value.
     * \details The argument is directly forwarded to `gimo::traits<T>::from_value`.
     * Algorithms, which must not change the value-type, have to check that on their own.
     */
    template <observable T, value_argument_for<T> Arg>
        requires constructible_from_value<T, Arg>
    constexpr T construct_from_value(Arg&& arg)
    {
        T result = traits<T>::from_value(std::forward<Arg>(arg));
        GIMO_ASSERT(detail::has_value(result), "Object constructed from a value must contain a value.", result);
        return result;
    }

    /**
     * \brief Constructs the specified `T` with a value, which is constructed from the provided argument beforehand.
     * \details This is the fallback, if `gimo::traits<T>::from_value` doesn't accept the argument.
     */
    template <observable T, value_argument_for<T> Arg>
    constexpr T construct_from_value(Arg&& arg)
    {
        return detail::construct_from_value<T>(value_t<T>(std::forward<Arg>(arg)));
    }

    /**
     * \brief Constructs the specified `T` with `void` value-type, which has a value.
     * \tparam T The target type.
     * \return A newly created `T` instance, which has a value.
     */
    template <observable T>
        requires unqualified<T>
              && constructible_from_value<T, void>
    constexpr T construct_from_value()
    {
        T result = traits<T>::from_value();
        GIMO_ASSERT(detail::has_value(result), "Object constructed from a value must contain a value.", result);
        return result;
    }

    /**
     * \brief Determines whether `T` can be created with an error, which is constructed from the given argument.
     */
    template <typename Arg, typename T>
    concept error_argument_for = std::constructible_from<error_t<T>, Arg>
                              && constructible_from_error<T, error_t<T>>;

    /**
     * \brief Constructs the specified `T` with an error, which is constructed from the provided argument.
     * \tparam T The target type.
     * \tparam Arg The argument type to forward.
     * \param arg The argument, from which the error is constructed.
     * \return A newly created `T` instance, which holds an error.
     * \details The argument is directly forwarded to `gimo::traits<T>::from_error`.
     * Algorithms, which must not change the error-type, have to check that on their own.
     */
    // The fallback is intentionally a separate overload instead of an `if constexpr` branch:
    // gcc prior to version 14 doesn't elide the move of a returned variable, which is declared in a nested block.
    template <observable T, error_argument_for<T> Arg>
        requires constructible_from_error<T, Arg>
    constexpr T construct_from_error(Arg&& arg)
    {
        T result = traits<T>::from_error(std::forward<Arg>(arg));
        GIMO_ASSERT(!detail::has_value(result), "Object constructed from an error must not contain a value.", result);
        return result;
    }

    /**
     * \brief Constructs the specified `T` with an error, which is constructed from the provided argument beforehand.
     * \details This is the fallback, if `gimo::traits<T>::from_error` doesn't accept the argument.
     */
    template <observable T, error_argument_for<T> Arg>
    constexpr T construct_from_error(Arg&& arg)
    {
        return detail::construct_from_error<T>(error_t<T>(std::forward<Arg>(arg)));
    }

    template <nullable T>
        requires unqualified<T>
    [[nodiscard]]
    constexpr T construct_empty()
    {
        T result(null_v<T>);
        GIMO_ASSERT(!detail::has_value(result), "Object constructed from null must not contain a value.", result);
        return result;
    }

    template <readable_value T>
    constexpr decltype(auto) forward_value(std::remove_reference_t<T>& source)
    {
        GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);
        return detail::value(std::forward<T>(source));
    }

    template <readable_error T>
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
     * \brief Invokes the action without any arguments, as the declared value-type of the source is `void`.
     * \details The declaration is intentionally used as-is, as the source may be read in a value-category, which was chosen by the library.
     */
    template <typename Source, std::invocable Action>
        requires std::is_void_v<value_t<Source>>
    [[nodiscard]]
    constexpr std::invoke_result_t<Action> invoke_with_value(Action&& action, [[maybe_unused]] std::remove_reference_t<Source>& source)
    {
        GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);
        return std::invoke(std::forward<Action>(action));
    }

    template <typename Action, typename Source>
    using value_invoke_result_t = decltype(invoke_with_value<Source>(std::declval<Action>(), std::declval<Source&>()));

    /**
     * \brief The type, in which the input is passed on, if it's already of the `Result` type.
     * \details Only a mutable rvalue input is forwarded, so that the next steps may move from it.
     * Every other input is copied, as the next steps would otherwise have to deal with a reference, from which they can not move.
     */
    template <typename Result, typename Source>
    using passed_on_t = std::conditional_t<
        std::same_as<Result&&, Source&&>,
        Result&&,
        Result>;

    template <typename Result, typename Source>
    concept constructible_from_input = std::same_as<Result, std::remove_cvref_t<Source>>
                                    && std::constructible_from<Result, Source>;

    /**
     * \brief Propagates the value-state of the source by passing it on, as `Result` is the same type.
     */
    template <observable Result, observable Source>
        requires constructible_from_input<Result, Source>
    [[nodiscard]]
    constexpr passed_on_t<Result, Source> propagate_value(std::remove_reference_t<Source>& source)
    {
        GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);
        return std::forward<Source>(source);
    }

    /**
     * \brief Propagates the value-state of the source, by constructing a new `Result` from its value.
     * \details Conversions between different types are intentionally never considered, as these may alter the value-state
     * (e.g., `std::expected<bool, E>` is constructible from `std::optional<bool>`, but doesn't receive the contained value).
     */
    template <observable Result, readable_value Source>
        requires(!constructible_from_input<Result, Source>)
             && std::same_as<value_t<Result>, value_t<Source>>
             && constructible_from_value<Result, value_result_t<Source>>
    [[nodiscard]]
    constexpr Result propagate_value(std::remove_reference_t<Source>& source)
    {
        return detail::construct_from_value<Result>(detail::forward_value<Source>(source));
    }

    /**
     * \brief Propagates the value-state of a source with `void` value-type, by constructing a new `Result` without a value.
     */
    template <observable Result, observable Source>
        requires(!constructible_from_input<Result, Source>)
             && std::is_void_v<value_t<Source>>
             && constructible_from_value<Result, void>
    [[nodiscard]]
    constexpr Result propagate_value([[maybe_unused]] std::remove_reference_t<Source>& source)
    {
        GIMO_ASSERT(detail::has_value(source), "Object must contain a value.", source);
        return detail::construct_from_value<Result>();
    }

    /**
     * \brief Determines whether the value-state of the `Source` can be propagated as `Result`.
     */
    template <typename Result, typename Source>
    concept value_propagatable_from = requires(std::remove_reference_t<Source>& source) {
        detail::propagate_value<Result, Source>(source);
    };

    /**
     * \brief The type yielded by `propagate_value`, i.e. either a forwarded rvalue of the source or a new `Result`.
     */
    template <observable Result, observable Source>
    using propagated_value_t = decltype(detail::propagate_value<Result, Source>(std::declval<std::remove_reference_t<Source>&>()));

    /**
     * \brief Propagates the null-state of the source by passing it on, as `Result` is the same type.
     */
    template <observable Result, observable Source>
        requires constructible_from_input<Result, Source>
    [[nodiscard]]
    constexpr passed_on_t<Result, Source> propagate_null(std::remove_reference_t<Source>& source)
    {
        GIMO_ASSERT(!detail::has_value(source), "Object must not contain a value.", source);
        return std::forward<Source>(source);
    }

    /**
     * \brief Propagates the null-state of a source with an error, by constructing a `Result` from that error.
     */
    template <observable Result, observable Source>
        requires(!constructible_from_input<Result, Source>)
             && readable_error<Source>
             && std::same_as<error_t<Result>, error_t<Source>>
             && constructible_from_error<Result, error_result_t<Source>>
    [[nodiscard]]
    constexpr Result propagate_null(std::remove_reference_t<Source>& source)
    {
        return detail::construct_from_error<Result>(detail::forward_error<Source>(source));
    }

    /**
     * \brief Propagates the null-state of a `nullable` source, by constructing an empty `Result`.
     */
    template <nullable Result, nullable Source>
        requires(!constructible_from_input<Result, Source>)
             && unqualified<Result>
    [[nodiscard]]
    constexpr Result propagate_null([[maybe_unused]] std::remove_reference_t<Source>& source)
    {
        GIMO_ASSERT(!detail::has_value(source), "Object must not contain a value.", source);
        return detail::construct_empty<Result>();
    }

    /**
     * \brief Determines whether the null-state of the `Source` can be propagated as `Result`.
     */
    template <typename Result, typename Source>
    concept null_propagatable_from = requires(std::remove_reference_t<Source>& source) {
        detail::propagate_null<Result, Source>(source);
    };

    /**
     * \brief The type yielded by `propagate_null`, i.e. either a forwarded rvalue of the source or a new `Result`.
     */
    template <observable Result, observable Source>
    using propagated_null_t = decltype(detail::propagate_null<Result, Source>(std::declval<std::remove_reference_t<Source>&>()));

    /**
     * \brief Determines the target observable of an algorithm as exactly the given type.
     */
    template <unqualified Target>
    struct explicit_target
    {
        template <typename...>
        using type = Target;
    };

    /**
     * \brief Placeholder for algorithms, which do not invoke any action.
     */
    struct no_action
    {
    };
}

#endif

/*** End of inlined file: common.hpp ***/

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo
{
    /**
     * \brief Monadic algorithms.
     * \defgroup ALGORITHM Algorithms
     */

    /**
     * \brief Describes what is known about the state of an observable, after it has been processed by an algorithm.
     * \ingroup ALGORITHM
     */
    enum class state
    {
        unknown = 0, //!< The next step has to check the state.
        value,       //!< The observable is guaranteed to hold a value.
        null         //!< The observable is guaranteed to be null (or to hold an error).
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

        template <typename Traits, typename Observable, typename Action>
        using value_path_t = decltype(Traits::on_value(std::declval<Action>(), std::declval<Observable>()));

        template <typename Traits, typename Observable, typename Action>
        using null_path_t = decltype(Traits::on_null(std::declval<Action>(), std::declval<Observable>()));

        template <typename Traits, typename Observable, typename Action>
        concept yields_same_type = std::same_as<
            std::remove_cvref_t<value_path_t<Traits, Observable, Action>>,
            std::remove_cvref_t<null_path_t<Traits, Observable, Action>>>;

        /**
         * \brief The type, which is received by the step after the given algorithm.
         */
        template <typename Traits, typename Observable, typename Action>
            requires yields_same_type<Traits, Observable, Action>
        using output_t = common_output_t<
            value_path_t<Traits, Observable, Action>,
            null_path_t<Traits, Observable, Action>>;

        /**
         * \brief Determines whether the given type can be the result of a pipeline, which is always returned by value.
         */
        template <typename T>
        concept returnable = std::is_void_v<T> || forwardable<T>;

        template <typename Traits, typename Observable, typename Action>
        concept yields_returnable = returnable<value_path_t<Traits, Observable, Action>>
                                 && returnable<null_path_t<Traits, Observable, Action>>;

        /**
         * \brief Determines whether the step after the given algorithm receives an observable.
         */
        template <typename Traits, typename Observable, typename Action>
        concept yields_observable = observable<output_t<Traits, Observable, Action>>;

        /**
         * \brief Verifies, whether the algorithm described by `Traits` can process the `Observable` at the given position of a pipeline.
         * \tparam final Whether the algorithm is the last step of the pipeline.
         * \tparam loud Whether a failed requirement shall be reported as hard error.
         * \return `true`, if all requirements are satisfied, `false` otherwise (only possible, if not `loud`).
         */
        template <typename Traits, observable Observable, typename Action, bool final, bool loud>
        [[nodiscard]]
        consteval bool verify_step()
        {
            if constexpr (!final && is_terminal_v<Traits>)
            {
                static_assert(dry_v<Traits, loud>, "A terminal algorithm must be the last step of a pipeline.");
                return false;
            }
            else if constexpr (!Traits::template verify<Observable, Action, loud>())
            {
                return false;
            }
            else if constexpr (!yields_same_type<Traits, Observable, Action>)
            {
                static_assert(dry_v<Traits, loud>, "Both paths of an algorithm must yield the same type (except for its value-category).");
                return false;
            }
            else if constexpr (!final && !yields_observable<Traits, Observable, Action>)
            {
                static_assert(dry_v<Traits, loud>, "An algorithm, which is followed by another step, must yield an observable.");
                return false;
            }
            else if constexpr (final && !yields_returnable<Traits, Observable, Action>)
            {
                static_assert(
                    dry_v<Traits, loud>,
                    "The last step of a pipeline must yield a forwardable result, as the pipeline returns it by value.");
                return false;
            }
            else
            {
                return true;
            }
        }

        // The following helpers continue with code, which is unreachable if the action always throws.
        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <state current, typename Observable, typename Next, typename... Steps>
        [[nodiscard]]
        constexpr auto invoke_next(Observable&& opt, Next&& next, Steps&&... steps)
        {
            if constexpr (current == state::value)
            {
                return std::forward<Next>(next).on_value(std::forward<Observable>(opt), std::forward<Steps>(steps)...);
            }
            else if constexpr (current == state::null)
            {
                return std::forward<Next>(next).on_null(std::forward<Observable>(opt), std::forward<Steps>(steps)...);
            }
            else
            {
                return std::invoke(std::forward<Next>(next), std::forward<Observable>(opt), std::forward<Steps>(steps)...);
            }
        }

        template <state path, typename Traits, typename Action, typename Observable, typename... Steps>
        constexpr auto execute_path(Action&& action, Observable&& opt, Steps&&... steps)
        {
            constexpr bool hasNext = 0u < sizeof...(Steps);

            if constexpr (!detail::verify_step<Traits, Observable, Action, !hasNext, true>())
            {
                return make_dummy<std::remove_cvref_t<Observable>>();
            }
            else if constexpr (hasNext)
            {
                using Output = output_t<Traits, Observable, Action>;

                if constexpr (path == state::value)
                {
                    return detail::invoke_next<state_after_value_v<Traits>>(
                        static_cast<Output>(Traits::on_value(std::forward<Action>(action), std::forward<Observable>(opt))),
                        std::forward<Steps>(steps)...);
                }
                else
                {
                    static_assert(path == state::null, "The path must be known.");

                    return detail::invoke_next<state_after_null_v<Traits>>(
                        static_cast<Output>(Traits::on_null(std::forward<Action>(action), std::forward<Observable>(opt))),
                        std::forward<Steps>(steps)...);
                }
            }
            else if constexpr (path == state::value)
            {
                return Traits::on_value(std::forward<Action>(action), std::forward<Observable>(opt));
            }
            else
            {
                static_assert(path == state::null, "The path must be known.");

                return Traits::on_null(std::forward<Action>(action), std::forward<Observable>(opt));
            }
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END

        template <typename Traits, typename Action, observable Observable, typename... Steps>
        constexpr auto test_and_execute(Action&& action, Observable&& opt, Steps&&... steps)
        {
            if (detail::has_value(opt))
            {
                return detail::execute_path<state::value, Traits>(
                    std::forward<Action>(action),
                    std::forward<Observable>(opt),
                    std::forward<Steps>(steps)...);
            }

            return detail::execute_path<state::null, Traits>(
                std::forward<Action>(action),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Observable, typename Traits, typename Action>
        concept applicable_to_impl = Traits::template verify<Observable, Action, false>();
    }

    /**
     * \brief Evaluates whether an `Observable` type is compatible with the specific `Algorithm`.
     * \tparam Observable The observable type.
     * \tparam Algorithm The monadic operation to be performed.
     */
    template <typename Observable, typename Algorithm>
    concept applicable_to = requires {
        requires detail::applicable_to_impl<
            Observable,
            typename std::remove_cvref_t<Algorithm>::traits_type,
            detail::const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>;
    };

    namespace detail
    {
        /**
         * \brief The type, which is received by the step after the specific `Algorithm`.
         */
        template <typename Observable, typename Algorithm>
        using step_output_t = output_t<
            typename std::remove_cvref_t<Algorithm>::traits_type,
            Observable,
            const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>>;

        /**
         * \brief Determines whether the specific `Algorithm` can process the `Observable` and may be followed by another step.
         */
        template <typename Observable, typename Algorithm>
        concept applicable_as_intermediate_step = requires {
            requires detail::verify_step<
                typename std::remove_cvref_t<Algorithm>::traits_type,
                Observable,
                const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>,
                false,
                false>();
        };

        /**
         * \brief Determines whether the specific `Algorithm` can process the `Observable` as the last step of a pipeline.
         */
        template <typename Observable, typename Algorithm>
        concept applicable_as_final_step = requires {
            requires detail::verify_step<
                typename std::remove_cvref_t<Algorithm>::traits_type,
                Observable,
                const_ref_like_t<Algorithm, typename std::remove_cvref_t<Algorithm>::action_type>,
                true,
                false>();
        };
    }

    /**
     * \brief The basic building block for every monadic operation.
     * \ingroup ALGORITHM
     * \tparam Traits The policy struct defining certain behavior.
     * \tparam Action The user-provided callable (e.g., lambda, function pointer).
     * \details
     * This class wraps a user-provided callable (`Action`) and associates it with specific behavior traits
     * that dictate how the action is applied to an observable input.
     *
     * The `Traits` only describe a single step; invoking the next one is up to this class. They must provide:
     * - `verify<Observable, Action, loud>()`: a `consteval` function returning whether the algorithm can process the (observable) input.
     * If `loud` is `true`, a failed requirement must be reported as hard error, explaining the reason.
     * - `on_value(action, observable)` and `on_null(action, observable)`: the actual behavior for each state.
     *
     * Both paths must yield the same type, but one may yield a reference to its input, while the other one yields a new object.
     * It's up to this class to keep that object alive and to determine the common type, which is received by the next step.
     * \warning The return-types of `on_value` and `on_null` should be explicitly specified (i.e. no placeholders like `auto`).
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
     * Likewise, every step, which is followed by another one, must yield an `observable`, as the next step requires one.
     */
    template <detail::unqualified Traits, detail::unqualified Action>
    class BasicAlgorithm
        : private detail::compressed<Action>
    {
        using storage_t = detail::compressed<Action>;

    public:
        using traits_type = Traits;
        using action_type = Action;

        template <typename... Args>
            requires std::constructible_from<Action, Args&&...>
        [[nodiscard]] //
        explicit constexpr BasicAlgorithm(Args&&... args) noexcept(std::is_nothrow_constructible_v<Action, Args&&...>)
            : storage_t{Action{std::forward<Args>(args)...}}
        {
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt, Steps&&... steps) &
        {
            return detail::test_and_execute<Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt, Steps&&... steps) const&
        {
            return detail::test_and_execute<Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt, Steps&&... steps) &&
        {
            return detail::test_and_execute<Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt, Steps&&... steps) const&&
        {
            return detail::test_and_execute<Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Observable&& opt, Steps&&... steps) &
        {
            GIMO_ASSERT(detail::has_value(opt), "Object must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Observable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(detail::has_value(opt), "Object must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Observable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(detail::has_value(opt), "Object must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_value(Observable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(detail::has_value(opt), "Object must contain a value.", opt);

            return detail::execute_path<state::value, Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Observable&& opt, Steps&&... steps) &
        {
            GIMO_ASSERT(!detail::has_value(opt), "Object must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Observable&& opt, Steps&&... steps) const&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Object must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Observable&& opt, Steps&&... steps) &&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Object must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <observable Observable, typename... Steps>
        [[nodiscard]]
        constexpr auto on_null(Observable&& opt, Steps&&... steps) const&&
        {
            GIMO_ASSERT(!detail::has_value(opt), "Object must not contain a value.", opt);

            return detail::execute_path<state::null, Traits>(
                std::move(*this).storage_t::get(),
                std::forward<Observable>(opt),
                std::forward<Steps>(steps)...);
        }
    };
}

#endif

/*** End of inlined file: BasicAlgorithm.hpp ***/


/*** Start of inlined file: step_storage.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_STEP_STORAGE_HPP
#define GIMO_DETAIL_STEP_STORAGE_HPP

#pragma once

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail
{
    template <std::size_t index, typename Step>
    using step_slot = compressed<Step, std::integral_constant<std::size_t, index>>;

    // msvc only respects the attribute on the declaration of the primary template, not on its specializations.
    template <typename Indices, typename... Steps>
    struct GIMO_DETAIL_EMPTY_BASES basic_step_storage;

    /**
     * \brief Stores the steps of a pipeline.
     * \details This is a minimal replacement for `std::tuple`, which is considerably more expensive to compile.
     */
    template <typename... Steps>
    using step_storage = basic_step_storage<std::index_sequence_for<Steps...>, Steps...>;

    template <std::size_t... indices, typename... Steps>
    struct GIMO_DETAIL_EMPTY_BASES basic_step_storage<std::index_sequence<indices...>, Steps...>
        : public step_slot<indices, Steps>...
    {
    };

    template <typename Storage, typename Fun, std::size_t... indices, typename... Steps>
    [[nodiscard]]
    constexpr decltype(auto) apply_impl(
        Storage&& storage,
        Fun&& fun,
        std::type_identity<basic_step_storage<std::index_sequence<indices...>, Steps...>> const /*tag*/)
    {
        return std::invoke(
            std::forward<Fun>(fun),
            std::forward<Storage>(storage).step_slot<indices, Steps>::get()...);
    }

    /**
     * \brief Invokes the function with all steps, which receive the const- and reference-qualification of the storage.
     * \note This should always be called qualified, as it's otherwise ambiguous with `std::apply`.
     */
    template <typename Storage, typename Fun>
    [[nodiscard]]
    constexpr decltype(auto) apply(Storage&& storage, Fun&& fun)
    {
        return detail::apply_impl(
            std::forward<Storage>(storage),
            std::forward<Fun>(fun),
            std::type_identity<std::remove_cvref_t<Storage>>{});
    }

    template <
        typename Prefix,
        typename Suffix,
        std::size_t... prefixIndices,
        typename... PrefixSteps,
        std::size_t... suffixIndices,
        typename... SuffixSteps>
    [[nodiscard]]
    constexpr step_storage<PrefixSteps..., SuffixSteps...> concat_impl(
        Prefix&& prefix,
        Suffix&& suffix,
        std::type_identity<basic_step_storage<std::index_sequence<prefixIndices...>, PrefixSteps...>> const /*tag*/,
        std::type_identity<basic_step_storage<std::index_sequence<suffixIndices...>, SuffixSteps...>> const /*tag*/)
    {
        return {
            {std::forward<Prefix>(prefix).step_slot<prefixIndices, PrefixSteps>::get()}...,
            {std::forward<Suffix>(suffix).step_slot<suffixIndices, SuffixSteps>::get()}...,
        };
    }

    /**
     * \brief Creates a new storage, containing the steps of `prefix` followed by the steps of `suffix`.
     */
    template <typename Prefix, typename Suffix>
    [[nodiscard]]
    constexpr auto concat(Prefix&& prefix, Suffix&& suffix)
    {
        return detail::concat_impl(
            std::forward<Prefix>(prefix),
            std::forward<Suffix>(suffix),
            std::type_identity<std::remove_cvref_t<Prefix>>{},
            std::type_identity<std::remove_cvref_t<Suffix>>{});
    }
}

#endif

/*** End of inlined file: step_storage.hpp ***/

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
        template <typename Observable, typename ConstRefSource, typename... Steps>
        struct is_processable_by_impl
            : public std::bool_constant<0u == sizeof...(Steps)>
        {
        };

        template <typename Observable, typename ConstRefSource, typename Last>
            requires applicable_as_final_step<Observable, const_ref_like_t<ConstRefSource, Last>>
        struct is_processable_by_impl<Observable, ConstRefSource, Last>
            : public std::true_type
        {
        };

        template <typename Observable, typename ConstRefSource, typename First, typename Next, typename... Rest>
            requires applicable_as_intermediate_step<Observable, const_ref_like_t<ConstRefSource, First>>
        struct is_processable_by_impl<Observable, ConstRefSource, First, Next, Rest...>
            : public is_processable_by_impl<
                  step_output_t<Observable, const_ref_like_t<ConstRefSource, First>>,
                  ConstRefSource,
                  Next,
                  Rest...>
        {
        };

        template <typename Observable, typename Pipeline, typename StepList = std::remove_cvref_t<Pipeline>>
        struct is_processable_by;

        template <typename Observable, typename ConstRefSource, typename... Steps>
        struct is_processable_by<Observable, ConstRefSource, Pipeline<Steps...>>
            : public is_processable_by_impl<Observable, ConstRefSource, Steps...>
        {
        };
    }

    /**
     * \brief Evaluates whether a `Observable` type can be processed by the entire pipeline.
     * \tparam Observable The observable type.
     * \tparam Pipeline A `Pipeline` specialization.
     */
    template <typename Observable, typename Pipeline>
    concept processable_by = observable<Observable>
                          && pipeline<Pipeline>
                          && detail::is_processable_by<Observable, Pipeline>::value;

    namespace detail
    {
        struct apply_fn;
        struct make_pipeline_fn;
    }

    /**
     * \brief A composite object representing a sequence of monadic operations.
     * \tparam Steps The sequence of algorithm types contained in this pipeline.
     * \details
     * Pipelines are created by chaining algorithms (like `and_map` or `and_then`) and are executed by `gimo::apply`.
     *
     * A pipeline is also an invocable object, which accepts exactly those observables it can process (see `gimo::processable_by`).
     * Thus, it can be used like any other function object (e.g. as an action of another pipeline).
     * \note Prefer `gimo::apply` for the direct execution, as it explains why an input can not be processed.
     * \details
     *
     * The result of a pipeline is always returned by value.
     * In between, each step passes its output on to the next one. As both paths of a step must yield the same type
     * (apart from its value-category), the next step always receives that type.
     */
    template <typename... Steps>
    class Pipeline
    {
        template <typename... Others>
        friend class Pipeline;

        friend struct detail::apply_fn;
        friend struct detail::make_pipeline_fn;

    public:
        /**
         * \brief Executes the pipeline with the given input.
         * \tparam Observable The input type.
         * \param opt The input value to process.
         * \return The result of the pipeline execution.
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) &
        {
            return execute(*this, std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline const&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) const&
        {
            return execute(*this, std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline&&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) &&
        {
            return execute(std::move(*this), std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline const&&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) const&&
        {
            return execute(std::move(*this), std::forward<Observable>(opt));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) const&
        {
            return append<Pipeline const&, SuffixSteps...>(*this, std::move(suffix.m_steps));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) &&
        {
            return append<Pipeline, SuffixSteps...>(std::move(*this), std::move(suffix.m_steps));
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
         * \brief Appends the right-hand-side pipeline to the end of the left-hand-side pipeline.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline&& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return std::move(prefix).append(std::move(suffix));
        }

    private:
        using storage_t = detail::step_storage<Steps...>;

        GIMO_DETAIL_NO_UNIQUE_ADDRESS storage_t m_steps;

        [[nodiscard]]
        explicit constexpr Pipeline(storage_t steps)
            : m_steps{std::move(steps)}
        {
        }

        // Does intentionally not require `processable_by`, so that the diagnostics become visible.
        template <typename Self, typename Observable>
        [[nodiscard]]
        static constexpr auto execute(Self&& self, Observable&& opt)
        {
            return detail::apply(
                std::forward<Self>(self).m_steps,
                [&]<typename First, typename... Others>(First&& first, Others&&... steps) {
                    return std::forward<First>(first)(
                        std::forward<Observable>(opt),
                        std::forward<Others>(steps)...);
                });
        }

        template <typename Self, typename... SuffixSteps>
        [[nodiscard]]
        static constexpr auto append(Self&& self, detail::step_storage<SuffixSteps...>&& suffixSteps)
        {
            using Appended = Pipeline<Steps..., SuffixSteps...>;

            return Appended{
                detail::concat(std::forward<Self>(self).m_steps, std::move(suffixSteps))};
        }
    };

    namespace detail
    {
        struct make_pipeline_fn
        {
            template <typename Step>
            [[nodiscard]]
            static constexpr Pipeline<Step> make(Step&& step)
            {
                return Pipeline<Step>{step_storage<Step>{{std::move(step)}}};
            }
        };
    }

    /**
     * \brief Creates a pipeline, which consists of the given step.
     * \relates Pipeline
     * \tparam Traits The policy struct, describing the behavior of the algorithm.
     * \tparam Action The action type.
     * \param step The algorithm instance.
     * \return A pipeline containing just the given step.
     * \details
     * This is the entry point for custom algorithms (see `gimo::BasicAlgorithm` for the requirements on the `Traits`).
     * The result can be composed with any other pipeline via `operator|`.
     */
    template <typename Traits, typename Action>
    [[nodiscard]]
    constexpr Pipeline<BasicAlgorithm<Traits, Action>> make_pipeline(BasicAlgorithm<Traits, Action> step)
    {
        return detail::make_pipeline_fn::make(std::move(step));
    }

    namespace detail
    {
        struct apply_fn
        {
            template <observable Observable, pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Observable&& opt, Pipeline&& steps) const
            {
                return std::remove_cvref_t<Pipeline>::execute(std::forward<Pipeline>(steps), std::forward<Observable>(opt));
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
     * \brief Function object, which applies an observable input on a pipeline.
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
     * \brief Applies an observable input on a pipeline.
     * \relates Pipeline
     * \tparam Observable The input type.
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
    template <observable Observable, pipeline Pipeline>
    [[nodiscard]]
    constexpr auto operator>>=(Observable&& opt, Pipeline&& steps)
    {
        return apply(std::forward<Observable>(opt), std::forward<Pipeline>(steps));
    }
}

#endif

/*** End of inlined file: Pipeline.hpp ***/


/*** Start of inlined file: and_forward.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_FORWARD_HPP
#define GIMO_ALGORITHM_AND_FORWARD_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_forward
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_forward algorithm requires an observable with a non-void value-type.");
                return false;
            }
            else if constexpr (!requires { requires std::invocable<Action, value_result_t<Observable>>; })
            {
                static_assert(dry_v<Observable, loud>, "The and_forward algorithm requires an action invocable with the observable's value.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        static constexpr void on_value(Action&& action, Observable&& opt)
        {
            std::invoke(
                std::forward<Action>(action),
                detail::forward_value<Observable>(opt));
        }

        template <typename Action, observable Observable>
        static constexpr void on_null(Action&& /*action*/, Observable&& /*opt*/)
        {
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
     * As there is nothing to forward, observables with a `void` value-type (e.g., status-likes) are not supported.
     * \note To just react to the value-state, use `and_tap`.
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_forward(Action&& action)
    {
        using Algorithm = detail::and_forward_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: and_forward.hpp ***/


/*** Start of inlined file: and_map.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_HPP
#define GIMO_ALGORITHM_AND_MAP_HPP

#pragma once

#include <type_traits>
#include <utility>

namespace gimo::detail::and_map
{
    template <typename Observable, typename Action>
    using result_t = rebind_value_t<
        Observable,
        value_invoke_result_t<Action, Observable>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename value_invoke_result_t<Action, Observable>; })
            {
                static_assert(dry_v<Observable, loud>, "The and_map algorithm requires an action invocable with the observable's value.");
                return false;
            }
            else if constexpr (std::is_void_v<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_map algorithm requires an action returning a value. Use and_tap for side effects.");
                return false;
            }
            else if constexpr (!forwardable<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!rebindable_value_to<Observable, value_invoke_result_t<Action, Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires an observable whose value-type can be rebound. Use and_map_as to choose the resulting observable explicitly.");
                return false;
            }
            else if constexpr (!null_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map algorithm requires a rebound observable, into which the input's null-state can be propagated.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable, Action> on_value(Action&& action, Observable&& opt)
        {
            return detail::construct_from_value<result_t<Observable, Action>>(
                detail::invoke_with_value<Observable>(std::forward<Action>(action), opt));
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_null_t<result_t<Observable, Action>, Observable> on_null(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_null<result_t<Observable, Action>, Observable>(opt);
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
     * \brief Creates a pipeline step that transforms the value.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation (nullary, if the input's value-type is `void`).
     * \return A Pipeline step containing the `and_map` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the value of the input.
     * The result of this invocation becomes the value of a new observable of the rebound type (see `gimo::rebind_value_t`).
     * - **On Null**: Propagates the null-state (or error) immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`,
     * while the return-type without any cv- and reference-qualifiers will become the value-type of the result.
     * The result always owns its value: a returned reference is just forwarded into the new value.
     * \snippet and_map.cpp map value
     *
     * Multiple steps can be chained; the null-check is then performed only once.
     * \snippet and_map.cpp chain maps
     * \see https://en.wikipedia.org/wiki/Map_(higher-order_function)
     *
     * \note This algorithm is known as `transform` in the C++ standard library (e.g., `std::optional::transform`).
     * In contrast to `std::optional::transform` since C++26, a returned reference never leads to an observable, which just refers to a value.
     * If that is desired, use `and_then` and let the `action` choose the resulting observable explicitly.
     * \note The input's type must support value-type rebinding (see `gimo::traits::rebind_value` and `gimo::rebindable_value_to`).
     * Additionally, the input's null-state must be propagatable to the rebound type:
     * a rebound `nullable` is created from its null, a rebound `fallible` from the input's error (see `gimo::constructible_from_error`).
     *
     * Pointer-like types (e.g., raw-pointers, `std::unique_ptr` and `std::shared_ptr`) do intentionally not support this,
     * as storing the transformed value would require a hidden allocation.
     * Use `and_map_as` for such inputs and choose the resulting observable explicitly (e.g., `std::optional`).
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#ownership)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_map(Action&& action)
    {
        using Algorithm = detail::and_map_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: and_map.hpp ***/


/*** Start of inlined file: and_map_as.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_AS_HPP
#define GIMO_ALGORITHM_AND_MAP_AS_HPP

#pragma once

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_map_as
{
    /**
     * \brief Determines the target observable of an algorithm by instantiating the given template.
     * \details For fallible inputs, the template also receives the error-type of the input, if it accepts one.
     */
    template <template <typename...> typename Target>
    struct template_target
    {
        // Fallibles prefer the second overload, but also end up here, if the template doesn't accept the error-type
        // (e.g., an alias with a fixed error-type).
        template <observable Input, forwardable Value>
        static decltype(detail::instantiate_template<Target, std::remove_cvref_t<Value>>()) select();

        template <fallible Input, forwardable Value>
        static decltype(detail::instantiate_template<Target, std::remove_cvref_t<Value>, error_t<Input>>()) select();

        template <typename Input, typename Value>
        using type = decltype(select<Input, Value>());
    };

    /**
     * \tparam Target Determines the resulting observable (see `template_target` and `explicit_target`).
     */
    template <typename Target>
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <typename Observable, typename Action>
        using result_t = typename Target::template type<Observable, value_invoke_result_t<Action, Observable>>;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename value_invoke_result_t<Action, Observable>; })
            {
                static_assert(dry_v<Observable, loud>, "The and_map_as algorithm requires an action invocable with the observable's value.");
                return false;
            }
            else if constexpr (std::is_void_v<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_map_as algorithm requires an action returning a value. Use and_tap for side effects.");
                return false;
            }
            else if constexpr (!requires { typename result_t<Observable, Action>; })
            {
                if constexpr (!forwardable<value_invoke_result_t<Action, Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_map_as algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_map_as algorithm requires a target template, "
                        "which accepts the type of the action's result (and the input's error-type, if it's a fallible).");
                }

                return false;
            }
            else
            {
                return verify_target<Observable, value_invoke_result_t<Action, Observable>, result_t<Observable, Action>, loud>();
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable, Action> on_value(Action&& action, Observable&& opt)
        {
            return detail::construct_from_value<result_t<Observable, Action>>(
                detail::invoke_with_value<Observable>(std::forward<Action>(action), opt));
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_null_t<result_t<Observable, Action>, Observable> on_null(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_null<result_t<Observable, Action>, Observable>(opt);
        }

    private:
        template <typename Observable, typename Value, typename Result, bool loud>
        [[nodiscard]]
        static consteval bool verify_target()
        {
            if constexpr (!observable<Result> //
                          || nullable<Observable> != nullable<Result>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map_as algorithm requires a target, which is an observable of the same kind as the input (nullable or fallible).");
                return false;
            }
            else if constexpr (!std::constructible_from<value_t<Result>, Value>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_map_as algorithm requires a target, whose value-type is constructible from the action's result.");
                return false;
            }
            else if constexpr (!constructible_from_value<Result, value_t<Result>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_map_as algorithm requires a target, which can be created from a value.");
                return false;
            }
            else if constexpr (!null_propagatable_from<Result, Observable>)
            {
                if constexpr (fallible<Observable> && !std::same_as<error_t<Result>, error_t<Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_map_as algorithm requires a target with the same error-type as the input. Use or_map_error to change it.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_map_as algorithm requires a target, into which the input's null-state can be propagated.");
                }

                return false;
            }
            else
            {
                return true;
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Target, typename Action>
        using and_map_as_t = BasicAlgorithm<and_map_as::traits<Target>, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the value and stores it in an observable of the specified template.
     * \ingroup ALGORITHM
     * \tparam Target The template of the resulting observable (e.g., `std::optional`).
     * \tparam Action The action type.
     * \param action A unary operation (nullary, if the input's value-type is `void`).
     * \return A Pipeline step containing the `and_map_as` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the value of the input.
     * The result of this invocation becomes the value of the resulting observable.
     * - **On Null**: Propagates the null-state (or error) immediately (i.e., `action` is not executed).
     *
     * The `action`'s return-type without any cv- and reference-qualifiers becomes the value-type of the result.
     * If the input is a `fallible`, its error-type becomes the second template argument, if the template accepts one.
     * \snippet and_map_as.cpp map into template
     *
     * In contrast to `and_map`, the input's type is not required to support value-type rebinding.
     *
     * The target must be of the same kind as the input (i.e. a `nullable` for a `nullable` and a `fallible` for a `fallible`)
     * and must be constructible from a value (see `gimo::constructible_from_value`).
     *
     * \note If the `action` can fail, use `and_then` instead. For side effects only (e.g., logging), use `and_tap`.
     */
    template <template <typename...> typename Target, typename Action>
    [[nodiscard]]
    constexpr auto and_map_as(Action&& action)
    {
        using Algorithm = detail::and_map_as_t<detail::and_map_as::template_target<Target>, Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }

    /**
     * \brief Creates a pipeline step that transforms the value and stores it in an observable of exactly the specified type.
     * \ingroup ALGORITHM
     * \tparam Target The type of the resulting observable (e.g., `std::optional<int>`).
     * \tparam Action The action type.
     * \param action A unary operation (nullary, if the input's value-type is `void`).
     * \return A Pipeline step containing the `and_map_as` algorithm.
     * \details
     * This behaves like the overload for templates, but the value of the resulting observable is constructed from the `action`'s result.
     * Hence, the value-type must be constructible from it, which includes `explicit` constructors.
     * \snippet and_map_as.cpp map into type
     *
     * The error-type is never changed: a `fallible` target must have the **exact same** error-type as the input.
     *
     * \warning If the value-type just refers to another object (e.g., `std::string_view`), the `action` must not return a temporary.
     */
    template <detail::unqualified Target, typename Action>
    [[nodiscard]]
    constexpr auto and_map_as(Action&& action)
    {
        using Algorithm = detail::and_map_as_t<detail::explicit_target<Target>, Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: and_map_as.hpp ***/


/*** Start of inlined file: and_tap.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_TAP_HPP
#define GIMO_ALGORITHM_AND_TAP_HPP

#pragma once

#include <type_traits>
#include <utility>

namespace gimo::detail::and_tap
{
    template <typename Observable>
    using const_ref_t = std::remove_cvref_t<Observable> const&;

    template <typename Observable, typename Action>
    using result_t = value_invoke_result_t<Action, const_ref_t<Observable>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename result_t<Observable, Action>; })
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_tap algorithm requires an action invocable with the observable's value, as read from a const lvalue.");
                return false;
            }
            else if constexpr (!std::is_void_v<result_t<Observable, Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_tap algorithm requires an action returning void. Use and_map or and_then for transformation.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_value(Action&& action, Observable&& opt)
        {
            detail::invoke_with_value<const_ref_t<Observable>>(std::forward<Action>(action), opt);
            return std::forward<Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_null(Action&& /*action*/, Observable&& opt) noexcept
        {
            return std::forward<Observable>(opt);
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
     * The result of that access is passed to the `action` as-is, as the observable knows best, how its value shall be provided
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
     * \snippet and_tap.cpp observe value
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_tap(Action&& action)
    {
        using Algorithm = detail::and_tap_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: and_tap.hpp ***/


/*** Start of inlined file: and_then.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_THEN_HPP
#define GIMO_ALGORITHM_AND_THEN_HPP

#pragma once

#include <concepts>
#include <type_traits>
#include <utility>

namespace gimo::detail::and_then
{
    template <typename Observable, typename Action>
    using result_t = std::remove_cvref_t<value_invoke_result_t<Action, Observable>>;

    struct traits
    {
        static constexpr state state_after_value = state::unknown;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename result_t<Observable, Action>; })
            {
                static_assert(dry_v<Observable, loud>, "The and_then algorithm requires an action invocable with the observable's value.");
                return false;
            }
            else if constexpr (std::is_void_v<result_t<Observable, Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_then algorithm requires an action returning an observable. Use and_tap for side effects.");
                return false;
            }
            else if constexpr (!observable<result_t<Observable, Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The and_then algorithm requires an action returning an observable.");
                return false;
            }
            else if constexpr (!forwardable<value_invoke_result_t<Action, Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The and_then algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!null_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                using Result = result_t<Observable, Action>;
                if constexpr (nullable<Observable> && !nullable<Result>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_then algorithm requires an action returning a nullable, when applied on a nullable.");
                }
                else if constexpr (fallible<Observable> && !fallible<Result>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_then algorithm requires an action returning a fallible, when applied on a fallible.");
                }
                else if constexpr (fallible<Observable> && !std::same_as<error_t<Result>, error_t<Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_then algorithm requires an action returning a fallible with the same error-type. Use or_map_error to change it.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The and_then algorithm requires an action returning a type, into which the input's null-state can be propagated.");
                }

                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable, Action> on_value(Action&& action, Observable&& opt)
        {
            return detail::invoke_with_value<Observable>(std::forward<Action>(action), opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_null_t<result_t<Observable, Action>, Observable> on_null(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_null<result_t<Observable, Action>, Observable>(opt);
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
     * \brief Creates a pipeline step that continues with the observable returned by the specified action.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning an observable (nullary, if the input's value-type is `void`).
     * \return A Pipeline step containing the `and_then` algorithm.
     * \details
     * - **On Value**: Invokes the `action` with the value of the input and yields its result.
     * - **On Null**: Propagates the null-state (or error) immediately (i.e., `action` is not executed).
     *
     * Let `T` be the (possibly cv-qualified) reference to the value extracted from the input.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * or without any arguments, if the value-type is `void`.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers, which must be an `observable`.
     * A returned reference is just forwarded into the new observable.
     * It's neither required to have the same value-type as the input, nor to be the same type of observable.
     * \snippet and_then.cpp chain fallible operations
     *
     * This is especially useful for pointer-like inputs, as they are not supported by `and_map`.
     * \snippet and_then.cpp choose the nullable
     *
     * To propagate the null-state, the returned type must be of the same kind as the input:
     * - a `nullable`, if the input is a `nullable`. It's then created from its null.
     * - a `fallible` with the **exact same** error-type, which is constructible from the input's error
     * (see `gimo::constructible_from_error`), if the input is a `fallible`.
     *
     * \note `and_then` is meant for altering the value; use `or_map_error` beforehand to change the error-type.
     * \note If the `action` can not fail, use `and_map` or `and_map_as` instead. For side effects only (e.g., logging), use `and_tap`.
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#mixing)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto and_then(Action&& action)
    {
        using Algorithm = detail::and_then_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: and_then.hpp ***/


/*** Start of inlined file: drop_error_as.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_ERROR_AS_HPP
#define GIMO_ALGORITHM_DROP_ERROR_AS_HPP

#pragma once

#include <concepts>
#include <type_traits>

namespace gimo::detail::drop_error_as
{
    /**
     * \brief Determines the target observable by instantiating the given template with the input's value-type.
     */
    template <template <typename...> typename Target>
    struct template_target
    {
        template <fallible Input>
        using type = decltype(detail::instantiate_template<Target, value_t<Input>>());
    };

    /**
     * \tparam Target Determines the resulting observable (see `template_target` and `explicit_target`).
     */
    template <typename Target>
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <typename Fallible>
        using result_t = typename Target::template type<Fallible>;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_error_as algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_error_as algorithm requires an input, which has a value-type.");
                return false;
            }
            else if constexpr (!requires { typename result_t<Observable>; })
            {
                static_assert(dry_v<Observable, loud>, "The drop_error_as algorithm requires a target template, which accepts the input's value-type.");
                return false;
            }
            else if constexpr (!nullable<result_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_error_as algorithm requires a target, which is a nullable.");
                return false;
            }
            else if constexpr (!std::same_as<value_t<result_t<Observable>>, value_t<Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The drop_error_as algorithm requires a target with the same value-type as the input. Use and_map to change it.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Observable>, Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_error_as algorithm requires a target, into which the input's value can be propagated.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Fallible>, Fallible> on_value(Action&& /*action*/, Fallible&& closure)
        {
            return detail::propagate_value<result_t<Fallible>, Fallible>(closure);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible> on_null(Action&& /*action*/, Fallible&& /*closure*/)
        {
            return detail::construct_empty<result_t<Fallible>>();
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Target>
        using drop_error_as_t = BasicAlgorithm<drop_error_as::traits<Target>, no_action>;
    }

    /**
     * \brief Creates a pipeline step that drops the error of a fallible and stores its value in a nullable of the specified template.
     * \ingroup ALGORITHM
     * \tparam Target The template of the resulting nullable (e.g., `std::optional`).
     * \return A Pipeline step containing the `drop_error_as` algorithm.
     * \details
     * - **On Value**: Propagates the value into the resulting nullable.
     * - **On Error**: Discards the error; the resulting nullable is null.
     *
     * The template is instantiated with the input's value-type.
     * \snippet drop_error_as.cpp drop into template
     *
     * The target must be a `nullable`, which is constructible from the input's value (see `gimo::constructible_from_value`).
     * Fallibles without a value-type (e.g., `std::error_code`) are not supported, as a nullable always has one.
     *
     * \note To handle the error before it's dropped (e.g., logging), use `or_tap_error` beforehand.
     */
    template <template <typename...> typename Target>
    [[nodiscard]]
    constexpr auto drop_error_as()
    {
        using Algorithm = detail::drop_error_as_t<detail::drop_error_as::template_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }

    /**
     * \brief Creates a pipeline step that drops the error of a fallible and stores its value in a nullable of exactly the specified type.
     * \ingroup ALGORITHM
     * \tparam Target The type of the resulting nullable (e.g., `std::optional<int>`).
     * \return A Pipeline step containing the `drop_error_as` algorithm.
     * \details
     * This behaves like the overload for templates.
     * The value-type is never changed: the target must have the **exact same** value-type as the input.
     * \snippet drop_error_as.cpp drop into type
     */
    template <detail::unqualified Target>
    [[nodiscard]]
    constexpr auto drop_error_as()
    {
        using Algorithm = detail::drop_error_as_t<detail::explicit_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }
}

#endif

/*** End of inlined file: drop_error_as.hpp ***/


/*** Start of inlined file: drop_value.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_VALUE_HPP
#define GIMO_ALGORITHM_DROP_VALUE_HPP

#pragma once


/*** Start of inlined file: drop_value_as.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_VALUE_AS_HPP
#define GIMO_ALGORITHM_DROP_VALUE_AS_HPP

#pragma once

#include <concepts>
#include <type_traits>

namespace gimo::detail::drop_value_as
{
    /**
     * \brief Determines the target observable by instantiating the given template with `void` and the input's error-type.
     */
    template <template <typename...> typename Target>
    struct template_target
    {
        template <fallible Input>
        using type = decltype(detail::instantiate_template<Target, void, error_t<Input>>());
    };

    /**
     * \tparam Target Determines the resulting observable (see `template_target` and `explicit_target`).
     */
    template <typename Target>
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <typename Fallible>
        using result_t = typename Target::template type<Fallible>;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires an input, which has a value-type. Use rewrap_as to just change the fallible.");
                return false;
            }
            else if constexpr (!requires { typename result_t<Observable>; })
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a target template, which accepts void and the input's error-type.");
                return false;
            }
            else if constexpr (!requires {
                                   requires fallible<result_t<Observable>>
                                                && std::is_void_v<value_t<result_t<Observable>>>;
                               })
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a target, which is a fallible without a value-type.");
                return false;
            }
            else if constexpr (!constructible_from_value<result_t<Observable>, void>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a target, which can be created without a value.");
                return false;
            }
            else if constexpr (!std::same_as<error_t<result_t<Observable>>, error_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a target with the same error-type as the input. Use or_map_error to change it.");
                return false;
            }
            else if constexpr (!null_propagatable_from<result_t<Observable>, Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value_as algorithm requires a target, into which the input's error can be propagated.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible> on_value(Action&& /*action*/, Fallible&& /*closure*/)
        {
            return detail::construct_from_value<result_t<Fallible>>();
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_null_t<result_t<Fallible>, Fallible> on_null(Action&& /*action*/, Fallible&& closure)
        {
            return detail::propagate_null<result_t<Fallible>, Fallible>(closure);
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Target>
        using drop_value_as_t = BasicAlgorithm<drop_value_as::traits<Target>, no_action>;
    }

    /**
     * \brief Creates a pipeline step that drops the value of a fallible and stores its error in a fallible of the specified template.
     * \ingroup ALGORITHM
     * \tparam Target The template of the resulting fallible (e.g., `std::expected`).
     * \return A Pipeline step containing the `drop_value_as` algorithm.
     * \details
     * - **On Value**: Discards the value; the resulting fallible still denotes success.
     * - **On Error**: Propagates the error into the resulting fallible.
     *
     * The template is instantiated with `void` and the input's error-type.
     * \snippet drop_value_as.cpp drop into template
     *
     * The target must be a `fallible` without a value-type, which is constructible from the input's error (see `gimo::constructible_from_error`).
     *
     * \note To process the value before it's dropped, use `and_tap` beforehand.
     * \note If the input's type supports value-type rebinding, `drop_value` determines the target on its own.
     */
    template <template <typename...> typename Target>
    [[nodiscard]]
    constexpr auto drop_value_as()
    {
        using Algorithm = detail::drop_value_as_t<detail::drop_value_as::template_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }

    /**
     * \brief Creates a pipeline step that drops the value of a fallible and stores its error in a fallible of exactly the specified type.
     * \ingroup ALGORITHM
     * \tparam Target The type of the resulting fallible (e.g., `std::error_code`).
     * \return A Pipeline step containing the `drop_value_as` algorithm.
     * \details
     * This behaves like the overload for templates.
     * The error-type is never changed: the target must have the **exact same** error-type as the input.
     * \snippet drop_value_as.cpp drop into type
     */
    template <detail::unqualified Target>
    [[nodiscard]]
    constexpr auto drop_value_as()
    {
        using Algorithm = detail::drop_value_as_t<detail::explicit_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }
}

#endif

/*** End of inlined file: drop_value_as.hpp ***/

#include <type_traits>

namespace gimo::detail::drop_value
{
    /**
     * \brief Determines the target observable by rebinding the input's value-type to `void`.
     */
    struct rebind_target
    {
        template <fallible Input>
        using type = rebind_value_t<Input, void>;
    };

    struct traits
        : public drop_value_as::traits<rebind_target>
    {
        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The drop_value algorithm requires an input, which has a value-type.");
                return false;
            }
            else if constexpr (!requires { requires rebound_value<rebind_value_t<Observable, void>, void>; })
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The drop_value algorithm requires a fallible whose value-type can be rebound to void. Use drop_value_as to choose the resulting fallible explicitly.");
                return false;
            }
            else if constexpr (!null_propagatable_from<rebind_value_t<Observable, void>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The drop_value algorithm requires the input's error to be propagatable to the rebound fallible.");
                return false;
            }
            else
            {
                return true;
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        using drop_value_t = BasicAlgorithm<drop_value::traits, no_action>;
    }

    /**
     * \brief Creates a pipeline step that drops the value of a fallible.
     * \ingroup ALGORITHM
     * \return A Pipeline step containing the `drop_value` algorithm.
     * \details
     * - **On Value**: Discards the value; the result still denotes success.
     * - **On Error**: Propagates the error.
     *
     * The result is the input's type with its value-type rebound to `void` (see `gimo::rebind_value_t`).
     * \snippet drop_value.cpp drop value
     *
     * \note To process the value before it's dropped, use `and_tap` beforehand.
     * \note If the input's type doesn't support value-type rebinding or another fallible is desired, use `drop_value_as`.
     */
    [[nodiscard]]
    constexpr auto drop_value()
    {
        return gimo::make_pipeline(detail::drop_value_t{});
    }
}

#endif

/*** End of inlined file: drop_value.hpp ***/


/*** Start of inlined file: or_else.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_HPP
#define GIMO_ALGORITHM_OR_ELSE_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else
{
    template <typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else algorithm requires an action invocable without any arguments. To receive the error of a fallible, use or_else_error.");
                return false;
            }
            else if constexpr (std::is_void_v<result_t<Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else algorithm requires an action returning an observable. Use or_tap for side effects.");
                return false;
            }
            else if constexpr (!observable<result_t<Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else algorithm requires an action returning an observable.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Action>, Observable>)
            {
                using Result = result_t<Action>;
                if constexpr (!std::same_as<value_t<Result>, value_t<Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else algorithm requires an action returning an observable with the same value-type.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else algorithm requires the input's value to be propagatable to the returned observable.");
                }

                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Action>, Observable> on_value(Action&& /*action*/, Observable&& opt)
        {
            return detail::propagate_value<result_t<Action>, Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Action> on_null(Action&& action, Observable&& /*opt*/)
        {
            return std::invoke(std::forward<Action>(action));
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
     * - the **exact same** type as the input
     * - a **different** `observable` type, whose value-type is the same as the input's
     * (e.g., `std::shared_ptr<int>` may be recovered by `std::optional<int>`, but not by `std::optional<long>`).
     *
     * \snippet or_else.cpp recover with fallback
     *
     * The `action` is always nullary, even for `fallible` inputs, whose error is then simply not queried.
     * \note Use `or_else_error` to receive the error of a fallible.
     * \details
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new observable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap` instead.
     * \details
     * On the value path, the input's value-state is propagated to the resulting type:
     * - If both types are the same and the result can be constructed from the input, the input is passed on.
     * - Otherwise, the result is created from the input's value (see `gimo::constructible_from_value`).
     * For a `void` value-type, the result is created without any value.
     *
     * E.g., an lvalue `std::unique_ptr<int>` can not be recovered by another `std::unique_ptr<int>`,
     * as it can neither be copied nor be created from a value, but by a `std::optional<int>`, which receives a copy of the contained `int`.
     * \snippet or_else.cpp recover with different nullable
     *
     * This also enables promoting a nullable to an expected-like: on null, the `action` may either recover with a fallback value
     * or explain the absence with an error.
     * \snippet or_else.cpp promote to expected
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#mixing)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else(Action&& action)
    {
        using Algorithm = detail::or_else_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_else.hpp ***/


/*** Start of inlined file: or_else_error.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_ELSE_ERROR_HPP
#define GIMO_ALGORITHM_OR_ELSE_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_else_error
{
    template <typename Fallible, typename Action>
    using result_t = std::remove_cvref_t<std::invoke_result_t<Action, error_result_t<Fallible>>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::unknown;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else_error algorithm requires a fallible input. Use or_else for nullables.");
                return false;
            }
            else if constexpr (!std::invocable<Action, error_result_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else_error algorithm requires an action invocable with the fallible's error.");
                return false;
            }
            else if constexpr (std::is_void_v<result_t<Observable, Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else_error algorithm requires an action returning an observable. Use or_tap_error for side effects.");
                return false;
            }
            else if constexpr (!observable<result_t<Observable, Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_else_error algorithm requires an action returning an observable.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_else_error algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                using Result = result_t<Observable, Action>;
                if constexpr (!std::same_as<value_t<Result>, value_t<Observable>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else_error algorithm requires an action returning an observable with the same value-type.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_else_error algorithm requires the input's value to be propagatable to the returned observable.");
                }

                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Fallible, Action>, Fallible> on_value(Action&& /*action*/, Fallible&& fallible)
        {
            return detail::propagate_value<result_t<Fallible, Action>, Fallible>(fallible);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible, Action> on_null(Action&& action, Fallible&& fallible)
        {
            return std::invoke(
                std::forward<Action>(action),
                detail::forward_error<Fallible>(fallible));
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
     * \brief Creates a pipeline step that handles the error case of a fallible, based on its error.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation receiving the error.
     * \return A Pipeline step containing the `or_else_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error and yields its result.
     *
     * \note This algorithm is only applicable on `fallible` inputs; use `or_else` for nullables
     * or when the error is not of interest.
     * \details
     * The error is forwarded with the input's value-category, i.e. the `action` may move the error from an rvalue input.
     *
     * `or_else_error` is meant for recovery, not for transformation; hence the `action` must return one of the following:
     * - the **exact same** type as the input
     * - a **different** `observable` type, whose value-type is the same as the input's.
     * This may also be a fallible with a different error-type.
     *
     * The resulting type is the `action`'s return-type without any cv- and reference-qualifiers;
     * a returned reference is just forwarded into the new observable.
     * \note For side effects only (e.g., logging or throwing), use `or_tap_error` instead.
     * To just transform the error, use `or_map_error`.
     * \details
     * On the value path, the same requirements apply as for `or_else`, i.e. the resulting observable must be constructible
     * from the input or its value; see `gimo::or_else` for details.
     *
     * \snippet or_else_error.cpp recover from error
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#errors)
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_else_error(Action&& action)
    {
        using Algorithm = detail::or_else_error_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_else_error.hpp ***/


/*** Start of inlined file: or_map_error.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_map_error
{
    template <typename Fallible, typename Action>
    using result_t = rebind_error_t<
        Fallible,
        std::invoke_result_t<Action, error_result_t<Fallible>>>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The or_map_error algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (!std::invocable<Action, error_result_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_map_error algorithm requires an action invocable with the fallible's error.");
                return false;
            }
            else if constexpr (std::is_void_v<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action returning a value. Use or_tap_error for side effects.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires an action whose result can be forwarded into an independent object.");
                return false;
            }
            else if constexpr (!rebindable_error_to<Observable, std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires a fallible whose error-type can be rebound. Use or_map_error_as to choose the resulting fallible explicitly.");
                return false;
            }
            else if constexpr (!value_propagatable_from<result_t<Observable, Action>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error algorithm requires the input's value to be propagatable to the rebound fallible.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Fallible, Action>, Fallible> on_value(Action&& /*action*/, Fallible&& closure)
        {
            return detail::propagate_value<result_t<Fallible, Action>, Fallible>(closure);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible, Action> on_null(Action&& action, Fallible&& closure)
        {
            return detail::construct_from_error<result_t<Fallible, Action>>(
                std::invoke(
                    std::forward<Action>(action),
                    detail::forward_error<Fallible>(closure)));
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
     * \brief Creates a pipeline step that transforms the error of a fallible.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error of the input.
     * The result of this invocation becomes the error of a new observable of the rebound type (see `gimo::rebind_error_t`).
     *
     * Let `T` be the (possibly cv-qualified) reference to the error extracted from the input.
     * `Action` must be invocable with an argument of type `T` (or a type to which `T` is implicitly convertible),
     * while the return-type without any cv- and reference-qualifiers will become the error-type of the result.
     * The result always owns its error: a returned reference is just forwarded into the new error.
     * \snippet or_map_error.cpp map error
     * \see https://en.wikipedia.org/wiki/Monad_(functional_programming)
     *
     * \note This algorithm is known as `transform_error` in the C++ standard library (e.g., `std::expected::transform_error`).
     * \note The input's type must support error-type rebinding (see `gimo::traits::rebind_error` and `gimo::rebindable_error_to`),
     * and the input's value must be propagatable to the rebound type. The same requirements apply as for `or_else`,
     * i.e. the rebound type must be constructible from the input (only if the error-type remains unchanged) or its value.
     *
     * Types, which are just an error (e.g., `std::error_code`), do not support this.
     * Use `or_map_error_as` for such inputs and choose the resulting fallible explicitly (e.g., `std::expected`).
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_map_error(Action&& action)
    {
        using Algorithm = detail::or_map_error_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_map_error.hpp ***/


/*** Start of inlined file: or_map_error_as.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_AS_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_AS_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_map_error_as
{
    /**
     * \brief Determines the target observable by instantiating the given template with the input's value-type and the new error-type.
     */
    template <template <typename...> typename Target>
    struct template_target
    {
        template <fallible Input, forwardable Error>
        using type = decltype(detail::instantiate_template<Target, value_t<Input>, std::remove_cvref_t<Error>>());
    };

    /**
     * \tparam Target Determines the resulting observable (see `template_target` and `explicit_target`).
     */
    template <typename Target>
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <typename Fallible, typename Action>
        using result_t = typename Target::template type<Fallible, std::invoke_result_t<Action, error_result_t<Fallible>>>;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a fallible input.");
                return false;
            }
            else if constexpr (!std::invocable<Action, error_result_t<Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires an action invocable with the fallible's error.");
                return false;
            }
            else if constexpr (std::is_void_v<std::invoke_result_t<Action, error_result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires an action returning a value. Use or_tap_error for side effects.");
                return false;
            }
            else if constexpr (!requires { typename result_t<Observable, Action>; })
            {
                if constexpr (!forwardable<std::invoke_result_t<Action, error_result_t<Observable>>>)
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_map_error_as algorithm requires an action whose result can be forwarded into an independent object.");
                }
                else
                {
                    static_assert(
                        dry_v<Observable, loud>,
                        "The or_map_error_as algorithm requires a target template, which accepts the input's value-type and the type of the action's result.");
                }

                return false;
            }
            else
            {
                return verify_target<Observable, std::invoke_result_t<Action, error_result_t<Observable>>, result_t<Observable, Action>, loud>();
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr propagated_value_t<result_t<Fallible, Action>, Fallible> on_value(Action&& /*action*/, Fallible&& closure)
        {
            return detail::propagate_value<result_t<Fallible, Action>, Fallible>(closure);
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr result_t<Fallible, Action> on_null(Action&& action, Fallible&& closure)
        {
            return detail::construct_from_error<result_t<Fallible, Action>>(
                std::invoke(
                    std::forward<Action>(action),
                    detail::forward_error<Fallible>(closure)));
        }

    private:
        template <typename Observable, typename Error, typename Result, bool loud>
        [[nodiscard]]
        static consteval bool verify_target()
        {
            if constexpr (!fallible<Result>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a target, which is a fallible.");
                return false;
            }
            else if constexpr (!std::constructible_from<error_t<Result>, Error>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a target, whose error-type is constructible from the action's result.");
                return false;
            }
            else if constexpr (!constructible_from_error<Result, error_t<Result>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a target, which can be created from an error.");
                return false;
            }
            else if constexpr (!std::same_as<value_t<Result>, value_t<Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a target with the same value-type as the input. Use and_map to change it.");
                return false;
            }
            else if constexpr (!value_propagatable_from<Result, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_map_error_as algorithm requires a target, into which the input's value can be propagated.");
                return false;
            }
            else
            {
                return true;
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Target, typename Action>
        using or_map_error_as_t = BasicAlgorithm<or_map_error_as::traits<Target>, std::remove_cvref_t<Action>>;
    }

    /**
     * \brief Creates a pipeline step that transforms the error of a fallible and stores it in a fallible of the specified template.
     * \ingroup ALGORITHM
     * \tparam Target The template of the resulting fallible (e.g., `std::expected`).
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error_as` algorithm.
     * \details
     * - **On Value**: Propagates the value state immediately (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error of the input.
     * The result of this invocation becomes the error of the resulting fallible.
     *
     * The template is instantiated with the input's value-type and the `action`'s return-type without any cv- and reference-qualifiers.
     * \snippet or_map_error_as.cpp map into template
     *
     * In contrast to `or_map_error`, the input's type is not required to support error-type rebinding.
     * Thus, this is especially useful for inputs like `std::error_code`.
     *
     * The target must be a `fallible`, which is constructible from an error (see `gimo::constructible_from_error`),
     * and the input's value must be propagatable to it.
     *
     * \note If the `action` can recover from the error, use `or_else_error` instead. For side effects only (e.g., logging), use `or_tap_error`.
     */
    template <template <typename...> typename Target, typename Action>
    [[nodiscard]]
    constexpr auto or_map_error_as(Action&& action)
    {
        using Algorithm = detail::or_map_error_as_t<detail::or_map_error_as::template_target<Target>, Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }

    /**
     * \brief Creates a pipeline step that transforms the error of a fallible and stores it in a fallible of exactly the specified type.
     * \ingroup ALGORITHM
     * \tparam Target The type of the resulting fallible (e.g., `std::expected<int, std::string>`).
     * \tparam Action The action type.
     * \param action A unary operation.
     * \return A Pipeline step containing the `or_map_error_as` algorithm.
     * \details
     * This behaves like the overload for templates, but the error of the resulting fallible is constructed from the `action`'s result.
     * Hence, the error-type must be constructible from it, which includes `explicit` constructors.
     * \snippet or_map_error_as.cpp map into type
     *
     * The value-type is never changed: the target must have the **exact same** value-type as the input.
     *
     * \warning If the error-type just refers to another object (e.g., `std::string_view`), the `action` must not return a temporary.
     */
    template <detail::unqualified Target, typename Action>
    [[nodiscard]]
    constexpr auto or_map_error_as(Action&& action)
    {
        using Algorithm = detail::or_map_error_as_t<detail::explicit_target<Target>, Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_map_error_as.hpp ***/


/*** Start of inlined file: or_tap.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_TAP_HPP
#define GIMO_ALGORITHM_OR_TAP_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_tap
{
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!std::invocable<Action>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_tap algorithm requires an action invocable without any arguments. To receive the error of a fallible, use or_tap_error.");
                return false;
            }
            else if constexpr (!std::is_void_v<std::invoke_result_t<Action>>)
            {
                static_assert(dry_v<Observable, loud>, "The or_tap algorithm requires an action returning void. Use or_else for recovery.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_value(Action&& /*action*/, Observable&& opt) noexcept
        {
            return std::forward<Observable>(opt);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_null(Action&& action, Observable&& opt)
        {
            std::invoke(std::forward<Action>(action));
            return std::forward<Observable>(opt);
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
     * The `action` is always invoked without any arguments, independent of the actual observable type.
     * Hence, `or_tap` is applicable on any observable, including fallibles, whose error is simply not queried.
     * \note Use `or_tap_error` to receive the error of a fallible.
     * \details
     * `or_tap` is meant for side effects only (e.g., logging or throwing).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For recovery, use `or_else` instead.
     * \details
     * \snippet or_tap.cpp observe null
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_tap(Action&& action)
    {
        using Algorithm = detail::or_tap_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_tap.hpp ***/


/*** Start of inlined file: or_tap_error.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_TAP_ERROR_HPP
#define GIMO_ALGORITHM_OR_TAP_ERROR_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::or_tap_error
{
    template <typename Fallible>
    using inspected_error_t = error_result_t<std::remove_cvref_t<Fallible> const&>;

    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!fallible<Observable>)
            {
                static_assert(dry_v<Observable, loud>, "The or_tap_error algorithm requires a fallible input. Use or_tap for nullables.");
                return false;
            }
            else if constexpr (!requires { requires std::invocable<Action, inspected_error_t<Observable>>; })
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_tap_error algorithm requires an action invocable with the fallible's error, as read from a const lvalue.");
                return false;
            }
            else if constexpr (!std::is_void_v<std::invoke_result_t<Action, inspected_error_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The or_tap_error algorithm requires an action returning void. Use or_else_error for recovery.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr Fallible&& on_value(Action&& /*action*/, Fallible&& fallible) noexcept
        {
            return std::forward<Fallible>(fallible);
        }

        GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN

        template <typename Action, fallible Fallible>
        [[nodiscard]]
        static constexpr Fallible&& on_null(Action&& action, Fallible&& fallible)
        {
            std::invoke(
                std::forward<Action>(action),
                detail::forward_error<std::remove_cvref_t<Fallible> const&>(fallible));
            return std::forward<Fallible>(fallible);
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
     * \brief Creates a pipeline step that observes the error of a fallible without altering the input.
     * \ingroup ALGORITHM
     * \tparam Action The action type.
     * \param action A unary operation returning `void`.
     * \return A Pipeline step containing the `or_tap_error` algorithm.
     * \details
     * - **On Value**: Propagates the input as-is (i.e., `action` is not executed).
     * - **On Error**: Invokes the `action` with the error and then propagates the input as-is (i.e., it keeps its error).
     *
     * \note This algorithm is only applicable on `fallible` inputs; use `or_tap` for nullables
     * or when the error is not of interest.
     * \details
     * The error is always read from a const lvalue of the input (independent of the input's actual value-category),
     * so the input is never accessed via a mutable or rvalue path; hence, the error must be readable from a const lvalue.
     * The result of that access is passed to the `action` as-is, as the fallible knows best, how its error shall be provided
     * without altering it (e.g., a view-type may be returned by value, as it may not be usable via const-ref).
     * E.g., for `std::expected<T, E>` the `action` receives an `E const&`, thus it may accept `E const&` or `E` by value,
     * but neither `E&` nor `E&&`.
     *
     * `or_tap_error` is meant for side effects only (e.g., logging or throwing).
     * Hence, the `action` must return `void`, as any returned value would be silently discarded, which is almost certainly a mistake.
     * \note For recovery, use `or_else_error` instead.
     * \details
     * \snippet or_tap_error.cpp observe error
     */
    template <typename Action>
    [[nodiscard]]
    constexpr auto or_tap_error(Action&& action)
    {
        using Algorithm = detail::or_tap_error_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }
}

#endif

/*** End of inlined file: or_tap_error.hpp ***/


/*** Start of inlined file: rewrap_as.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_REWRAP_AS_HPP
#define GIMO_ALGORITHM_REWRAP_AS_HPP

#pragma once

#include <type_traits>

namespace gimo::detail::rewrap_as
{
    /**
     * \brief Determines the target observable by instantiating the given template with the input's value-type.
     * \details For fallible inputs, the template also receives the error-type of the input, if it accepts one.
     */
    template <template <typename...> typename Target>
    struct template_target
    {
        // Fallibles prefer the overload below, but also end up here, if the template doesn't accept the error-type
        // (e.g., an alias with a fixed error-type).
        // Void is excluded, as just checking a type like `std::optional<void>` would be a hard error.
        // This is intentionally not a constraint, because the overloads would become ambiguous for fallibles.
        template <observable Input>
        static std::enable_if_t<
            !std::is_void_v<value_t<Input>>,
            decltype(detail::instantiate_template<Target, value_t<Input>>())>
        select();

        template <fallible Input>
        static decltype(detail::instantiate_template<Target, value_t<Input>, error_t<Input>>()) select();

        template <typename Input>
        using type = decltype(select<Input>());
    };

    template <typename Result, typename Source>
    concept value_transferable_from = value_propagatable_from<Result, Source>
                                   || value_argument_for<value_result_t<Source>, Result>;

    template <typename Result, typename Source>
    concept null_transferable_from = null_propagatable_from<Result, Source>
                                  || error_argument_for<error_result_t<Source>, Result>;

    /**
     * \tparam Target Determines the resulting observable (see `template_target` and `explicit_target`).
     */
    template <typename Target>
    struct traits
    {
        static constexpr state state_after_value = state::value;
        static constexpr state state_after_null = state::null;

        template <typename Observable>
        using result_t = typename Target::template type<Observable>;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (!requires { typename result_t<Observable>; })
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a target template, which accepts the input's value-type (and its error-type, if it's a fallible).");
                return false;
            }
            else if constexpr (fallible<Observable> //
                               && nullable<result_t<Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a fallible target, when applied on a fallible. Use drop_error_as to drop the error.");
                return false;
            }
            else if constexpr (!observable<result_t<Observable>> //
                               || nullable<Observable> != nullable<result_t<Observable>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a target, which is an observable of the same kind as the input (nullable or fallible).");
                return false;
            }
            else if constexpr (!std::is_void_v<value_t<Observable>> //
                               && std::is_void_v<value_t<result_t<Observable>>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a target with a value-type, if the input has one. Use drop_value_as to drop the value.");
                return false;
            }
            else if constexpr (!value_transferable_from<result_t<Observable>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a target, which can be created from the input's value.");
                return false;
            }
            else if constexpr (!null_transferable_from<result_t<Observable>, Observable>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The rewrap_as algorithm requires a target, which can be created from the input's null-state or error.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable> on_value(Action&& /*action*/, Observable&& opt)
        {
            using Result = result_t<Observable>;

            if constexpr (value_propagatable_from<Result, Observable>)
            {
                return detail::propagate_value<Result, Observable>(opt);
            }
            else
            {
                return detail::construct_from_value<Result>(detail::forward_value<Observable>(opt));
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr result_t<Observable> on_null(Action&& /*action*/, Observable&& opt)
        {
            using Result = result_t<Observable>;

            if constexpr (null_propagatable_from<Result, Observable>)
            {
                return detail::propagate_null<Result, Observable>(opt);
            }
            else
            {
                return detail::construct_from_error<Result>(detail::forward_error<Observable>(opt));
            }
        }
    };
}

namespace gimo
{
    namespace detail
    {
        template <typename Target>
        using rewrap_as_t = BasicAlgorithm<rewrap_as::traits<Target>, no_action>;
    }

    /**
     * \brief Creates a pipeline step that puts the content of the input into an observable of the specified template.
     * \ingroup ALGORITHM
     * \tparam Target The template of the resulting observable (e.g., `std::optional`).
     * \return A Pipeline step containing the `rewrap_as` algorithm.
     * \details
     * - **On Value**: Propagates the value into the resulting observable.
     * - **On Null**: Propagates the null-state (or error) into the resulting observable.
     *
     * The template is instantiated with the input's value-type.
     * If the input is a `fallible`, its error-type becomes the second template argument, if the template accepts one.
     * \snippet rewrap_as.cpp rewrap into template
     *
     * The target must be of the same kind as the input (i.e. a `nullable` for a `nullable` and a `fallible` for a `fallible`),
     * and nothing gets lost: to get rid of the value or the error, use `drop_value_as` or `drop_error_as`.
     *
     * \note To transform the value or the error by an action, use `and_map_as` or `or_map_error_as`.
     */
    template <template <typename...> typename Target>
    [[nodiscard]]
    constexpr auto rewrap_as()
    {
        using Algorithm = detail::rewrap_as_t<detail::rewrap_as::template_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }

    /**
     * \brief Creates a pipeline step that puts the content of the input into an observable of exactly the specified type.
     * \ingroup ALGORITHM
     * \tparam Target The type of the resulting observable (e.g., `std::optional<int>`).
     * \return A Pipeline step containing the `rewrap_as` algorithm.
     * \details
     * This behaves like the overload for templates, but the value and the error may be of a different type than those of the input.
     * In that case, they are constructed from the input's value or error, which includes `explicit` constructors.
     * \snippet rewrap_as.cpp rewrap into type
     *
     * \warning If the new value- or error-type just refers to another object (e.g., `std::string_view`), the input must outlive the result.
     */
    template <detail::unqualified Target>
    [[nodiscard]]
    constexpr auto rewrap_as()
    {
        using Algorithm = detail::rewrap_as_t<detail::explicit_target<Target>>;

        return gimo::make_pipeline(Algorithm{});
    }
}

#endif

/*** End of inlined file: rewrap_as.hpp ***/


/*** Start of inlined file: value_or_else.hpp ***/
//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_VALUE_OR_ELSE_HPP
#define GIMO_ALGORITHM_VALUE_OR_ELSE_HPP

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail::value_or_else
{
    struct traits
    {
        static constexpr bool is_terminal = true;

        template <observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            if constexpr (std::is_void_v<value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an observable with a non-void value-type.");
                return false;
            }
            else if constexpr (!requires { requires forwardable<value_result_t<Observable>>; })
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an observable, whose value is forwardable.");
                return false;
            }
            else if constexpr (!std::invocable<Action>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or_else algorithm requires an action invocable without any arguments.");
                return false;
            }
            else if constexpr (!std::same_as<std::remove_cvref_t<std::invoke_result_t<Action>>, value_t<Observable>>)
            {
                static_assert(dry_v<Observable, loud>, "The value_or(_else) algorithm requires an alternative of exactly the observable's value-type.");
                return false;
            }
            else if constexpr (!forwardable<std::invoke_result_t<Action>>)
            {
                static_assert(
                    dry_v<Observable, loud>,
                    "The value_or(_else) algorithm requires an alternative that can be forwarded into an independent object.");
                return false;
            }
            else
            {
                return true;
            }
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr auto on_value(Action&& /*action*/, Observable&& opt)
        {
            return detail::forward_value<Observable>(opt);
        }

        template <typename Action, observable Observable>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Observable&& /*opt*/)
        {
            return static_cast<value_t<Observable>>(
                std::invoke(std::forward<Action>(action)));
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
     * \brief Creates a terminating pipeline step that returns the contained value or invokes a fallback action if there is none.
     * \ingroup ALGORITHM
     * \tparam Action The fallback action type.
     * \param action A nullary operation that produces an alternative value.
     * \return A Pipeline step containing the `value_or_else` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Invokes `action` and returns its result.
     *
     * The action is invoked only if the input does not contain a value; thus, the alternative is only created when it's actually needed.
     * The `action` must return exactly the input's value-type (or a reference to it), as the alternative is never implicitly converted.
     * \snippet value_or_else.cpp create alternative on demand
     *
     * \note If the alternative already exists or is cheap to create, `value_or` is more convenient.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Observables with a `void` value-type (e.g., status-likes) are not supported, as there is no value to return.
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#conversions)
     */
    template <std::invocable Action>
    [[nodiscard]]
    constexpr auto value_or_else(Action&& action)
    {
        using Algorithm = detail::value_or_else_t<Action>;

        return gimo::make_pipeline(Algorithm{std::forward<Action>(action)});
    }

    /**
     * \brief Creates a terminating pipeline step that returns the contained value or a specified alternative if there is none.
     * \ingroup ALGORITHM
     * \tparam Alternative The alternative value type.
     * \param alternative The alternative value to use if the input does not contain a value.
     * \return A Pipeline step containing the `value_or` algorithm.
     * \details
     * - **On Value**: Forwards the underlying value of the input.
     * - **On Null**: Returns the specified alternative.
     *
     * The unqualified `Alternative` must be exactly the input's value-type, as the alternative is never implicitly converted.
     * \note The alternative is stored in the pipeline and thus always created, even if it's never needed.
     * Use `value_or_else` to defer an expensive construction.
     * \details
     * The value of the input must be forwardable (i.e. constructible and assignable from its value category), as it's returned by value.
     * Observables with a `void` value-type (e.g., status-likes) are not supported, as there is no value to return.
     * \see [Differences to the standard library](https://dnkpp.github.io/gimo/reference/differences.html#conversions)
     */
    template <typename Alternative>
    [[nodiscard]]
    constexpr auto value_or(Alternative&& alternative)
    {
        using Algorithm = detail::value_or_t<Alternative>;

        return gimo::make_pipeline(Algorithm{std::forward<Alternative>(alternative)});
    }
}

#endif

/*** End of inlined file: value_or_else.hpp ***/

// IWYU pragma: end_exports

#endif

