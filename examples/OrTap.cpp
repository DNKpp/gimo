//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>

TEST_CASE(
    "or_tap observes the null case.",
    "[example][example::or_tap]")
{
    //! [observe null]
    int misses{};
    std::optional<int> const result = gimo::apply(
        std::optional<int>{},
        gimo::or_tap([&] { ++misses; }));

    CHECK(std::nullopt == result);
    CHECK(1 == misses);
    //! [observe null]
}
