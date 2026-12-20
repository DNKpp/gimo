//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/RawPointer.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

TEST_CASE(
    "and_then chains operations, which may fail.",
    "[example][example::and_then]")
{
    //! [chain fallible operations]
    auto const half = [](int const value) {
        return value % 2 == 0
                 ? std::optional{value / 2}
                 : std::nullopt;
    };
    auto const pipeline = gimo::and_then(half) | gimo::and_then(half);

    CHECK(3 == gimo::apply(std::optional{12}, pipeline));
    CHECK(std::nullopt == gimo::apply(std::optional{6}, pipeline));
    CHECK(std::nullopt == gimo::apply(std::optional<int>{}, pipeline));
    //! [chain fallible operations]
}

TEST_CASE(
    "and_then lets the action choose the resulting nullable.",
    "[example][example::and_then]")
{
    //! [choose the nullable]
    auto const pipeline = gimo::and_then([](int const value) { return std::optional{std::to_string(value)}; });

    int const value{42};
    std::optional<std::string> const result = gimo::apply(&value, pipeline);
    CHECK("42" == result);

    int const* const null{};
    CHECK(std::nullopt == gimo::apply(null, pipeline));
    //! [choose the nullable]
}
