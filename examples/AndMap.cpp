//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

TEST_CASE(
    "and_map transforms the contained value.",
    "[example][example::and_map]")
{
    //! [map value]
    auto const pipeline = gimo::and_map([](int const value) { return std::to_string(value); });

    std::optional<std::string> const result = gimo::apply(std::optional{1337}, pipeline);
    CHECK("1337" == result);

    std::optional<std::string> const empty = gimo::apply(std::optional<int>{}, pipeline);
    CHECK(std::nullopt == empty);
    //! [map value]
}

TEST_CASE(
    "and_map can be chained.",
    "[example][example::and_map]")
{
    //! [chain maps]
    std::optional<std::string> const result = gimo::apply(
        std::optional{42},
        gimo::and_map([](int const value) { return 2 * value; })
            | gimo::and_map([](int const value) { return std::to_string(value); }));

    CHECK("84" == result);
    //! [chain maps]
}
