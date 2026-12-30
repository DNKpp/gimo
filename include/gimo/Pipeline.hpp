//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_PIPELINE_HPP
#define GIMO_PIPELINE_HPP

#pragma once

#include "algorithm/BasicAlgorithm.hpp"
#include "concepts.hpp"
#include "config.hpp"
#include "detail/step_storage.hpp"
#include "detail/utility.hpp"

#include <type_traits>
#include <utility>

namespace gimo
{
    template <typename... Steps>
    class Pipeline;

    namespace detail
    {
        template <typename T>
        struct is_pipeline
            : public std::false_type
        {
        };

        template <typename... Steps>
        struct is_pipeline<Pipeline<Steps...>>
            : public std::true_type
        {
        };
    }

    /**
     * \brief Checks whether the given type is a specialization of `gimo::Pipeline`.
     * \tparam T The type to check.
     */
    template <typename T>
    concept pipeline = detail::is_pipeline<std::remove_cvref_t<T>>::value;

    namespace detail
    {
        template <typename Observable, typename ConstRefSource, typename... Steps>
        struct is_processable_by_impl
            : public std::bool_constant<0u == sizeof...(Steps)>
        {
        };

        template <typename Observable, typename ConstRefSource, typename Last>
            requires applicable_as_final_step<Observable, const_ref_like_t<ConstRefSource, Last>>
        struct is_processable_by_impl<Observable, ConstRefSource, Last>
            : public std::true_type
        {
        };

        template <typename Observable, typename ConstRefSource, typename First, typename Next, typename... Rest>
            requires applicable_as_intermediate_step<Observable, const_ref_like_t<ConstRefSource, First>>
        struct is_processable_by_impl<Observable, ConstRefSource, First, Next, Rest...>
            : public is_processable_by_impl<
                  step_output_t<Observable, const_ref_like_t<ConstRefSource, First>>,
                  ConstRefSource,
                  Next,
                  Rest...>
        {
        };

        template <typename Observable, typename Pipeline, typename StepList = std::remove_cvref_t<Pipeline>>
        struct is_processable_by;

        template <typename Observable, typename ConstRefSource, typename... Steps>
        struct is_processable_by<Observable, ConstRefSource, Pipeline<Steps...>>
            : public is_processable_by_impl<Observable, ConstRefSource, Steps...>
        {
        };
    }

    /**
     * \brief Evaluates whether a `Observable` type can be processed by the entire pipeline.
     * \tparam Observable The observable type.
     * \tparam Pipeline A `Pipeline` specialization.
     */
    template <typename Observable, typename Pipeline>
    concept processable_by = observable<Observable>
                          && pipeline<Pipeline>
                          && detail::is_processable_by<Observable, Pipeline>::value;

    namespace detail
    {
        struct apply_fn;
        struct make_pipeline_fn;
    }

    /**
     * \brief A composite object representing a sequence of monadic operations.
     * \tparam Steps The sequence of algorithm types contained in this pipeline.
     * \details
     * Pipelines are created by chaining algorithms (like `and_map` or `and_then`) and are executed by `gimo::apply`.
     *
     * A pipeline is also an invocable object, which accepts exactly those observables it can process (see `gimo::processable_by`).
     * Thus, it can be used like any other function object (e.g. as an action of another pipeline).
     * \note Prefer `gimo::apply` for the direct execution, as it explains why an input can not be processed.
     * \details
     *
     * The result of a pipeline is always returned by value.
     * In between, each step passes its output on to the next one. As both paths of a step must yield the same type
     * (apart from its value-category), the next step always receives that type.
     */
    template <typename... Steps>
    class Pipeline
    {
        template <typename... Others>
        friend class Pipeline;

        friend struct detail::apply_fn;
        friend struct detail::make_pipeline_fn;

    public:
        /**
         * \brief Executes the pipeline with the given input.
         * \tparam Observable The input type.
         * \param opt The input value to process.
         * \return The result of the pipeline execution.
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) &
        {
            return execute(*this, std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline const&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) const&
        {
            return execute(*this, std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline&&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) &&
        {
            return execute(std::move(*this), std::forward<Observable>(opt));
        }

        /**
         * \copydoc operator()(Observable &&) &
         */
        template <typename Observable>
            requires processable_by<Observable, Pipeline const&&>
        [[nodiscard]]
        constexpr auto operator()(Observable&& opt) const&&
        {
            return execute(std::move(*this), std::forward<Observable>(opt));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) const&
        {
            return append<Pipeline const&, SuffixSteps...>(*this, std::move(suffix.m_steps));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) &&
        {
            return append<Pipeline, SuffixSteps...>(std::move(*this), std::move(suffix.m_steps));
        }

