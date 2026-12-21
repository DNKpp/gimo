//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// Forces optional-lite to use its own implementation, which would otherwise be just an alias for std::optional.
#define optional_CONFIG_SELECT_OPTIONAL optional_OPTIONAL_NONSTD
#include "gimo_ext/OptionalLite.hpp"

static_assert(!optional_USES_STD_OPTIONAL);
#include "gimo_ext/StdOptional.hpp"
#include "gimo.hpp"
#include "gimo/Next.hpp"

#include <functional>
#include <optional>
#include <string>

#include "../unit-tests/TestCommons.hpp"

TEMPLATE_TEST_CASE(
    "nonstd::optional (optional-lite) satisfies the gimo::nullable requirements.",
    "[ext][optional-lite]",
    nonstd::optional<int>,
    nonstd::optional<nonstd::optional<int>>)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::constructible_from_null<TestType>);
    STATIC_CHECK(gimo::constructible_from_value<TestType, typename TestType::value_type>);
    STATIC_CHECK(gimo::rebindable_value_to<TestType, int>);
    STATIC_CHECK_FALSE(gimo::expected_like<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "nonstd::optional (optional-lite) can be processed by a pipeline.",
    "[ext][optional-lite]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_map([](int const value) { return std::to_string(value); })
                        | gimo::or_else([] { return nonstd::optional<std::string>{"fallback"}; })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<nonstd::optional<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        nonstd::optional<int> source{42};

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        nonstd::optional<int> source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "nonstd::optional (optional-lite) and std::optional can be mixed in a pipeline.",
    "[ext][optional-lite]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    auto const pipeline = gimo::and_then([](int const value) { return nonstd::optional<std::string>{std::to_string(value)}; })
                        | gimo::or_else([] { return std::optional<std::string>{"fallback"}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::optional<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        std::optional source{42};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::optional<std::string>, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        std::optional<int> source{};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::optional<std::string>, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEST_CASE(
    "nonstd::optional (optional-lite) satisfies the gimo::next::nullable requirements.",
    "[ext][optional-lite][next]")
{
    using nullable = nonstd::optional<int>;

    STATIC_CHECK(gimo::next::nullable<nullable>);
    STATIC_CHECK(gimo::next::nullable<nullable const>);
    STATIC_CHECK(gimo::next::nullable<nullable&>);
    STATIC_CHECK(gimo::next::nullable<nullable const&>);
    STATIC_CHECK(gimo::next::nullable<nullable&&>);
    STATIC_CHECK(gimo::next::nullable<nullable const&&>);
    STATIC_CHECK_FALSE(gimo::next::fallible<nullable>);

    CHECK(gimo::next::detail::has_value(nullable{42}));
    CHECK_FALSE(gimo::next::detail::has_value(nullable{}));
}
