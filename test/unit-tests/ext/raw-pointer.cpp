//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/raw-pointer.hpp>

#include <concepts>
#include <functional>
#include <string>
#include <type_traits>

TEMPLATE_TEST_CASE(
    "raw-pointers satisfy the gimo::nullable requirements.",
    "[ext][raw-ptr]",
    int*,
    int const*,
    int**,
    int* const*)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);
    STATIC_CHECK_FALSE(gimo::fallible<TestType>);

    // A raw-pointer never owns a value; thus, it can not be created from one.
    STATIC_CHECK_FALSE(gimo::constructible_from_value<TestType, std::remove_pointer_t<TestType>>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, int>);
}

TEMPLATE_TEST_CASE(
    "raw-pointers to void are not supported.",
    "[ext][raw-ptr]",
    void*,
    void const*)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "raw-pointers can be processed by a pipeline.",
    "[ext][raw-ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    static constexpr int fallback{-1};
    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::or_else([] { return &fallback; })
                        | gimo::and_then([](int const value) { return gimo::testing::NullableFake{std::to_string(value)}; })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<int const*>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        int const value{42};
        int const* source{&value};

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        int const* source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("-1" == result);
    }
}

TEST_CASE(
    "raw-pointers test their value-state against their null.",
    "[ext][raw-ptr]")
{
    using nullable = int*;

    int value{42};
    CHECK(gimo::detail::has_value(&value));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}
