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
