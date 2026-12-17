//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdExpected.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <optional>
#include <string>

TEST_CASE(
    "or_else can promote a nullable to an expected-like.",
    "[example][example::or_else]")
{
    //! [promote to expected]
    std::expected<int, std::string> const result = gimo::apply(
        std::optional<int>{},
        gimo::or_else([] { return std::expected<int, std::string>{std::unexpect, "No value."}; }));

    CHECK("No value." == result.error());
    //! [promote to expected]
}
