//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_PIPELINE_HPP
#define GIMO_PIPELINE_HPP

#pragma once

#include "gimo/Common.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <functional>
#include <tuple>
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
        template <typename Nullable, typename ConstRefSource, typename... Steps>
        struct is_processable_by_impl
            : public std::bool_constant<0u == sizeof...(Steps)>
        {
        };

        template <typename Nullable, typename ConstRefSource, typename Last>
            requires applicable_to<Nullable, const_ref_like_t<ConstRefSource, Last>>
        struct is_processable_by_impl<Nullable, ConstRefSource, Last>
            : public std::true_type
        {
        };

        template <typename Nullable, typename ConstRefSource, typename First, typename Next, typename... Rest>
            requires applicable_as_intermediate_step<Nullable, const_ref_like_t<ConstRefSource, First>>
        struct is_processable_by_impl<Nullable, ConstRefSource, First, Next, Rest...>
            : public is_processable_by_impl<
                  step_output_t<Nullable, const_ref_like_t<ConstRefSource, First>>,
                  ConstRefSource,
                  Next,
                  Rest...>
        {
        };

        template <typename Nullable, typename Pipeline, typename StepList = std::remove_cvref_t<Pipeline>>
        struct is_processable_by;

        template <typename Nullable, typename ConstRefSource, typename... Steps>
        struct is_processable_by<Nullable, ConstRefSource, Pipeline<Steps...>>
            : public is_processable_by_impl<Nullable, ConstRefSource, Steps...>
        {
        };
    }

    /**
     * \brief Evaluates whether a `Nullable` type can be processed by the entire pipeline.
     * \tparam Nullable The nullable type.
     * \tparam Pipeline A `Pipeline` specialization.
     */
    template <typename Nullable, typename Pipeline>
    concept processable_by = nullable<Nullable>
                          && pipeline<Pipeline>
                          && detail::is_processable_by<Nullable, Pipeline>::value;

    namespace detail
    {
        struct apply_fn;
    }

    /**
     * \brief A composite object representing a sequence of monadic operations.
     * \tparam Steps The sequence of algorithm types contained in this pipeline.
     * \details
     * Pipelines are created by chaining algorithms (like `and_map` or `and_then`) and are executed by `gimo::apply`.
     *
     * A pipeline is also an invocable object, which accepts exactly those nullables it can process (see `gimo::processable_by`).
     * Thus, it can be used like any other function object (e.g. as an action of another pipeline).
     * \note Prefer `gimo::apply` for the direct execution, as it explains why an input can not be processed.
     * \details
     *
     * The result of a pipeline is always returned by value, but all steps in between just pass on references.
     * Thus, an input is never copied or moved, unless an algorithm or one of the actions actually requires that.
     * A step may either pass on its input or a new object, depending on the state. In that case, the next step receives
     * - an rvalue-ref, if the input is an rvalue,
     * - a const lvalue-ref, if the input is an lvalue.
     */
    template <typename... Steps>
    class Pipeline
    {
        template <typename... Others>
        friend class Pipeline;

        friend struct detail::apply_fn;

    public:
        /**
         * \brief Constructs a pipeline from a tuple of steps.
         * \param steps The tuple containing the algorithm instances.
         */
        [[nodiscard]]
        explicit constexpr Pipeline(std::tuple<Steps...> steps)
            : m_Steps{std::move(steps)}
        {
        }

        /**
         * \brief Executes the pipeline with the given input.
         * \tparam Nullable The input type.
         * \param opt The input value to process.
         * \return The result of the pipeline execution.
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) &
        {
            return execute(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline const&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) const&
        {
            return execute(*this, std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline&&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) &&
        {
            return execute(std::move(*this), std::forward<Nullable>(opt));
        }

        /**
         * \copydoc operator()
         */
        template <typename Nullable>
            requires processable_by<Nullable, Pipeline const&&>
        [[nodiscard]]
        constexpr auto operator()(Nullable&& opt) const&&
        {
            return execute(std::move(*this), std::forward<Nullable>(opt));
        }

        /**
         * \brief Appends another pipeline to the end of this one.
         * \tparam SuffixSteps The steps of the appended pipeline.
         * \return A new Pipeline containing all steps from both pipelines.
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) const&
        {
            return append(*this, std::move(suffix.m_Steps));
        }

        /**
         * \copydoc append
         */
        template <typename... SuffixSteps>
        constexpr auto append(Pipeline<SuffixSteps...> suffix) &&
        {
            return append(std::move(*this), std::move(suffix.m_Steps));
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
         * \copydoc operator|
         */
        template <typename... SuffixSteps>
        [[nodiscard]]
        friend constexpr auto operator|(Pipeline&& prefix, Pipeline<SuffixSteps...> suffix)
        {
            return std::move(prefix).append(std::move(suffix));
        }

    private:
        std::tuple<Steps...> m_Steps{};

        // Does intentionally not require `processable_by`, so that the diagnostics become visible.
        template <typename Self, typename Nullable>
        [[nodiscard]]
        static constexpr auto execute(Self&& self, Nullable&& opt)
        {
            return std::apply(
                [&]<typename First, typename... Others>(First&& first, Others&&... steps) {
                    return std::invoke(
                        std::forward<First>(first),
                        std::forward<Nullable>(opt),
                        std::forward<Others>(steps)...);
                },
                std::forward<Self>(self).m_Steps);
        }

        template <typename Self, typename... SuffixSteps>
        [[nodiscard]]
        static constexpr auto append(Self&& self, std::tuple<SuffixSteps...>&& suffixSteps)
        {
            using Appended = Pipeline<Steps..., SuffixSteps...>;

            return Appended{
                std::tuple_cat(std::forward<Self>(self).m_Steps, std::move(suffixSteps))};
        }
    };

    namespace detail
    {
        template <pipeline Pipeline>
        class BoundPipeline;

        struct apply_fn
        {
            template <nullable Nullable, pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt, Pipeline&& steps) const
            {
                return std::remove_cvref_t<Pipeline>::execute(std::forward<Pipeline>(steps), std::forward<Nullable>(opt));
            }

            template <pipeline Pipeline>
            [[nodiscard]]
            constexpr auto operator()(Pipeline&& steps) const
            {
                return BoundPipeline<std::remove_cvref_t<Pipeline>>{std::forward<Pipeline>(steps)};
            }
        };

        /**
         * \brief Function object, which applies its input on the stored pipeline via `gimo::apply`.
         */
        template <pipeline Pipeline>
        class BoundPipeline
        {
        public:
            [[nodiscard]]
            explicit constexpr BoundPipeline(Pipeline pipeline)
                : m_Pipeline{std::move(pipeline)}
            {
            }

            template <nullable Nullable>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt) &
            {
                return apply_fn{}(std::forward<Nullable>(opt), m_Pipeline);
            }

            template <nullable Nullable>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt) const&
            {
                return apply_fn{}(std::forward<Nullable>(opt), m_Pipeline);
            }

            template <nullable Nullable>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt) &&
            {
                return apply_fn{}(std::forward<Nullable>(opt), std::move(m_Pipeline));
            }

            template <nullable Nullable>
            [[nodiscard]]
            constexpr auto operator()(Nullable&& opt) const&&
            {
                return apply_fn{}(std::forward<Nullable>(opt), std::move(m_Pipeline));
            }

        private:
            Pipeline m_Pipeline;
        };
    }

    /**
     * \brief Function object, which applies a nullable input on a pipeline.
     * \relates Pipeline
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
     * \brief Applies a nullable input on a pipeline.
     * \relates Pipeline
     * \tparam Nullable The input type.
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
    template <nullable Nullable, pipeline Pipeline>
    [[nodiscard]]
    constexpr auto operator>>=(Nullable&& opt, Pipeline&& steps)
    {
        return apply(std::forward<Nullable>(opt), std::forward<Pipeline>(steps));
    }
}

#endif
