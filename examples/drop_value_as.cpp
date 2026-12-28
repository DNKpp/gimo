//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-error-code.hpp>
#include <gimo_ext/std-expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <string>
#include <system_error>

TEST_CASE(
    "drop_value_as drops the value and stores the error in a fallible of the specified template.",
    "[example][example::drop_value_as]")
{
    //! [drop into template]
    std::expected<void, std::string> const result = gimo::apply(
        std::expected<int, std::string>{std::unexpect, "An error."},
        gimo::drop_value_as<std::expected>());

    CHECK("An error." == result.error());
    //! [drop into template]
}

TEST_CASE(
    "drop_value_as drops the value and stores the error in the specified fallible.",
    "[example][example::drop_value_as]")
{
    //! [drop into type]
    auto const pipeline = gimo::drop_value_as<std::error_code>();

    std::error_code const succeeded = gimo::apply(std::expected<int, std::error_code>{42}, pipeline);
    CHECK(!succeeded);

    std::error_code const failed = gimo::apply(
        std::expected<int, std::error_code>{std::unexpect, std::make_error_code(std::errc::timed_out)},
        pipeline);
    CHECK(std::errc::timed_out == failed);
    //! [drop into type]
}
