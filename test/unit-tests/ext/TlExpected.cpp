//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/TlExpected.hpp"
#include "gimo.hpp"
#include "gimo/Next.hpp"

#include <functional>
#include <string>

#include "TestCommons.hpp"

TEST_CASE(
    "tl::expected satisfies the gimo::expected_like requirements.",
    "[ext][tl::expected]")
{
    using expected = tl::expected<int, std::string>;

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

    STATIC_CHECK_FALSE(gimo::constructible_from_null<expected>);
    STATIC_CHECK(gimo::constructible_from_error<expected, std::string>);
    STATIC_CHECK(gimo::rebindable_value_to<expected, float>);
    STATIC_CHECK(gimo::rebindable_error_to<expected, int>);

    STATIC_CHECK(gimo::constructible_from_value<expected, int>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, void>);
}

TEMPLATE_LIST_TEST_CASE(
    "tl::expected can be processed by a pipeline.",
    "[ext][tl::expected][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = tl::expected<int, std::string>;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void(std::string const&)> onError{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::and_then([](int const value) {
                              return value < 0
                                       ? expected{tl::unexpect, "Negative."}
                                       : expected{value};
                          })
                        | gimo::or_map_error(&std::string::size);
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{21};

        SCOPED_EXP onValue.expect_call(21);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<tl::expected<int, std::size_t>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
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
        expected source{tl::unexpect, "An error."};

        SCOPED_EXP onError.expect_call("An error.");
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }
}

TEST_CASE(
    "tl::expected with void value-type satisfies the gimo::expected_like requirements.",
    "[ext][tl::expected]")
{
    using expected = tl::expected<void, std::string>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::constructible_from_value<expected, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, int>);
}

TEMPLATE_LIST_TEST_CASE(
    "tl::expected with void value-type can be processed by a pipeline.",
    "[ext][tl::expected][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = tl::expected<void, std::string>;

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
        STATIC_REQUIRE(std::same_as<tl::expected<int, std::size_t>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(1337 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{};

        SCOPED_EXP observer.expect_call();
        SCOPED_EXP validate.expect_call()
            and finally::returns(expected{tl::unexpect, "Invalid."});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(8u == result.error());
    }

    SECTION("When the input already holds an error, no action is invoked.")
    {
        expected source{tl::unexpect, "An error."};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(9u == result.error());
    }
}

TEST_CASE(
    "tl::expected provides the traits hooks required by gimo::next.",
    "[ext][tl::expected][next]")
{
    using expected = tl::expected<int, std::string>;
    using void_expected = tl::expected<void, std::string>;

    STATIC_CHECK(gimo::next::readable_value<expected>);
    STATIC_CHECK(gimo::next::readable_value<expected const>);
    STATIC_CHECK(gimo::next::readable_value<expected&>);
    STATIC_CHECK(gimo::next::readable_value<expected const&>);
    STATIC_CHECK(gimo::next::readable_value<expected&&>);
    STATIC_CHECK(gimo::next::readable_value<expected const&&>);
    STATIC_CHECK(gimo::next::readable_error<expected>);
    STATIC_CHECK(gimo::next::readable_error<expected const>);
    STATIC_CHECK(gimo::next::readable_error<expected&>);
    STATIC_CHECK(gimo::next::readable_error<expected const&>);
    STATIC_CHECK(gimo::next::readable_error<expected&&>);
    STATIC_CHECK(gimo::next::readable_error<expected const&&>);

    STATIC_CHECK_FALSE(gimo::next::readable_value<void_expected>);
    STATIC_CHECK(gimo::next::readable_error<void_expected>);

    CHECK(gimo::traits<expected>::has_value(expected{42}));
    CHECK_FALSE(gimo::traits<expected>::has_value(expected{tl::unexpect, "error"}));
    CHECK(gimo::traits<void_expected>::has_value(void_expected{}));
    CHECK_FALSE(gimo::traits<void_expected>::has_value(void_expected{tl::unexpect, "error"}));
}
