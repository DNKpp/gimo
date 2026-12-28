//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_COMMON_HPP
#define GIMO_ALGORITHM_COMMON_HPP

#pragma once

#include "../category.hpp"
#include "../common.hpp"
#include "../concepts.hpp"
#include "../config.hpp"
#include "../detail/core.hpp"
#include "../detail/utility.hpp"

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
     * \brief Constructs the specified `T` with the provided value.
     * \tparam T The target type.
     * \tparam Arg The value type to forward.
     * \param arg The value forwarded to `gimo::traits<T>::from_value`.
     * \return A newly created `T` instance, which has a value.
     */
    template <observable T, typename Arg>
        requires unqualified<T>
              && constructible_from_value<T, Arg&&>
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
    template <observable T>
        requires unqualified<T>
              && constructible_from_value<T, void>
    constexpr T construct_from_value()
    {
        T result = traits<T>::from_value();
        GIMO_ASSERT(detail::has_value(result), "Object constructed from a value must contain a value.", result);
        return result;
    }

    template <observable T, typename Error>
        requires unqualified<T>
              && constructible_from_error<T, Error&&>
    constexpr T construct_from_error(Error&& error)
    {
        T result = traits<T>::from_error(std::forward<Error>(error));
        GIMO_ASSERT(!detail::has_value(result), "Object constructed from an error must not contain a value.", result);
        return result;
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
