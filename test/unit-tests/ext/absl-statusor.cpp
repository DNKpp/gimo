//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/absl-statusor.hpp>

#include <concepts>
#include <functional>
#include <string>

TEST_CASE(
    "absl::StatusOr satisfies the gimo::expected_like requirements.",
    "[ext][absl::StatusOr]")
{
    using expected = absl::StatusOr<int>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const>);
    STATIC_CHECK(gimo::expected_like<expected&>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::expected_like<expected&&>);
    STATIC_CHECK(gimo::expected_like<expected const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<expected>);

    STATIC_CHECK(gimo::constructible_from_error<expected, absl::Status>);
    STATIC_CHECK(gimo::rebindable_value_to<expected, float>);
    // The error-type is always absl::Status.
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, std::string>);

    STATIC_CHECK(gimo::constructible_from_value<expected, int>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, void>);
}

TEST_CASE(
    "Rebinding the value-type of absl::StatusOr to void yields absl::Status.",
    "[ext][absl::StatusOr]")
{
    using expected = absl::StatusOr<int>;

    STATIC_CHECK(std::same_as<absl::Status, gimo::rebind_value_t<expected, void>>);
    STATIC_CHECK(std::same_as<absl::StatusOr<float>, gimo::rebind_value_t<expected, float>>);
}

TEST_CASE(
    "absl::StatusOr of references is not supported.",
    "[ext][absl::StatusOr]")
{
    STATIC_CHECK_FALSE(gimo::observable<absl::StatusOr<int&>>);
}

TEMPLATE_LIST_TEST_CASE(
    "absl::StatusOr can be processed by a pipeline.",
    "[ext][absl::StatusOr][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = absl::StatusOr<int>;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void(absl::Status const&)> onError{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::and_then([](int const value) {
                              return value < 0
                                       ? expected{absl::InvalidArgumentError("Negative.")}
                                       : expected{value};
                          })
                        | gimo::and_map([](int const value) { return std::to_string(value); });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{21};

        SCOPED_EXP onValue.expect_call(21);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<absl::StatusOr<std::string>, decltype(result)>);
        REQUIRE(result.ok());
        CHECK("42" == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{-1};

        SCOPED_EXP onValue.expect_call(-1);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.ok());
        CHECK(absl::InvalidArgumentError("Negative.") == result.status());
    }

    SECTION("When the input already holds an error, it is propagated.")
    {
        expected source{absl::NotFoundError("An error.")};

        SCOPED_EXP onError.expect_call(absl::NotFoundError("An error."));
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.ok());
        CHECK(absl::NotFoundError("An error.") == result.status());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "absl::StatusOr and absl::Status can be used in the same pipeline.",
    "[ext][absl::StatusOr][absl::Status][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = absl::StatusOr<int>;

    mimicpp::Mock<absl::Status()> validate{};
    auto const toStatus = gimo::drop_value()
                        | gimo::and_then(std::ref(validate));
    auto const pipeline = toStatus
                        | gimo::and_map_as<absl::StatusOr>([] { return std::string{"value"}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(toStatus)>);
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When the value is dropped, success is yielded.")
    {
        expected source{42};

        SCOPED_EXP validate.expect_call()
            and finally::returns(absl::OkStatus());
        decltype(auto) result = gimo::apply(with_qualification::cast(source), toStatus);
        STATIC_REQUIRE(std::same_as<absl::Status, decltype(result)>);
        CHECK(result.ok());
    }

    SECTION("When all steps succeed, the new value is yielded.")
    {
        expected source{42};

        SCOPED_EXP validate.expect_call()
            and finally::returns(absl::OkStatus());
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<absl::StatusOr<std::string>, decltype(result)>);
        REQUIRE(result.ok());
        CHECK("value" == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{42};

        SCOPED_EXP validate.expect_call()
            and finally::returns(absl::InternalError("Invalid."));
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.ok());
        CHECK(absl::InternalError("Invalid.") == result.status());
    }

    SECTION("When the input already holds an error, it is propagated.")
    {
        expected source{absl::NotFoundError("An error.")};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.ok());
        CHECK(absl::NotFoundError("An error.") == result.status());
    }
}

TEST_CASE(
    "absl::StatusOr provides readable values, errors and value-states.",
    "[ext][absl::StatusOr]")
{
    using expected = absl::StatusOr<int>;

    STATIC_CHECK(gimo::readable_value<expected>);
    STATIC_CHECK(gimo::readable_value<expected const>);
    STATIC_CHECK(gimo::readable_value<expected&>);
    STATIC_CHECK(gimo::readable_value<expected const&>);
    STATIC_CHECK(gimo::readable_value<expected&&>);
    STATIC_CHECK(gimo::readable_value<expected const&&>);
    STATIC_CHECK(gimo::readable_error<expected>);
    STATIC_CHECK(gimo::readable_error<expected const>);
    STATIC_CHECK(gimo::readable_error<expected&>);
    STATIC_CHECK(gimo::readable_error<expected const&>);
    STATIC_CHECK(gimo::readable_error<expected&&>);
    STATIC_CHECK(gimo::readable_error<expected const&&>);

    CHECK(gimo::detail::has_value(expected{42}));
    CHECK_FALSE(gimo::detail::has_value(expected{absl::NotFoundError("error")}));
}
