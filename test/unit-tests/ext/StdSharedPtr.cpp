//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo_ext/RawPointer.hpp"
#include "gimo_ext/StdOptional.hpp"
#include "gimo_ext/StdSharedPtr.hpp"
#include "gimo_ext/StdUniquePtr.hpp"
#include "gimo.hpp"

#include <functional>
#include <memory>
#include <optional>

#include "../unit-tests/TestCommons.hpp"

TEMPLATE_TEST_CASE(
    "std::shared_ptr satisfies the gimo::nullable requirements.",
    "[ext][std::shared_ptr]",
    std::shared_ptr<int>,
    std::shared_ptr<int const>,
    std::shared_ptr<std::unique_ptr<int>>)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<TestType, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, int>);
    STATIC_CHECK_FALSE(gimo::expected_like<TestType>);
}

TEST_CASE(
    "std::shared_ptr<T[]> is unsupported.",
    "[ext][std::shared_ptr]")
{
    STATIC_CHECK_FALSE(gimo::nullable<std::shared_ptr<int[]>>);
}

TEMPLATE_TEST_CASE(
    "std::shared_ptr to void is unsupported.",
    "[ext][std::shared_ptr]",
    std::shared_ptr<void>,
    std::shared_ptr<void const>)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEST_CASE(
    "std::shared_ptr can not be used with and_map algorithm.",
    "[ext][std::shared_ptr]")
{
    STATIC_CHECK_FALSE(gimo::applicable_to<std::shared_ptr<int>, gimo::detail::and_map_t<std::identity>>);
    STATIC_CHECK_FALSE(gimo::processable_by<std::shared_ptr<int>, decltype(gimo::and_map(std::identity{}))>);
}

TEST_CASE(
    "std::shared_ptr can not recover a different nullable via or_else algorithm.",
    "[ext][std::shared_ptr]")
{
    using Algorithm = gimo::detail::or_else_t<decltype([] { return std::shared_ptr<int>{}; })>;

    STATIC_CHECK_FALSE(gimo::applicable_to<int*, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::optional<int>, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::unique_ptr<int>, Algorithm>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::shared_ptr can be used with and_then algorithm.",
    "[ext][std::shared_ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    static constexpr gimo::Pipeline pipeline = gimo::and_then(
        [](int const v) { return std::make_shared<float>(static_cast<float>(v + 1)); });
    STATIC_CHECK(gimo::processable_by<std::shared_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_shared<int>(42);

        std::shared_ptr const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::shared_ptr<float> const, decltype(result)>);
        CHECK(43.f == *result);
    }

    SECTION("When nullptr is provided.")
    {
        std::shared_ptr<int> ptr{};

        std::shared_ptr const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::shared_ptr<float> const, decltype(result)>);
        CHECK_FALSE(result);
    }
}

TEST_CASE(
    "std::shared_ptr can be used with or_else algorithm.",
    "[ext][std::shared_ptr]")
{
    static constexpr gimo::Pipeline pipeline = gimo::or_else(
        [] { return std::make_shared<int>(1337); });
    STATIC_CHECK(gimo::processable_by<std::shared_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_shared<int>(42);

        std::shared_ptr const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::shared_ptr<int> const, decltype(result)>);
        CHECK(42.f == *result);
    }

    SECTION("When nullptr is provided.")
    {
        std::shared_ptr<int> ptr{};

        std::shared_ptr const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::shared_ptr<int> const, decltype(result)>);
        CHECK(1337.f == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "std::shared_ptr can be used with value_or algorithm.",
    "[ext][std::optional]",
    gimo::testing::with_qualification_list)
{
    static constexpr gimo::Pipeline pipeline = gimo::value_or(1337);
    STATIC_CHECK(gimo::processable_by<std::shared_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_shared<int>(42);

        int const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<int const, decltype(result)>);
        CHECK(42 == result);
    }

    SECTION("When nullptr is provided.")
    {
        std::shared_ptr<int> ptr{};

        int const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<int const, decltype(result)>);
        CHECK(1337 == result);
    }
}
