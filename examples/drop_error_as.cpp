//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-expected.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <optional>
#include <string>

TEST_CASE(
    "drop_error_as drops the error and stores the value in a nullable of the specified template.",
    "[example][example::drop_error_as]")
{
    //! [drop into template]
    auto const pipeline = gimo::drop_error_as<std::optional>();

    std::optional<int> const succeeded = gimo::apply(std::expected<int, std::string>{42}, pipeline);
    CHECK(42 == succeeded);

    std::optional<int> const failed = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "An error."},
        pipeline);
    CHECK(std::nullopt == failed);
    //! [drop into template]
}

TEST_CASE(
    "drop_error_as drops the error and stores the value in the specified nullable.",
    "[example][example::drop_error_as]")
{
    //! [drop into type]
    std::optional<int> const result = gimo::apply(
        std::expected<int, std::string>{42},
        gimo::drop_error_as<std::optional<int>>());

    CHECK(42 == result);
    //! [drop into type]
}
