//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <vector>

TEST_CASE(
    "and_tap observes the contained value.",
    "[example][example::and_tap]")
{
    //! [observe value]
    std::vector<int> observed{};
    std::optional<int> const result = gimo::apply(
        std::optional{42},
        gimo::and_tap([&](int const value) { observed.emplace_back(value); }));

    CHECK(42 == result);
    CHECK(std::vector{42} == observed);
    //! [observe value]
}
