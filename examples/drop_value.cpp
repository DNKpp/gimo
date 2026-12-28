//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <string>

TEST_CASE(
    "drop_value drops the value, but keeps the error.",
    "[example][example::drop_value]")
{
    //! [drop value]
    std::expected<void, std::string> const succeeded = gimo::apply(
        std::expected<int, std::string>{42},
        gimo::drop_value());
    CHECK(succeeded.has_value());

    std::expected<void, std::string> const failed = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "An error."},
        gimo::drop_value());
    CHECK("An error." == failed.error());
    //! [drop value]
}
