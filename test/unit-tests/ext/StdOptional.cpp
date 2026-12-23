//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/StdOptional.hpp"
#include "gimo.hpp"
#include "gimo/Concepts.hpp"

#include <optional>
#include <functional>
#include <string>

#include "../unit-tests/TestCommons.hpp"

TEMPLATE_TEST_CASE(
    "std::optional satisfies the gimo::optional_like requirements.",
    "[ext][std::optional]",
    std::optional<int>,
    std::optional<std::optional<int>>)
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

namespace
{
    // Must not instantiate the nullable itself, as `std::optional<T&>` is ill-formed before C++26.
    template <typename Nullable>
    concept has_traits = requires { gimo::traits<Nullable>::null; };
}

TEMPLATE_TEST_CASE(
    "std::optional of references is not supported.",
    "[ext][std::optional]",
    int&,
    int const&)
{
    STATIC_CHECK(has_traits<std::optional<int>>);
    STATIC_CHECK_FALSE(has_traits<std::optional<TestType>>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::optional can be processed by a pipeline.",
    "[ext][std::optional]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_map([](int const value) { return std::to_string(value); })
                        | gimo::or_else([] { return std::optional<std::string>{"fallback"}; })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::optional<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        std::optional source{42};

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        std::optional<int> source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEST_CASE(
    "std::optional tests its value-state against its null.",
    "[ext][std::optional]")
{
    using nullable = std::optional<int>;

    CHECK(gimo::detail::has_value(nullable{42}));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}
