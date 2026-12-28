//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_OR_MAP_ERROR_AS_HPP
#define GIMO_ALGORITHM_OR_MAP_ERROR_AS_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/core.hpp"
#include "../detail/utility.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"

#include <concepts>
#include <functional>
#include <tuple>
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
            using Result = result_t<Fallible, Action>;

            if constexpr (constructible_from_error<Result, std::invoke_result_t<Action, error_result_t<Fallible>>>)
            {
                return detail::construct_from_error<Result>(
                    std::invoke(std::forward<Action>(action), detail::forward_error<Fallible>(closure)));
            }
            else
            {
                return detail::construct_from_error<Result>(
                    error_t<Result>(std::invoke(std::forward<Action>(action), detail::forward_error<Fallible>(closure))));
            }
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

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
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
     * \attention If the error-type just refers to another object (e.g., `std::string_view`), the `action` must not return a temporary.
     */
    template <detail::unqualified Target, typename Action>
    [[nodiscard]]
    constexpr auto or_map_error_as(Action&& action)
    {
        using Algorithm = detail::or_map_error_as_t<detail::explicit_target<Target>, Action>;

        return Pipeline{std::tuple<Algorithm>{std::forward<Action>(action)}};
    }
}

#endif
