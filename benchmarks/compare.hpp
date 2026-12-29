//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_BENCHMARKS_COMPARE_HPP
#define GIMO_BENCHMARKS_COMPARE_HPP

#pragma once

#include <nanobench.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace benchmarks
{
    template <typename T>
    [[nodiscard]]
    T make_value(std::size_t index);

    template <>
    [[nodiscard]]
    inline int make_value<int>(std::size_t const index)
    {
        return static_cast<int>(index % 1000u);
    }

    // The strings exceed any small-string buffer, so that an accidental copy becomes visible as an additional allocation.
    // They start with a number, except for each fourth one.
    template <>
    [[nodiscard]]
    inline std::string make_value<std::string>(std::size_t const index)
    {
        std::string const number = index % 4u == 0u
                                     ? "n/a"
                                     : std::to_string(index);

        return "  " + number + " and some trailing text, which is not of interest";
    }

    // The engaged inputs are shuffled, so that the branch-predictor can not simply learn a pattern.
    // The seed is fixed, to keep separate runs comparable.
    template <typename T>
    [[nodiscard]]
    std::vector<std::optional<T>> make_inputs(std::size_t const count, std::size_t const engagedPercent)
    {
        std::vector<std::optional<T>> inputs(count);
        for (std::size_t i{0u}; i < count * engagedPercent / 100u; ++i)
        {
            inputs[i] = make_value<T>(i);
        }

        std::mt19937 generator{1337u};
        std::shuffle(inputs.begin(), inputs.end(), generator);

        return inputs;
    }

    /**
     * \brief Compares four equivalent implementations, with the handwritten one as the baseline.
     * \tparam T The value-type of the inputs.
     * \details Each implementation receives an lvalue `std::optional<T>` and must yield the same result.
     * `gimo` composes its pipeline on each invocation, while `gimoConstexpr` uses a pre-constructed one.
     * The inputs are exclusive to the implementation and reused for each iteration.
     * Thus, an implementation may consume its input, if it assigns an equivalent one afterwards (and returns a reference to it).
     */
    template <typename T, typename Handwritten, typename Std, typename Gimo, typename GimoConstexpr>
    void compare(
        std::string const& name,
        Handwritten const handwritten,
        Std const std,
        Gimo const gimo,
        GimoConstexpr const gimoConstexpr)
    {
        constexpr std::size_t inputCount{1024u};

        for (std::size_t const engagedPercent : {100u, 50u, 0u})
        {
            std::string const title = name + ", " + std::to_string(engagedPercent) + "% engaged";
            auto const inputs = make_inputs<T>(inputCount, engagedPercent);

            for (auto const& input : inputs)
            {
                auto handwrittenInput = input;
                auto stdInput = input;
                auto gimoInput = input;
                auto gimoConstexprInput = input;

                auto const expected = handwritten(handwrittenInput);
                if (std(stdInput) != expected
                    || gimo(gimoInput) != expected
                    || gimoConstexpr(gimoConstexprInput) != expected)
                {
                    throw std::logic_error{"The implementations yield different results: " + title};
                }
            }

            ankerl::nanobench::Bench bench{};
            bench.title(title)
                .relative(true)
                .batch(inputCount)
                .unit("element")
                .warmup(100u)
                .epochs(21u)
                .minEpochTime(std::chrono::milliseconds{30});

            auto const run = [&](char const* const label, auto const& implementation) {
                auto ownInputs = inputs;
                bench.run(
                    label,
                    [&] {
                        for (auto& input : ownInputs)
                        {
                            auto&& result = implementation(input);
                            ankerl::nanobench::doNotOptimizeAway(result);
                        }
                    });
            };

            run("handwritten", handwritten);
            run("std", std);
            run("gimo", gimo);
            run("gimo, constexpr pipeline", gimoConstexpr);
        }
    }
}

#endif
