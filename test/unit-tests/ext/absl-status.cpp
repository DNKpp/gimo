//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/absl-status.hpp>

#include <concepts>
#include <functional>
#include <string>

TEST_CASE(
    "absl::Status satisfies the gimo::status_like requirements.",
    "[ext][absl::Status]")
{
    STATIC_CHECK(gimo::status_like<absl::Status>);
    STATIC_CHECK(gimo::status_like<absl::Status const>);
    STATIC_CHECK(gimo::status_like<absl::Status&>);
    STATIC_CHECK(gimo::status_like<absl::Status const&>);
    STATIC_CHECK(gimo::status_like<absl::Status&&>);
    STATIC_CHECK(gimo::status_like<absl::Status const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<absl::Status>);

    STATIC_CHECK(gimo::constructible_from_value<absl::Status, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<absl::Status, int>);
    STATIC_CHECK(gimo::constructible_from_error<absl::Status, absl::Status>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<absl::Status, absl::StatusCode>);

    STATIC_CHECK_FALSE(gimo::rebindable_value_to<absl::Status, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<absl::Status, int>);
}

TEST_CASE(
    "The error of absl::Status is read by reference and is only mutable for rvalues.",
    "[ext][absl::Status]")
{
    using gimo::detail::error_result_t;

    STATIC_CHECK(std::same_as<absl::Status const&, error_result_t<absl::Status&>>);
    STATIC_CHECK(std::same_as<absl::Status const&, error_result_t<absl::Status const&>>);
    STATIC_CHECK(std::same_as<absl::Status&&, error_result_t<absl::Status&&>>);
    STATIC_CHECK(std::same_as<absl::Status const&, error_result_t<absl::Status const&&>>);
}

TEST_CASE(
    "absl::Status has a value, if it denotes success.",
    "[ext][absl::Status]")
{
    CHECK(gimo::detail::has_value(absl::Status{}));
    CHECK(gimo::detail::has_value(absl::OkStatus()));
    CHECK_FALSE(gimo::detail::has_value(absl::NotFoundError("An error.")));
}

TEMPLATE_LIST_TEST_CASE(
    "absl::Status can be processed by a pipeline.",
    "[ext][absl::Status]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = gimo::testing::ExpectedFake<int, absl::Status>;

    mimicpp::Mock<absl::Status()> validate{};
    mimicpp::Mock<absl::Status(absl::Status const&)> recover{};
    mimicpp::Mock<void(absl::Status const&)> onError{};
    auto const pipeline = gimo::and_then(std::ref(validate))
                        | gimo::or_else_error(std::ref(recover))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_then([] { return expected{42}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<absl::Status>, decltype(pipeline)>);

    auto const first = absl::NotFoundError("first");
    auto const second = absl::InternalError("second");

    SECTION("When all steps succeed, the value is yielded.")
    {
        absl::Status source{};

        SCOPED_EXP validate.expect_call()
            and finally::returns(absl::Status{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        absl::Status source{};

        mimicpp::ScopedSequence sequence{};
        sequence += validate.expect_call()
                and finally::returns(first);
        sequence += recover.expect_call(first)
                and finally::returns(second);
        sequence += onError.expect_call(second);

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(second == result.error());
    }

    SECTION("When the input already holds an error, it can be recovered.")
    {
        absl::Status source{first};

        SCOPED_EXP recover.expect_call(first)
            and finally::returns(absl::Status{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "absl::Status can be constructed from other fallibles.",
    "[ext][absl::Status]")
{
    SECTION("When the input holds an error, that error is propagated.")
    {
        using source = gimo::testing::ExpectedFake<int, absl::Status>;

        auto const error = absl::NotFoundError("An error.");
        auto const algorithm = gimo::and_then([](int const /*value*/) { return absl::Status{}; });

        decltype(auto) result = gimo::apply(source::from_error(error), algorithm);
        STATIC_REQUIRE(std::same_as<absl::Status, decltype(result)>);
        CHECK(error == result);
    }

    SECTION("When the input succeeded, success is propagated.")
    {
        using source = gimo::testing::ExpectedFake<void, std::string>;

        auto const algorithm = gimo::or_else_error([](std::string const& /*error*/) { return absl::NotFoundError("An error."); });

        decltype(auto) result = gimo::apply(source{}, algorithm);
        STATIC_REQUIRE(std::same_as<absl::Status, decltype(result)>);
        CHECK(absl::Status{} == result);
    }
}
