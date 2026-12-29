//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "compare.hpp"

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <optional>
#include <string>

namespace
{
    template <typename T>
    void run(std::string const& name)
    {
        constexpr auto miss = [] { return std::optional<T>{}; };
        constexpr auto recover = [] { return std::optional<T>{benchmarks::make_value<T>(42u)}; };

        static constexpr auto pipeline = gimo::or_else(miss) | gimo::or_else(miss) | gimo::or_else(recover);

        benchmarks::compare<T>(
            name,
            [=](std::optional<T> const& input) -> std::optional<T> {
                if (input)
                {
                    return input;
                }

                return recover();
            },
            [=](std::optional<T> const& input) {
                return input.or_else(miss).or_else(miss).or_else(recover);
            },
            [=](std::optional<T> const& input) {
                return input >>= gimo::or_else(miss) | gimo::or_else(miss) | gimo::or_else(recover);
            },
            [](std::optional<T> const& input) {
                return input >>= pipeline;
            });
    }
}

namespace benchmarks
{
    void or_else()
    {
        run<int>("or_else x3, int");
        run<std::string>("or_else x3, std::string");
    }
}
