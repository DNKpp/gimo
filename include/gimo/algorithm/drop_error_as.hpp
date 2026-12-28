//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_ERROR_AS_HPP
#define GIMO_ALGORITHM_DROP_ERROR_AS_HPP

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

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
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

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
    }
}

#endif
