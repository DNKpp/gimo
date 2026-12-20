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
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, void>);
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

TEST_CASE(
    "std::expected with void value-type satisfies the gimo::expected_like requirements.",
    "[ext]")
{
    using expected = std::expected<void, std::string>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::constructible_from_value<expected, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, int>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::expected with void value-type can be processed by a pipeline.",
    "[ext][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = std::expected<void, std::string>;

    mimicpp::Mock<void()> observer{};
    mimicpp::Mock<expected()> validate{};
    auto const pipeline = gimo::and_tap(std::ref(observer))
                        | gimo::and_then(std::ref(validate))
                        | gimo::or_map_error(&std::string::size)
                        | gimo::and_map([] { return 1337; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{};

        mimicpp::ScopedSequence sequence{};
        sequence += observer.expect_call();
        sequence += validate.expect_call()
                and finally::returns(expected{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::expected<int, std::size_t>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(1337 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{};

        SCOPED_EXP observer.expect_call();
        SCOPED_EXP validate.expect_call()
            and finally::returns(expected{std::unexpect, "Invalid."});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(8u == result.error());
    }

    SECTION("When the input already holds an error, no action is invoked.")
    {
        expected source{std::unexpect, "An error."};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }
}
