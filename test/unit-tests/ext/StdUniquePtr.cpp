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
    "std::unique_ptr satisfies the gimo::nullable requirements.",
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
    STATIC_CHECK_FALSE(gimo::constructible_from_value<TestType, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, int>);
    STATIC_CHECK_FALSE(gimo::expected_like<TestType>);
}

TEST_CASE(
    "std::unique_ptr<T[]> is unsupported.",
    "[ext][std::unique_ptr]")
{
    STATIC_CHECK_FALSE(gimo::nullable<std::unique_ptr<int[]>>);
}

TEMPLATE_TEST_CASE(
    "std::unique_ptr to void is unsupported.",
    "[ext][std::unique_ptr]",
    (std::unique_ptr<void, void (*)(void*)>),
    (std::unique_ptr<void const, void (*)(void const*)>))
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEST_CASE(
    "std::unique_ptr can not be used with and_map algorithm.",
    "[ext][std::unique_ptr]")
{
    STATIC_CHECK_FALSE(gimo::applicable_to<std::unique_ptr<int>, gimo::detail::and_map_t<std::identity>>);
    STATIC_CHECK_FALSE(gimo::processable_by<std::unique_ptr<int>, decltype(gimo::and_map(std::identity{}))>);
}

TEST_CASE(
    "std::unique_ptr can not recover a different nullable via or_else algorithm.",
    "[ext][std::unique_ptr]")
{
    using Algorithm = gimo::detail::or_else_t<decltype([] { return std::unique_ptr<int>{}; })>;

    STATIC_CHECK_FALSE(gimo::applicable_to<int*, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::optional<int>, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::shared_ptr<int>, Algorithm>);
    STATIC_CHECK_FALSE(gimo::applicable_to<std::unique_ptr<int, decltype([](int const* ptr) { delete ptr; })>, Algorithm>);
}

TEMPLATE_LIST_TEST_CASE(
    "std::unique_ptr can be used with and_then algorithm.",
    "[ext][std::unique_ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    static constexpr gimo::Pipeline pipeline = gimo::and_then(
        [](int const v) { return std::make_unique<float>(static_cast<float>(v + 1)); });
    STATIC_CHECK(gimo::processable_by<std::unique_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_unique<int>(42);

        std::unique_ptr const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::unique_ptr<float> const, decltype(result)>);
        CHECK(43.f == *result);
    }

    SECTION("When nullptr is provided.")
    {
        std::unique_ptr<int> ptr{};

        std::unique_ptr const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::unique_ptr<float> const, decltype(result)>);
        CHECK_FALSE(result);
    }
}

TEST_CASE(
    "std::unique_ptr can be used with or_else algorithm.",
    "[ext][std::unique_ptr]")
{
    static constexpr gimo::Pipeline pipeline = gimo::or_else(
        [] { return std::make_unique<int>(1337); });
    STATIC_CHECK(gimo::processable_by<std::unique_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_unique<int>(42);

        std::unique_ptr const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::unique_ptr<int> const, decltype(result)>);
        CHECK(42.f == *result);
    }

    SECTION("When nullptr is provided.")
    {
        std::unique_ptr<int> ptr{};

        std::unique_ptr const result = gimo::apply(
            std::move(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::unique_ptr<int> const, decltype(result)>);
        CHECK(1337.f == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "std::unique_ptr can be recovered by a different nullable via or_else algorithm.",
    "[ext][std::unique_ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    static constexpr gimo::Pipeline pipeline = gimo::or_else(
        [] { return std::optional{1337}; });
    STATIC_CHECK(gimo::processable_by<typename with_qualification::template type<std::unique_ptr<int>>, decltype(pipeline)>);

    SECTION("When a value is contained, it is copied/moved into the action's return-type.")
    {
        auto ptr = std::make_unique<int>(42);
        int const* const raw = ptr.get();

        std::optional const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::optional<int> const, decltype(result)>);
        CHECK(42 == result);
        CHECK(raw == ptr.get()); // the pointer itself is never forwarded
    }

    SECTION("When nullptr is provided.")
    {
        std::unique_ptr<int> ptr{};

        std::optional const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<std::optional<int> const, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "std::unique_ptr can be used with value_or algorithm.",
    "[ext][std::optional]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    static constexpr gimo::Pipeline pipeline = gimo::value_or(1337);
    STATIC_CHECK(gimo::processable_by<std::unique_ptr<int>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        auto ptr = std::make_unique<int>(42);

        int const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<int const, decltype(result)>);
        CHECK(42 == result);
    }

    SECTION("When nullptr is provided.")
    {
        std::unique_ptr<int> ptr{};

        int const result = gimo::apply(
            with_qualification::cast(ptr),
            pipeline);

        STATIC_CHECK(std::same_as<int const, decltype(result)>);
        CHECK(1337 == result);
    }
}
