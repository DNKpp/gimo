//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/StdUniquePtr.hpp"
#include "gimo.hpp"
#include "gimo/Next.hpp"

#include <memory>
#include <functional>
#include <string>

#include "../unit-tests/TestCommons.hpp"

TEMPLATE_TEST_CASE(
    "std::unique_ptr<T> satisfies the gimo::nullable requirements.",
    "[ext][std::unique_ptr]",
    std::unique_ptr<int>,
    std::unique_ptr<int const>,
    std::unique_ptr<std::unique_ptr<int>>)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);
    STATIC_CHECK(gimo::constructible_from_null<TestType>);
    STATIC_CHECK_FALSE(gimo::expected_like<TestType>);

    // Values are neither copied into nor moved out of a newly allocated object.
    STATIC_CHECK_FALSE(gimo::constructible_from_value<TestType, typename TestType::element_type>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, int>);
}

TEST_CASE(
    "The value of std::unique_ptr<T> is read with the value-category of the pointer.",
    "[ext][std::unique_ptr]")
{
    using gimo::detail::value_result_t;

    STATIC_CHECK(std::same_as<int&, value_result_t<std::unique_ptr<int>&>>);
    STATIC_CHECK(std::same_as<int&, value_result_t<std::unique_ptr<int> const&>>);
    STATIC_CHECK(std::same_as<int&&, value_result_t<std::unique_ptr<int>&&>>);
    STATIC_CHECK(std::same_as<int const&&, value_result_t<std::unique_ptr<int const>&&>>);
}

TEMPLATE_TEST_CASE(
    "std::unique_ptr to arrays and void is not supported.",
    "[ext][std::unique_ptr]",
    std::unique_ptr<int[]>,
    (std::unique_ptr<void, void (*)(void*)>),
    (std::unique_ptr<void const, void (*)(void const*)>))
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::unique_ptr can be processed by a pipeline.",
    "[ext][std::unique_ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_then([](int const value) { return std::make_unique<std::string>(std::to_string(value)); })
                        | gimo::or_else([] { return std::make_unique<std::string>("fallback"); })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::unique_ptr<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto source = std::make_unique<int>(42);

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        std::unique_ptr<int> source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEST_CASE(
    "std::unique_ptr<T> satisfies the gimo::next::nullable requirements.",
    "[ext][std::unique_ptr][next]")
{
    using nullable = std::unique_ptr<int>;

    STATIC_CHECK(gimo::next::nullable<nullable>);
    STATIC_CHECK(gimo::next::nullable<nullable const>);
    STATIC_CHECK(gimo::next::nullable<nullable&>);
    STATIC_CHECK(gimo::next::nullable<nullable const&>);
    STATIC_CHECK(gimo::next::nullable<nullable&&>);
    STATIC_CHECK(gimo::next::nullable<nullable const&&>);
    STATIC_CHECK_FALSE(gimo::next::fallible<nullable>);

    CHECK(gimo::next::detail::has_value(std::make_unique<int>(42)));
    CHECK_FALSE(gimo::next::detail::has_value(nullable{}));
}
