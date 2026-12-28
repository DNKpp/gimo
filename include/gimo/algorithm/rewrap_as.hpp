//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_REWRAP_AS_HPP
#define GIMO_ALGORITHM_REWRAP_AS_HPP

#pragma once

#include "../Pipeline.hpp"
#include "../concepts.hpp"
#include "../detail/core.hpp"
#include "../detail/utility.hpp"
#include "BasicAlgorithm.hpp"
#include "common.hpp"

#include <tuple>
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

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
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
     * \attention If the new value- or error-type just refers to another object (e.g., `std::string_view`), the input must outlive the result.
     */
    template <detail::unqualified Target>
    [[nodiscard]]
    constexpr auto rewrap_as()
    {
        using Algorithm = detail::rewrap_as_t<detail::explicit_target<Target>>;

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
    }
}

#endif
