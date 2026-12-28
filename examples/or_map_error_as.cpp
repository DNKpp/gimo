//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-error-code.hpp>
#include <gimo_ext/std-expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <functional>
#include <string>
#include <system_error>

TEST_CASE(
    "or_map_error_as stores the transformed error in a fallible of the specified template.",
    "[example][example::or_map_error_as]")
{
    //! [map into template]
    auto const pipeline = gimo::or_map_error_as<std::expected>([](std::error_code const& error) { return error.value(); });

    std::expected<void, int> const failed = gimo::apply(
        std::error_code{42, std::generic_category()},
        pipeline);
    CHECK(42 == failed.error());

    std::expected<void, int> const succeeded = gimo::apply(std::error_code{}, pipeline);
    CHECK(succeeded.has_value());
    //! [map into template]
}

namespace
{
    //! [error type]
    struct MyError
    {
        std::string message{};

        explicit MyError(std::error_code const& error)
            : message{"code " + std::to_string(error.value())}
        {
        }
    };

    //! [error type]
}

TEST_CASE(
    "or_map_error_as constructs the error of the specified type from the action's result.",
    "[example][example::or_map_error_as]")
{
    //! [map into type]
    std::expected<int, std::error_code> const input{
        std::unexpect,
        std::error_code{42, std::generic_category()}
    };

    std::expected<int, MyError> const result = gimo::apply(
        input,
        gimo::or_map_error_as<std::expected<int, MyError>>(std::identity{}));

    CHECK("code 42" == result.error().message);
    //! [map into type]
}
