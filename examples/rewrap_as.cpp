//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/raw-pointer.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <string_view>

TEST_CASE(
    "rewrap_as puts the value into a nullable of the specified template.",
    "[example][example::rewrap_as]")
{
    //! [rewrap into template]
    auto const pipeline = gimo::rewrap_as<std::optional>();

    int const value{42};
    std::optional<int> const result = gimo::apply(&value, pipeline);
    CHECK(42 == result);

    int const* const null{nullptr};
    std::optional<int> const empty = gimo::apply(null, pipeline);
    CHECK(std::nullopt == empty);
    //! [rewrap into template]
}

TEST_CASE(
    "rewrap_as constructs the value of the specified type from the input's value.",
    "[example][example::rewrap_as]")
{
    //! [rewrap into type]
    std::optional<std::string_view> const input{"Hello, World!"};

    std::optional<std::string> const result = gimo::apply(
        input,
        gimo::rewrap_as<std::optional<std::string>>());

    CHECK("Hello, World!" == result);
    //! [rewrap into type]
}
