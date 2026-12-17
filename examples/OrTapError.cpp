//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdExpected.hpp"

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <string>
#include <vector>

TEST_CASE(
    "or_tap_error observes the error.",
    "[example][example::or_tap_error]")
{
    //! [observe error]
    std::vector<std::string> observed{};
    std::expected<int, std::string> const result = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "An error."},
        gimo::or_tap_error([&](std::string const& error) { observed.emplace_back(error); }));

    CHECK("An error." == result.error());
    CHECK(std::vector<std::string>{"An error."} == observed);
    //! [observe error]
}
