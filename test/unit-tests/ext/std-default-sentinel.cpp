//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/std-default-sentinel.hpp>

#include <concepts>
#include <filesystem>
#include <functional>
#include <iterator>
#include <list>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

TEMPLATE_TEST_CASE(
    "Iterators comparable with std::default_sentinel satisfy the gimo::nullable requirements.",
    "[ext][std::default_sentinel]",
    std::counted_iterator<int*>,
    std::counted_iterator<int const*>,
    std::counted_iterator<std::list<std::string>::iterator>,
    std::istream_iterator<int>,
    std::istreambuf_iterator<char>)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);

    STATIC_CHECK_FALSE(gimo::optional_like<TestType>);
    STATIC_CHECK_FALSE(gimo::fallible<TestType>);

    CHECK_FALSE(gimo::detail::has_value(TestType(gimo::detail::null_v<TestType>)));
}

// Older standard-library versions do not provide the comparison for these iterators.
TEMPLATE_TEST_CASE(
    "Iterators are supported as soon as they are comparable with std::default_sentinel.",
    "[ext][std::default_sentinel]",
    std::sregex_iterator,
    std::sregex_token_iterator,
    std::filesystem::directory_iterator,
    std::filesystem::recursive_directory_iterator)
{
    STATIC_CHECK(gimo::nullable<TestType> == std::sentinel_for<std::default_sentinel_t, TestType>);
}

TEMPLATE_TEST_CASE(
    "Iterators, which do not know their end or yield proxies, are not supported.",
    "[ext][std::default_sentinel]",
    std::vector<int>::iterator,
    std::counted_iterator<std::vector<bool>::iterator>)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::counted_iterator can be processed by a pipeline.",
    "[ext][std::default_sentinel]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using iterator = std::counted_iterator<std::vector<int>::iterator>;
    using nullable = gimo::testing::NullableFake<std::string>;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_then([](int const value) { return nullable{std::to_string(value)}; })
                        | gimo::value_or(std::string{"none"});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<iterator>, decltype(pipeline)>);

    std::vector<int> values{42, 1337};

    SECTION("When the iterator denotes an element, that element is the value.")
    {
        iterator source{values.begin() + 1, 1};

        SCOPED_EXP onValue.expect_call(1337);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("1337" == result);
    }

    SECTION("When the iterator reached its end, it is null.")
    {
        iterator source{values.begin() + 1, 0};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        CHECK("none" == result);
    }
}

TEST_CASE(
    "std::istream_iterator is null, if no value could be read.",
    "[ext][std::default_sentinel]")
{
    auto const algorithm = gimo::value_or(-1);

    std::istringstream valid{"42"};
    CHECK(42 == gimo::apply(std::istream_iterator<int>{valid}, algorithm));

    std::istringstream invalid{"text"};
    CHECK(-1 == gimo::apply(std::istream_iterator<int>{invalid}, algorithm));
}
