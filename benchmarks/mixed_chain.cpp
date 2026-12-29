//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "compare.hpp"

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <algorithm>
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace
{
    void run_int()
    {
        constexpr auto filter = [](int const value) {
            return value % 4 != 0
                     ? std::optional{value}
                     : std::nullopt;
        };
        constexpr auto modify = [](int const value) { return value * 3 + 1; };
        constexpr auto recover = [] { return std::optional{42}; };

        static constexpr auto pipeline = gimo::and_then(filter)
                                       | gimo::and_map(modify)
                                       | gimo::or_else(recover)
                                       | gimo::and_map(modify);

        benchmarks::compare<int>(
            "mixed chain, int",
            [=](std::optional<int> const& input) -> std::optional<int> {
                if (input && *input % 4 != 0)
                {
                    return modify(modify(*input));
                }

                return modify(42);
            },
            [=](std::optional<int> const& input) {
                return input.and_then(filter).transform(modify).or_else(recover).transform(modify);
            },
            [=](std::optional<int> const& input) {
                return input >>= gimo::and_then(filter)
                               | gimo::and_map(modify)
                               | gimo::or_else(recover)
                               | gimo::and_map(modify);
            },
            [](std::optional<int> const& input) {
                return input >>= pipeline;
            });
    }

    void run_parse()
    {
        constexpr auto trimLeft = [](std::string const& text) {
            std::string_view const view{text};
            return view.substr(std::min(view.find_first_not_of(' '), view.size()));
        };
        constexpr auto parse = [](std::string_view const text) -> std::optional<int> {
            int value{};
            if (std::from_chars(text.data(), text.data() + text.size(), value).ec == std::errc{})
            {
                return value;
            }

            return std::nullopt;
        };
        constexpr auto recover = [] { return std::optional{42}; };
        constexpr auto scale = [](int const value) { return static_cast<double>(value) * 0.5; };

        static constexpr auto pipeline = gimo::and_map(trimLeft)
                                       | gimo::and_then(parse)
                                       | gimo::or_else(recover)
                                       | gimo::and_map(scale);

        benchmarks::compare<std::string>(
            "mixed chain, parse std::string",
            [=](std::optional<std::string> const& input) -> std::optional<double> {
                if (input)
                {
                    if (auto const value = parse(trimLeft(*input)))
                    {
                        return scale(*value);
                    }
                }

                return scale(42);
            },
            [=](std::optional<std::string> const& input) {
                return input.transform(trimLeft).and_then(parse).or_else(recover).transform(scale);
            },
            [=](std::optional<std::string> const& input) {
                return input >>= gimo::and_map(trimLeft)
                               | gimo::and_then(parse)
                               | gimo::or_else(recover)
                               | gimo::and_map(scale);
            },
            [](std::optional<std::string> const& input) {
                return input >>= pipeline;
            });
    }
}

namespace benchmarks
{
    void mixed_chain()
    {
        run_int();
        run_parse();
    }
}
