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
    "or_else_error recovers depending on the error.",
    "[example][example::or_else_error]")
{
    //! [recover from error]
    constexpr auto pipeline = gimo::or_else_error([](std::string const& error) -> std::expected<int, std::string> {
        if (error == "Not found.")
        {
            return 42;
        }

        return std::unexpected{"Unrecoverable: " + error};
    });

    std::expected<int, std::string> const recovered = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "Not found."},
        pipeline);
    CHECK(42 == recovered);

    std::expected<int, std::string> const failed = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "Access denied."},
        pipeline);
    CHECK("Unrecoverable: Access denied." == failed.error());
    //! [recover from error]
}