        /**
         * \brief Appends the right-hand-side pipeline to the end of the left-hand-side pipeline.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline const& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return prefix.append(std::move(suffix));
        }

        /**
         * \brief Appends the right-hand-side pipeline to the end of the left-hand-side pipeline.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline&& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return std::move(prefix).append(std::move(suffix));
        }

    private:
        using storage_t = detail::step_storage<Steps...>;

        GIMO_DETAIL_NO_UNIQUE_ADDRESS storage_t m_steps;

        [[nodiscard]]
        explicit constexpr Pipeline(storage_t steps)
            : m_steps{std::move(steps)}
        {
        }

        // Does intentionally not require `processable_by`, so that the diagnostics become visible.
        template <typename Self, typename Observable>
        [[nodiscard]]
        static constexpr auto execute(Self&& self, Observable&& opt)
        {
            return detail::apply(
                std::forward<Self>(self).m_steps,
                [&]<typename First, typename... Others>(First&& first, Others&&... steps) {
                    return std::forward<First>(first)(
                        std::forward<Observable>(opt),
                        std::forward<Others>(steps)...);
                });
        }

        template <typename Self, typename... SuffixSteps>
        [[nodiscard]]
        static constexpr auto append(Self&& self, detail::step_storage<SuffixSteps...>&& suffixSteps)
        {
            using Appended = Pipeline<Steps..., SuffixSteps...>;

            return Appended{
                detail::concat(std::forward<Self>(self).m_steps, std::move(suffixSteps))};
        }
    };

    namespace detail
    {
        struct make_pipeline_fn
        {
            template <typename Step>
            [[nodiscard]]
            static constexpr Pipeline<Step> make(Step&& step)
            {
                return Pipeline<Step>{step_storage<Step>{{std::move(step)}}};
            }
        };
    }

    /**
     * \brief Creates a pipeline, which consists of the given step.
     * \relates Pipeline
     * \tparam Traits The policy struct, describing the behavior of the algorithm.
     * \tparam Action The action type.
     * \param step The algorithm instance.
     * \return A pipeline containing just the given step.
     * \details
     * This is the entry point for custom algorithms (see `gimo::BasicAlgorithm` for the requirements on the `Traits`).
     * The result can be composed with any other pipeline via `operator|`.
     */
    template <typename Traits, typename Action>
    [[nodiscard]]
    constexpr Pipeline<BasicAlgorithm<Traits, Action>> make_pipeline(BasicAlgorithm<Traits, Action> step)
    {
        return detail::make_pipeline_fn::make(std::move(step));
    }

    namespace detail
    {
        struct apply_fn
        {
            template <observable Observable, pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Observable&& opt, Pipeline&& steps) const
            {
                return std::remove_cvref_t<Pipeline>::execute(std::forward<Pipeline>(steps), std::forward<Observable>(opt));
            }

            template <pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Pipeline&& steps) const
            {
                return BoundBack<apply_fn, std::remove_cvref_t<Pipeline>>{std::forward<Pipeline>(steps)};
            }
        };
    }

    /**
     * \brief Function object, which applies an observable input on a pipeline.
     * \details
     * It supports the following forms:
     * - `gimo::apply(input, pipeline)`: Executes the pipeline with the given input and returns its result.
     * - `gimo::apply(pipeline)`: Returns a function object, which stores the pipeline and executes it for each input it's invoked with.
     *
     * If any step is not applicable on the input, the compilation fails with a message explaining the reason.
     * This is the major difference to directly invoking the pipeline, which is just not invocable with such inputs.
     * Hence, `gimo::apply(pipeline)` is a good choice for passing a pipeline to another function (e.g. `std::ranges::transform`),
     * while the plain pipeline should be used, if that function has to determine, whether it's invocable.
     */
    inline constexpr detail::apply_fn apply{};

    /**
     * \brief Applies an observable input on a pipeline.
     * \relates Pipeline
     * \tparam Observable The input type.
     * \tparam Pipeline The pipeline type.
     * \param opt The input value to process.
     * \param steps The pipeline to execute.
     * \return The result of the pipeline execution.
     * \details
     * This is equivalent to `gimo::apply(opt, steps)`. In particular, the input is not assigned to, despite the look of the operator.
     *
     * As `operator>>=` has a lower precedence than `operator|`, the whole pipeline is composed before it's executed:
     * \snippet Pipeline.cpp execution operator
     *
     * \note It also has a lower precedence than most other operators; thus, parentheses are required when the result is directly used
     * as an operand (e.g. `(input >>= pipeline) == 42`).
     */
    template <observable Observable, pipeline Pipeline>
    [[nodiscard]]
    constexpr auto operator>>=(Observable&& opt, Pipeline&& steps)
    {
        return apply(std::forward<Observable>(opt), std::forward<Pipeline>(steps));
    }
}

#endif
