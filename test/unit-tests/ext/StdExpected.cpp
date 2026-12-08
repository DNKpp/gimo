//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/StdExpected.hpp"
#include "gimo.hpp"

TEST_CASE(
    "std::expected satisfies the gimo::expected_like requirements.",
    "[ext]")
{
    using expected = std::expected<int, std::string>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const>);
    STATIC_CHECK(gimo::expected_like<expected&>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::expected_like<expected&&>);
    STATIC_CHECK(gimo::expected_like<expected const&&>);

    STATIC_CHECK(gimo::nullable<expected>);
    STATIC_CHECK(gimo::nullable<expected const>);
    STATIC_CHECK(gimo::nullable<expected&>);
    STATIC_CHECK(gimo::nullable<expected const&>);
    STATIC_CHECK(gimo::nullable<expected&&>);
    STATIC_CHECK(gimo::nullable<expected const&&>);
}

TEST_CASE(
    "gimo::or_else with void action keeps a std::expected in its error state.",
    "[ext][algorithm]")
{
    using expected = std::expected<int, std::string>;

    mimicpp::Mock<void()> action{};
    auto const pipeline = gimo::or_else(std::ref(action));

    SECTION("When an lvalue holds an error.")
    {
        expected const source{std::unexpect, "An error."};

        SCOPED_EXP action.expect_call();
        expected const result = pipeline.apply(source);
        REQUIRE(!result.has_value());
        CHECK("An error." == result.error());
    }

    SECTION("When an rvalue holds an error.")
    {
        SCOPED_EXP action.expect_call();
        expected const result = pipeline.apply(expected{std::unexpect, "An error."});
        REQUIRE(!result.has_value());
        CHECK("An error." == result.error());
    }

    SECTION("When a value is contained.")
    {
        expected const result = pipeline.apply(expected{1337});
        REQUIRE(result.has_value());
        CHECK(1337 == *result);
    }
}
