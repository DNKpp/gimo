//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_CORE_HPP
#define GIMO_DETAIL_CORE_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/detail/Utility.hpp"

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
        && ((std::is_void_v<Arg>
             && std::is_void_v<value_t<T>>
             && requires { { traits<T>::from_value() } -> std::same_as<T>; })
            || (std::same_as<std::remove_cvref_t<Arg>, value_t<T>>
                && requires(Arg&& arg) { { traits<T>::from_value(std::forward<Arg>(arg)) } -> std::same_as<T>; }));

    /**
     * \brief The actual check of `gimo::constructible_from_error`, which is needed before the public concept can be declared.
     */
    template <typename T, typename Error>
    concept constructible_from_error =
        unqualified<T>
        && std::same_as<std::remove_cvref_t<Error>, error_t<T>>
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
