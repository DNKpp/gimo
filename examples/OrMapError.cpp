//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdExpected.hpp"

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <string>

TEST_CASE(
    "or_map_error transforms the error.",
    "[example][example::or_map_error]")
{
    //! [map error]
    auto const pipeline = gimo::or_map_error([](int const code) { return "Error code: " + std::to_string(code); });

    std::expected<float, std::string> const failed = gimo::apply(
        std::expected<float, int>{std::unexpect, 404},
        pipeline);
    CHECK("Error code: 404" == failed.error());

    std::expected<float, std::string> const succeeded = gimo::apply(
        std::expected<float, int>{4.2f},
        pipeline);
    CHECK(4.2f == succeeded);
    //! [map error]
}
