//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_DROP_VALUE_AS_HPP
#define GIMO_ALGORITHM_DROP_VALUE_AS_HPP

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

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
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

        return Pipeline{std::tuple<Algorithm>{Algorithm{}}};
    }
}

#endif
