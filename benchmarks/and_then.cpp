//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "compare.hpp"

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <optional>
#include <string>
#include <utility>

namespace
{
    void run_int()
    {
        constexpr auto toFloat = [](int const x) { return std::optional{static_cast<float>(x) + 1.f}; };
        constexpr auto toShort = [](float const x) { return std::optional{static_cast<short>(x)}; };
        constexpr auto toDouble = [](short const x) { return std::optional{static_cast<double>(x) * 0.5}; };

        static constexpr auto pipeline = gimo::and_then(toFloat) | gimo::and_then(toShort) | gimo::and_then(toDouble);

        benchmarks::compare<int>(
            "and_then x3, int",
            [](std::optional<int> const& input) -> std::optional<double> {
                if (input)
                {
                    float const first = static_cast<float>(*input) + 1.f;
                    short const second = static_cast<short>(first);
                    return static_cast<double>(second) * 0.5;
                }

                return std::nullopt;
            },
            [=](std::optional<int> const& input) {
                return input.and_then(toFloat).and_then(toShort).and_then(toDouble);
            },
            [=](std::optional<int> const& input) {
                return input >>= gimo::and_then(toFloat) | gimo::and_then(toShort) | gimo::and_then(toDouble);
            },
            [](std::optional<int> const& input) {
                return input >>= pipeline;
            });
    }

    // The strings are moved through the chain and back into their slot; thus, no implementation has to allocate.
    void run_string()
    {
        constexpr auto first = [](std::string&& value) {
            ++value[0];
            return std::optional{std::move(value)};
        };
        constexpr auto second = [](std::string&& value) {
            ++value[1];
            return std::optional{std::move(value)};
        };
        constexpr auto third = [](std::string&& value) {
            ++value[2];
            return std::optional{std::move(value)};
        };

        static constexpr auto pipeline = gimo::and_then(first) | gimo::and_then(second) | gimo::and_then(third);

        benchmarks::compare<std::string>(
            "and_then x3, moved std::string",
            [](std::optional<std::string>& input) -> auto& {
                if (input)
                {
                    ++(*input)[0];
                    ++(*input)[1];
                    ++(*input)[2];
                }

                return input;
            },
            [=](std::optional<std::string>& input) -> auto& {
                return input = std::move(input).and_then(first).and_then(second).and_then(third);
            },
            [=](std::optional<std::string>& input) -> auto& {
                return input = std::move(input) >>= gimo::and_then(first) | gimo::and_then(second) | gimo::and_then(third);
            },
            [](std::optional<std::string>& input) -> auto& {
                return input = std::move(input) >>= pipeline;
            });
    }
}

namespace benchmarks
{
    void and_then()
    {
        run_int();
        run_string();
    }
}
