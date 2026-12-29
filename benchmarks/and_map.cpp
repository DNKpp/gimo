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
        constexpr auto toFloat = [](int const x) { return static_cast<float>(x) + 1.f; };
        constexpr auto toShort = [](float const x) { return static_cast<short>(x); };
        constexpr auto toDouble = [](short const x) { return static_cast<double>(x) * 0.5; };

        static constexpr auto pipeline = gimo::and_map(toFloat) | gimo::and_map(toShort) | gimo::and_map(toDouble);

        benchmarks::compare<int>(
            "and_map x3, int",
            [=](std::optional<int> const& input) -> std::optional<double> {
                if (input)
                {
                    return toDouble(toShort(toFloat(*input)));
                }

                return std::nullopt;
            },
            [=](std::optional<int> const& input) {
                return input.transform(toFloat).transform(toShort).transform(toDouble);
            },
            [=](std::optional<int> const& input) {
                return input >>= gimo::and_map(toFloat) | gimo::and_map(toShort) | gimo::and_map(toDouble);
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
            return std::string{std::move(value)};
        };
        constexpr auto second = [](std::string&& value) {
            ++value[1];
            return std::string{std::move(value)};
        };
        constexpr auto third = [](std::string&& value) {
            ++value[2];
            return std::string{std::move(value)};
        };

        static constexpr auto pipeline = gimo::and_map(first) | gimo::and_map(second) | gimo::and_map(third);

        benchmarks::compare<std::string>(
            "and_map x3, moved std::string",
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
                return input = std::move(input).transform(first).transform(second).transform(third);
            },
            [=](std::optional<std::string>& input) -> auto& {
                return input = std::move(input) >>= gimo::and_map(first) | gimo::and_map(second) | gimo::and_map(third);
            },
            [](std::optional<std::string>& input) -> auto& {
                return input = std::move(input) >>= pipeline;
            });
    }
}

namespace benchmarks
{
    void and_map()
    {
        run_int();
        run_string();
    }
}
