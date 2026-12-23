//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/std-unique-ptr.hpp>

#include <concepts>
#include <functional>
#include <string>
#include <utility>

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
    STATIC_CHECK_FALSE(gimo::fallible<TestType>);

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
    "std::unique_ptr<T> tests its value-state against its null.",
    "[ext][std::unique_ptr]")
{
    using nullable = std::unique_ptr<int>;

    CHECK(gimo::detail::has_value(std::make_unique<int>(42)));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}

TEST_CASE(
    "The null-state of a std::unique_ptr lvalue is propagated as new empty pointer.",
    "[ext][std::unique_ptr]")
{
    auto const algorithm = gimo::and_then([](int const value) { return std::make_unique<int>(value); });

    std::unique_ptr<int> source{};
    decltype(auto) result = gimo::apply(source, algorithm);
    STATIC_REQUIRE(std::same_as<std::unique_ptr<int>, decltype(result)>);
    CHECK(!result);
}

TEST_CASE(
    "The value-state of a std::unique_ptr can only be propagated from rvalues, which are forwarded.",
    "[ext][std::unique_ptr]")
{
    using Algorithm = gimo::detail::or_else_t<decltype([] { return std::make_unique<int>(1337); })>;

    STATIC_CHECK_FALSE(gimo::applicable_to<std::unique_ptr<int>&, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::unique_ptr<int> const&, Algorithm>);
    STATIC_REQUIRE(gimo::applicable_to<std::unique_ptr<int>&&, Algorithm>);

    auto source = std::make_unique<int>(42);
    int const* const address = source.get();
    decltype(auto) result = gimo::apply(std::move(source), gimo::or_else([] { return std::make_unique<int>(1337); }));
    STATIC_REQUIRE(std::same_as<std::unique_ptr<int>, decltype(result)>);
    CHECK(address == result.get());
}
