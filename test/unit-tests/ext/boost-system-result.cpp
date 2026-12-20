//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-system-result.hpp>

#include <concepts>
#include <cstddef>
#include <functional>
#include <string>

TEST_CASE(
    "boost::system::result satisfies the gimo::expected_like requirements.",
    "[ext][boost::system::result]")
{
    using expected = boost::system::result<int, std::string>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const>);
    STATIC_CHECK(gimo::expected_like<expected&>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::expected_like<expected&&>);
    STATIC_CHECK(gimo::expected_like<expected const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<expected>);

    STATIC_CHECK(gimo::constructible_from_error<expected, std::string>);
    STATIC_CHECK(gimo::rebindable_value_to<expected, float>);
    STATIC_CHECK(gimo::rebindable_error_to<expected, int>);

    STATIC_CHECK(gimo::constructible_from_value<expected, int>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, void>);
}

TEST_CASE(
    "boost::system::result provides its value as reference.",
    "[ext][boost::system::result]")
{
    using gimo::detail::value_result_t;
    using result = boost::system::result<int, std::string>;

    STATIC_CHECK(std::same_as<int&, value_result_t<result&>>);
    STATIC_CHECK(std::same_as<int const&, value_result_t<result const&>>);
    STATIC_CHECK(std::same_as<int&&, value_result_t<result&&>>);
    STATIC_CHECK(std::same_as<int const&&, value_result_t<result const&&>>);
}

TEST_CASE(
    "boost::system::result of references is not supported.",
    "[ext][boost::system::result]")
{
    STATIC_CHECK_FALSE(gimo::nullable<boost::system::result<int&, std::string>>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::system::result can be processed by a pipeline.",
    "[ext][boost::system::result][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = boost::system::result<int, std::string>;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void(std::string const&)> onError{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::and_then([](int const value) {
                              return value < 0
                                       ? expected{boost::system::in_place_error, "Negative."}
                                       : expected{value};
                          })
                        | gimo::or_map_error(&std::string::size);
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{21};

        SCOPED_EXP onValue.expect_call(21);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<boost::system::result<int, std::size_t>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == result.unsafe_value());
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{-1};

        SCOPED_EXP onValue.expect_call(-1);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }

    SECTION("When the input already holds an error, it is propagated.")
    {
        expected source{boost::system::in_place_error, "An error."};

        SCOPED_EXP onError.expect_call("An error.");
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }
}

TEST_CASE(
    "boost::system::result with void value-type satisfies the gimo::status_like requirements.",
    "[ext][boost::system::result]")
{
    using expected = boost::system::result<void, std::string>;

    STATIC_CHECK(gimo::status_like<expected>);
    STATIC_CHECK(gimo::status_like<expected const&>);
    STATIC_CHECK(gimo::constructible_from_value<expected, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, int>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::system::result with void value-type can be processed by a pipeline.",
    "[ext][boost::system::result][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = boost::system::result<void, std::string>;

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
        STATIC_REQUIRE(std::same_as<boost::system::result<int, std::size_t>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(1337 == result.unsafe_value());
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{};

        SCOPED_EXP observer.expect_call();
        SCOPED_EXP validate.expect_call()
            and finally::returns(expected{boost::system::in_place_error, "Invalid."});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(8u == result.error());
    }

    SECTION("When the input already holds an error, no action is invoked.")
    {
        expected source{boost::system::in_place_error, "An error."};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }
}

TEST_CASE(
    "boost::system::result provides readable values, errors and value-states.",
    "[ext][boost::system::result]")
{
    using expected = boost::system::result<int, std::string>;
    using void_expected = boost::system::result<void, std::string>;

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

    STATIC_CHECK_FALSE(gimo::readable_value<void_expected>);
    STATIC_CHECK(gimo::readable_error<void_expected>);

    CHECK(gimo::detail::has_value(expected{42}));
    CHECK_FALSE(gimo::detail::has_value(expected{boost::system::in_place_error, "error"}));
    CHECK(gimo::detail::has_value(void_expected{}));
    CHECK_FALSE(gimo::detail::has_value(void_expected{boost::system::in_place_error, "error"}));
}
