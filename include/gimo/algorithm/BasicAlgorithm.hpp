//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_ALGORITHM_BASIC_ALGORITHM_HPP
#define GIMO_ALGORITHM_BASIC_ALGORITHM_HPP

#pragma once

#include "../concepts.hpp"
#include "../config.hpp"
#include "../detail/compressed.hpp"
#include "../detail/utility.hpp"
#include "common.hpp"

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
