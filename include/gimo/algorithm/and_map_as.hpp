//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_AND_MAP_AS_HPP
#define GIMO_ALGORITHM_AND_MAP_AS_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/core.hpp"
#include "../detail/utility.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"

#include <concepts>
#include <tuple>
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
     * \brief Determines the target observable of an algorithm as exactly the given type.
     */
    template <unqualified Target>
    struct explicit_target
    {
        template <typename Input, typename Value>
        using type = Target;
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
            using Result = result_t<Observable, Action>;

            // Prefer constructing the actual value by the observable, if this supports it
            // (i.e., if `from_value` is not strictly tied to the corresponding value-type).
            if constexpr (constructible_from_value<Result, value_invoke_result_t<Action, Observable>>)
            {
                return detail::construct_from_value<Result>(
                    detail::invoke_with_value<Observable>(std::forward<Action>(action), opt));
            }
            else
            {
                return detail::construct_from_value<Result>(
                    value_t<Result>(detail::invoke_with_value<Observable>(std::forward<Action>(action), opt)));
            }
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

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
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
     * \attention If the value-type just refers to another object (e.g., `std::string_view`), the `action` must not return a temporary.
     */
    template <detail::unqualified Target, typename Action>
    [[nodiscard]]
    constexpr auto and_map_as(Action&& action)
    {
        using Algorithm = detail::and_map_as_t<detail::explicit_target<Target>, Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
