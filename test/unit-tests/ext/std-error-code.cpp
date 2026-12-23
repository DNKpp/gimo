//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/std-error-code.hpp>

#include <concepts>
#include <functional>
#include <string>
#include <system_error>

TEST_CASE(
    "std::error_code satisfies the gimo::status_like requirements.",
    "[ext][std::error_code]")
{
    STATIC_CHECK(gimo::status_like<std::error_code>);
    STATIC_CHECK(gimo::status_like<std::error_code const>);
    STATIC_CHECK(gimo::status_like<std::error_code&>);
    STATIC_CHECK(gimo::status_like<std::error_code const&>);
    STATIC_CHECK(gimo::status_like<std::error_code&&>);
    STATIC_CHECK(gimo::status_like<std::error_code const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<std::error_code>);

    STATIC_CHECK(gimo::constructible_from_value<std::error_code, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<std::error_code, int>);
    STATIC_CHECK(gimo::constructible_from_error<std::error_code, std::error_code>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<std::error_code, std::errc>);

    STATIC_CHECK_FALSE(gimo::rebindable_value_to<std::error_code, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<std::error_code, int>);
}

TEST_CASE(
    "std::error_code has a value, if it denotes success.",
    "[ext][std::error_code]")
{
    CHECK(gimo::detail::has_value(std::error_code{}));
    CHECK(gimo::detail::has_value(std::error_code{0, std::system_category()}));
    CHECK_FALSE(gimo::detail::has_value(std::make_error_code(std::errc::io_error)));
}

TEMPLATE_LIST_TEST_CASE(
    "std::error_code can be processed by a pipeline.",
    "[ext][std::error_code]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = gimo::testing::ExpectedFake<int, std::error_code>;

    mimicpp::Mock<std::error_code()> validate{};
    mimicpp::Mock<std::error_code(std::error_code const&)> recover{};
    mimicpp::Mock<void(std::error_code const&)> onError{};
    auto const pipeline = gimo::and_then(std::ref(validate))
                        | gimo::or_else_error(std::ref(recover))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_then([] { return expected{42}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::error_code>, decltype(pipeline)>);

    auto const ioError = std::make_error_code(std::errc::io_error);
    auto const timedOut = std::make_error_code(std::errc::timed_out);

    SECTION("When all steps succeed, the value is yielded.")
    {
        std::error_code source{};

        SCOPED_EXP validate.expect_call()
            and finally::returns(std::error_code{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        std::error_code source{};

        mimicpp::ScopedSequence sequence{};
        sequence += validate.expect_call()
                and finally::returns(ioError);
        sequence += recover.expect_call(ioError)
                and finally::returns(timedOut);
        sequence += onError.expect_call(timedOut);

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(timedOut == result.error());
    }

    SECTION("When the input already holds an error, it can be recovered.")
    {
        std::error_code source{ioError};

        SCOPED_EXP recover.expect_call(ioError)
            and finally::returns(std::error_code{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "std::error_code can be constructed from other fallibles.",
    "[ext][std::error_code]")
{
    SECTION("When the input holds an error, that error is propagated.")
    {
        using source = gimo::testing::ExpectedFake<int, std::error_code>;

        auto const error = std::make_error_code(std::errc::io_error);
        auto const algorithm = gimo::and_then([](int const /*value*/) { return std::error_code{}; });

        decltype(auto) result = gimo::apply(source::from_error(error), algorithm);
        STATIC_REQUIRE(std::same_as<std::error_code, decltype(result)>);
        CHECK(error == result);
    }

    SECTION("When the input succeeded, success is propagated.")
    {
        using source = gimo::testing::ExpectedFake<void, std::string>;

        auto const algorithm = gimo::or_else_error([](std::string const& /*error*/) { return std::make_error_code(std::errc::io_error); });

        decltype(auto) result = gimo::apply(source{}, algorithm);
        STATIC_REQUIRE(std::same_as<std::error_code, decltype(result)>);
        CHECK(std::error_code{} == result);
    }
}
