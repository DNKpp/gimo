//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-optional.hpp>

#include <concepts>
#include <functional>
#include <string>

TEMPLATE_TEST_CASE(
    "boost::optional satisfies the gimo::optional_like requirements.",
    "[ext][boost::optional]",
    boost::optional<int>,
    boost::optional<boost::optional<int>>)
{
    STATIC_CHECK(gimo::optional_like<TestType>);
    STATIC_CHECK(gimo::optional_like<TestType const>);
    STATIC_CHECK(gimo::optional_like<TestType&>);
    STATIC_CHECK(gimo::optional_like<TestType const&>);
    STATIC_CHECK(gimo::optional_like<TestType&&>);
    STATIC_CHECK(gimo::optional_like<TestType const&&>);
    STATIC_CHECK_FALSE(gimo::fallible<TestType>);
    STATIC_CHECK(gimo::constructible_from_value<TestType, typename TestType::value_type>);
    STATIC_CHECK(gimo::rebindable_value_to<TestType, int>);
}

TEMPLATE_TEST_CASE(
    "boost::optional with reference value-type is rejected.",
    "[ext][boost::optional]",
    int&,
    int const&)
{
    STATIC_CHECK_FALSE(gimo::nullable<boost::optional<TestType>>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::optional can be processed by a pipeline.",
    "[ext][boost::optional][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_map([](int const value) { return std::to_string(value); })
                        | gimo::or_else([] { return boost::optional<std::string>{"fallback"}; })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<boost::optional<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        boost::optional<int> source{42};

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        boost::optional<int> source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEST_CASE(
    "boost::optional tests its value-state against its null.",
    "[ext][boost::optional]")
{
    using nullable = boost::optional<int>;

    CHECK(gimo::detail::has_value(nullable{42}));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}
