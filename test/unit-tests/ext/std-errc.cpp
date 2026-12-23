//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/std-errc.hpp>
#include <gimo_ext/std-error-code.hpp>

#include <concepts>
#include <functional>
#include <string>
#include <system_error>

TEST_CASE(
    "std::errc satisfies the gimo::status_like requirements.",
    "[ext][std::errc]")
{
    STATIC_CHECK(gimo::status_like<std::errc>);
    STATIC_CHECK(gimo::status_like<std::errc const>);
    STATIC_CHECK(gimo::status_like<std::errc&>);
    STATIC_CHECK(gimo::status_like<std::errc const&>);
    STATIC_CHECK(gimo::status_like<std::errc&&>);
    STATIC_CHECK(gimo::status_like<std::errc const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<std::errc>);

    STATIC_CHECK(gimo::constructible_from_value<std::errc, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<std::errc, int>);
    STATIC_CHECK(gimo::constructible_from_error<std::errc, std::errc>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<std::errc, std::error_code>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<std::errc, int>);

    STATIC_CHECK_FALSE(gimo::rebindable_value_to<std::errc, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<std::errc, int>);
}

TEST_CASE(
    "std::errc has a value, if it denotes success.",
    "[ext][std::errc]")
{
    STATIC_CHECK(gimo::detail::has_value(std::errc{}));
    STATIC_CHECK_FALSE(gimo::detail::has_value(std::errc::io_error));
}

TEMPLATE_LIST_TEST_CASE(
    "std::errc can be processed by a pipeline.",
    "[ext][std::errc]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = gimo::testing::ExpectedFake<int, std::errc>;

    mimicpp::Mock<std::errc()> validate{};
    mimicpp::Mock<std::errc(std::errc)> recover{};
    mimicpp::Mock<void(std::errc)> onError{};
    auto const pipeline = gimo::and_then(std::ref(validate))
                        | gimo::or_else_error(std::ref(recover))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_then([] { return expected{42}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::errc>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        std::errc source{};

        SCOPED_EXP validate.expect_call()
            and finally::returns(std::errc{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        std::errc source{};

        mimicpp::ScopedSequence sequence{};
        sequence += validate.expect_call()
                and finally::returns(std::errc::io_error);
        sequence += recover.expect_call(std::errc::io_error)
                and finally::returns(std::errc::timed_out);
        sequence += onError.expect_call(std::errc::timed_out);

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(std::errc::timed_out == result.error());
    }

    SECTION("When the input already holds an error, it can be recovered.")
    {
        std::errc source{std::errc::io_error};

        SCOPED_EXP recover.expect_call(std::errc::io_error)
            and finally::returns(std::errc{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "std::errc can be converted to std::error_code.",
    "[ext][std::errc][std::error_code]")
{
    auto const convert = gimo::or_else_error([](std::errc const error) { return std::make_error_code(error); });

    decltype(auto) failure = gimo::apply(std::errc::io_error, convert);
    STATIC_REQUIRE(std::same_as<std::error_code, decltype(failure)>);
    CHECK(std::errc::io_error == failure);

    decltype(auto) success = gimo::apply(std::errc{}, convert);
    CHECK(!success);
}

TEST_CASE(
    "std::errc can be constructed from other fallibles.",
    "[ext][std::errc]")
{
    SECTION("When the input holds an error, that error is propagated.")
    {
        using source = gimo::testing::ExpectedFake<int, std::errc>;

        auto const error = std::errc::io_error;
        auto const algorithm = gimo::and_then([](int const /*value*/) { return std::errc{}; });

        decltype(auto) result = gimo::apply(source::from_error(error), algorithm);
        STATIC_REQUIRE(std::same_as<std::errc, decltype(result)>);
        CHECK(error == result);
    }

    SECTION("When the input succeeded, success is propagated.")
    {
        using source = gimo::testing::ExpectedFake<void, std::string>;

        auto const algorithm = gimo::or_else_error([](std::string const& /*error*/) { return std::errc::io_error; });

        decltype(auto) result = gimo::apply(source{}, algorithm);
        STATIC_REQUIRE(std::same_as<std::errc, decltype(result)>);
        CHECK(std::errc{} == result);
    }
}
