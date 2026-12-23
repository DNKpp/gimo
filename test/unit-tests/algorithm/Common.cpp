//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/Common.hpp"

#include "TestCommons.hpp"

#include <memory>

TEST_CASE(
    "detail::value_propagatable_from determines whether the value-state can be propagated as the given result-type.",
    "[detail]")
{
    using gimo::detail::value_propagatable_from;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    SECTION("The same type is accepted, if it's constructible from the input.")
    {
        using T = NullableFake<std::unique_ptr<int>>;

        STATIC_CHECK(value_propagatable_from<T, T>);
        STATIC_CHECK(value_propagatable_from<T, T&&>);
        STATIC_CHECK_FALSE(value_propagatable_from<T, T&>);
        STATIC_CHECK_FALSE(value_propagatable_from<T, T const&>);
        STATIC_CHECK_FALSE(value_propagatable_from<T, T const&&>);
    }

    SECTION("The same type is accepted, if it's only constructible from the value.")
    {
        using T = ExpectedFake<int, std::unique_ptr<int>>;

        STATIC_CHECK(value_propagatable_from<T, T&>);
        STATIC_CHECK(value_propagatable_from<T, T const&>);
        STATIC_CHECK(value_propagatable_from<T, T&&>);
        STATIC_CHECK(value_propagatable_from<T, T const&&>);
    }

    SECTION("Different nullables are accepted, if they have the same value-type.")
    {
        STATIC_CHECK(value_propagatable_from<ExpectedFake<int>, NullableFake<int> const&>);
        STATIC_CHECK(value_propagatable_from<NullableFake<int>, ExpectedFake<int> const&>);
        STATIC_CHECK_FALSE(value_propagatable_from<NullableFake<long>, NullableFake<int> const&>);
    }

    SECTION("Qualified types and non-nullables are rejected.")
    {
        STATIC_CHECK_FALSE(value_propagatable_from<NullableFake<int> const, NullableFake<int>&>);
        STATIC_CHECK_FALSE(value_propagatable_from<NullableFake<int>&, NullableFake<int>&>);
        STATIC_CHECK_FALSE(value_propagatable_from<int, NullableFake<int>&>);
        STATIC_CHECK_FALSE(value_propagatable_from<void, NullableFake<int>&>);
        STATIC_CHECK_FALSE(value_propagatable_from<int, int>);
    }
}

TEST_CASE(
    "detail::value_propagatable_from supports void value-types.",
    "[detail]")
{
    using gimo::detail::value_propagatable_from;
    using gimo::testing::ExpectedFake;

    STATIC_CHECK(value_propagatable_from<ExpectedFake<void, int>, ExpectedFake<void> const&>);
    STATIC_CHECK(value_propagatable_from<ExpectedFake<void>, ExpectedFake<void, int> const&>);

    STATIC_CHECK_FALSE(value_propagatable_from<ExpectedFake<int>, ExpectedFake<void> const&>);
    STATIC_CHECK_FALSE(value_propagatable_from<ExpectedFake<void>, ExpectedFake<int> const&>);
}
