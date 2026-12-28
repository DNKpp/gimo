//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_EXT_BOOST_OUTCOME_RESULT_HPP
#define GIMO_EXT_BOOST_OUTCOME_RESULT_HPP

#pragma once

#if __has_include(<boost/outcome/basic_result.hpp>)
    #include <boost/outcome/basic_result.hpp>
    #include <boost/outcome/config.hpp>
    #include <boost/outcome/success_failure.hpp>
    #include <boost/outcome/trait.hpp>
#else
    #error "The Boost.Outcome library (<boost/outcome/basic_result.hpp>) is required for <gimo_ext/boost-outcome-result.hpp>; "
"make it available via the include-paths."
#endif

#include <concepts>
#include <type_traits>
#include <utility>

BOOST_OUTCOME_V2_NAMESPACE_BEGIN

namespace policy
{
    struct all_narrow;
    struct terminate;
    struct fail_to_compile_observers;
    template <typename T, typename EC, typename E>
    struct error_code_throw_as_system_error;
    template <typename T, typename EC, typename E>
    struct exception_ptr_rethrow;
    template <typename EC, typename E>
    struct throw_bad_result_access;
}

BOOST_OUTCOME_V2_NAMESPACE_END

namespace gimo
{
    template <typename T>
    struct traits;

    namespace category
    {
        template <typename Value, typename Error>
        struct expected_like;

        template <typename Error>
        struct status_like;
    }

    /**
     * \brief Trait determining the policy of a rebound `BOOST_OUTCOME_V2_NAMESPACE::basic_result`.
     * \ingroup INTEGRATION_BOOST_OUTCOME
     * \tparam Policy The policy of the original result.
     * \details Specializations provide a member alias template `type<Value, Error>`, which yields the policy for the rebound result.
     * A policy must never change its category; if the new types do not support it, `type` must not be formed.
     * Results with policies lacking a specialization are not rebindable.
     */
    template <typename Policy>
    struct rebind_boost_outcome_result_policy;

    template <>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::all_narrow>
    {
        template <typename Value, typename Error>
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::all_narrow;
    };

    template <>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::terminate>
    {
        template <typename Value, typename Error>
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::terminate;
    };

    template <>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::fail_to_compile_observers>
    {
        template <typename Value, typename Error>
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::fail_to_compile_observers;
    };

    template <typename T, typename EC>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::error_code_throw_as_system_error<T, EC, void>>
    {
        template <typename Value, typename Error>
            requires BOOST_OUTCOME_V2_NAMESPACE::trait::is_error_code_available<Error>::value
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::error_code_throw_as_system_error<Value, Error, void>;
    };

    template <typename T, typename EC>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::exception_ptr_rethrow<T, EC, void>>
    {
        template <typename Value, typename Error>
            requires BOOST_OUTCOME_V2_NAMESPACE::trait::is_exception_ptr_available<Error>::value
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::exception_ptr_rethrow<Value, Error, void>;
    };

    template <typename EC>
    struct rebind_boost_outcome_result_policy<BOOST_OUTCOME_V2_NAMESPACE::policy::throw_bad_result_access<EC, void>>
    {
        template <typename Value, typename Error>
        using type = BOOST_OUTCOME_V2_NAMESPACE::policy::throw_bad_result_access<Error, void>;
    };

    namespace detail
    {
        template <typename Policy, typename Value, typename Error>
        using rebind_boost_outcome_result_policy_t = typename rebind_boost_outcome_result_policy<Policy>::template type<Value, Error>;

        // Defers the lookup until the new types are known, so that a missing `type` just disables rebinding.
        template <typename Policy, typename Value, typename Error>
        struct rebound_boost_outcome_result_policy
        {
        };

        template <typename Policy, typename Value, typename Error>
            requires requires { typename rebind_boost_outcome_result_policy_t<Policy, Value, Error>; }
        struct rebound_boost_outcome_result_policy<Policy, Value, Error>
        {
            using type = rebind_boost_outcome_result_policy_t<Policy, Value, Error>;
        };
    }
}

/**
 * \brief Support for the Boost.Outcome library.
 * \defgroup INTEGRATION_BOOST_OUTCOME Boost.Outcome
 * \ingroup INTEGRATION_BOOST
 */

/**
 * \brief Adapts `boost::outcome_v2::basic_result`.
 * \ingroup INTEGRATION_BOOST_OUTCOME
 * \note Results with the same value- and error-type are not supported, as Boost.Outcome disables their observers.
 */
template <typename Value, typename Error, typename Policy>
    requires(!std::same_as<std::remove_cv_t<Value>, std::remove_cv_t<Error>>)
struct gimo::traits<BOOST_OUTCOME_V2_NAMESPACE::basic_result<Value, Error, Policy>>
{
    using result = BOOST_OUTCOME_V2_NAMESPACE::basic_result<Value, Error, Policy>;
    static constexpr bool has_value{!std::is_void_v<std::remove_cv_t<Value>>};

    using category = std::conditional_t<
        has_value,
        gimo::category::expected_like<std::remove_cv_t<Value>, std::remove_cv_t<Error>>,
        gimo::category::status_like<std::remove_cv_t<Error>>>;

    template <typename V>
    using rebind_value = BOOST_OUTCOME_V2_NAMESPACE::basic_result<
        V,
        Error,
        typename detail::rebound_boost_outcome_result_policy<Policy, V, Error>::type>;

    template <typename E>
    using rebind_error = BOOST_OUTCOME_V2_NAMESPACE::basic_result<
        Value,
        E,
        typename detail::rebound_boost_outcome_result_policy<Policy, Value, E>::type>;

    template <typename Result>
        requires std::same_as<result, std::remove_cvref_t<Result>>
    [[nodiscard]]
    static constexpr decltype(auto) value(Result&& result) noexcept
    {
        return std::forward<Result>(result).assume_value();
    }

    template <typename Result>
        requires std::same_as<result, std::remove_cvref_t<Result>>
    [[nodiscard]]
    static constexpr decltype(auto) error(Result&& result) noexcept
    {
        return std::forward<Result>(result).assume_error();
    }

    template <typename V>
        requires std::constructible_from<Value, V&&>
    [[nodiscard]]
    static constexpr result from_value(V&& value)
    {
        return result{BOOST_OUTCOME_V2_NAMESPACE::success(std::forward<V>(value))};
    }

    [[nodiscard]]
    static constexpr result from_value() noexcept
        requires(!has_value)
    {
        return result{BOOST_OUTCOME_V2_NAMESPACE::success()};
    }

    template <typename E>
        requires std::constructible_from<Error, E&&>
    [[nodiscard]]
    static constexpr result from_error(E&& error)
    {
        return result{BOOST_OUTCOME_V2_NAMESPACE::failure(std::forward<E>(error))};
    }
};

#endif
