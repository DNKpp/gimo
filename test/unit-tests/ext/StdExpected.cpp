//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/StdExpected.hpp"
#include "gimo_ext/StdOptional.hpp"
#include "gimo.hpp"

#include <optional>
#include <string>

#include "TestCommons.hpp"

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

    STATIC_CHECK(gimo::constructible_from_value<expected, int>);
}

TEST_CASE(
    "gimo::or_tap_error inspects the error of a std::expected and keeps it in its error state.",
    "[ext][algorithm]")
{
    using expected = std::expected<int, std::string>;

    mimicpp::Mock<void(std::string const&)> action{};
    auto const pipeline = gimo::or_tap_error(std::ref(action));

    SECTION("When an lvalue holds an error.")
    {
        expected const source{std::unexpect, "An error."};

        SCOPED_EXP action.expect_call(matches::instance(source.error()));
        expected const result = pipeline.apply(source);
        REQUIRE(!result.has_value());
        CHECK("An error." == result.error());
    }

    SECTION("When an rvalue holds an error.")
    {
        SCOPED_EXP action.expect_call("An error.");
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

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_else can promote a std::optional to a std::expected.",
    "[ext][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = std::expected<int, std::string>;

    mimicpp::Mock<expected()> action{};
    auto const pipeline = gimo::or_else(std::ref(action));
    STATIC_CHECK(gimo::processable_by<typename with_qualification::template type<std::optional<int>>, decltype(pipeline)>);

    SECTION("When a value is contained, it is transferred into the std::expected.")
    {
        std::optional opt{1337};

        decltype(auto) result = gimo::apply(with_qualification::cast(opt), pipeline);
        STATIC_CHECK(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(1337 == *result);
    }

    SECTION("When no value is contained, the action may explain the absence with an error.")
    {
        std::optional<int> opt{};

        SCOPED_EXP action.expect_call()
            and finally::returns(expected{std::unexpect, "No value."});

        decltype(auto) result = gimo::apply(with_qualification::cast(opt), pipeline);
        STATIC_CHECK(std::same_as<expected, decltype(result)>);
        REQUIRE(!result.has_value());
        CHECK("No value." == result.error());
    }

    SECTION("When no value is contained, the action may recover with a fallback value.")
    {
        std::optional<int> opt{};

        SCOPED_EXP action.expect_call()
            and finally::returns(expected{42});

        decltype(auto) result = gimo::apply(with_qualification::cast(opt), pipeline);
        STATIC_CHECK(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}
