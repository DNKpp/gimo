//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/Common.hpp"
#include "gimo/algorithm/Common.hpp"

#include "TestCommons.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>

// see: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p2445r1.pdf
TEMPLATE_TEST_CASE_SIG(
    "const_ref_like_t merges const and adapts the value-category of T.",
    "[trait]",
    ((typename Expected, typename T, typename U), Expected, T, U),
    (int&&, float, int),
    (int&, float&, int),
    (int&&, float&&, int),

    // 4
    (int const&&, float const, int),
    (int const&, float const&, int),
    (int const&&, float const&&, int),

    // 7
    (int const&&, float, int const),
    (int const&, float&, int const),
    (int const&&, float&&, int const),

    // 10
    (int const&&, float const, int const),
    (int const&, float const&, int const),
    (int const&&, float const&&, int const),

    // 13
    (int&, float&, int&),
    (int&, float&, int&&),

    // 15
    (int const&, float&, int const&),
    (int const&, float&, int const&&),

    // 17
    (int const&, float const&, int const&),
    (int const&, float const&, int const&&),

    // 19
    (int&&, float, int&),
    (int&&, float&&, int&),

    (int const&&, float const, int&),
    (int const&, float const&, int&),
    (int const&&, float const&&, int&),

    // 24
    (int&&, float, int&&),
    (int&&, float&&, int&&),

    (int const&&, float const, int&&),
    (int const&, float const&, int&&),
    (int const&&, float const&&, int&&),

    // 29
    (int const&&, float, int const&),
    (int const&&, float&&, int const&),
    (int const&&, float const, int const&),
    (int const&&, float const&&, int const&),

    // 33
    (int const&&, float, int const&&),
    (int const&&, float&&, int const&&),
    (int const&&, float const, int const&&),
    (int const&&, float const&&, int const&&))
{
    STATIC_CHECK(std::same_as<Expected, gimo::detail::const_ref_like_t<T, U>>);
    STATIC_CHECK(std::same_as<Expected, decltype(gimo::detail::forward_like<T>(std::declval<U>()))>);
}

namespace
{
    struct NonAssignable
    {
        NonAssignable(NonAssignable&&) = default;
        NonAssignable& operator=(NonAssignable&&) = delete;
    };
}

TEST_CASE(
    "detail::forwardable determines whether an object can be constructed and assigned from the given value-category.",
    "[concept]")
{
    SECTION("Copyable types are forwardable from every value-category.")
    {
        using T = std::optional<int>;

        STATIC_CHECK(gimo::detail::forwardable<T>);
        STATIC_CHECK(gimo::detail::forwardable<T const>);
        STATIC_CHECK(gimo::detail::forwardable<T&>);
        STATIC_CHECK(gimo::detail::forwardable<T const&>);
        STATIC_CHECK(gimo::detail::forwardable<T&&>);
        STATIC_CHECK(gimo::detail::forwardable<T const&&>);
    }

    SECTION("Move-only types are forwardable from non-const rvalues only.")
    {
        using T = std::unique_ptr<int>;

        STATIC_CHECK(gimo::detail::forwardable<T>);
        STATIC_CHECK(gimo::detail::forwardable<T&&>);

        STATIC_CHECK_FALSE(gimo::detail::forwardable<T const>);
        STATIC_CHECK_FALSE(gimo::detail::forwardable<T&>);
        STATIC_CHECK_FALSE(gimo::detail::forwardable<T const&>);
        STATIC_CHECK_FALSE(gimo::detail::forwardable<T const&&>);
    }

    SECTION("Non-referenceable types are not forwardable.")
    {
        STATIC_CHECK_FALSE(gimo::detail::forwardable<void>);
        STATIC_CHECK_FALSE(gimo::detail::forwardable<void const>);
    }

    SECTION("Types, which are constructible but not assignable, are not forwardable.")
    {
        using T = NonAssignable;

        STATIC_CHECK_FALSE(gimo::detail::forwardable<T>);
        STATIC_CHECK_FALSE(gimo::detail::forwardable<T&&>);
    }
}

TEST_CASE(
    "detail::value_propagatable_from determines whether the value-state can be propagated as the given result-type.",
    "[common]")
{
    using gimo::next::detail::value_propagatable_from;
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
    "detail::forwardable rejects types, which can not be created from themselves.",
    "[common]")
{
    using gimo::detail::forwardable;

    struct Abstract
    {
        virtual ~Abstract() = default;
        virtual void foo() = 0;
    };

    STATIC_CHECK(forwardable<int>);
    STATIC_CHECK(forwardable<int const>);
    STATIC_CHECK(forwardable<int&>);
    STATIC_CHECK(forwardable<int const&>);
    STATIC_CHECK(forwardable<int&&>);
    STATIC_CHECK(forwardable<char const*>);

    STATIC_CHECK(forwardable<std::unique_ptr<int>>);
    STATIC_CHECK(forwardable<std::unique_ptr<int>&&>);
    STATIC_CHECK_FALSE(forwardable<std::unique_ptr<int>&>);
    STATIC_CHECK_FALSE(forwardable<std::unique_ptr<int> const&>);

    STATIC_CHECK_FALSE(forwardable<void>);
    STATIC_CHECK_FALSE(forwardable<char const(&)[4]>);
    STATIC_CHECK_FALSE(forwardable<void (&)()>);
    STATIC_CHECK_FALSE(forwardable<Abstract&>);
}

TEST_CASE(
    "detail::value_propagatable_from supports void value-types.",
    "[common]")
{
    using gimo::next::detail::value_propagatable_from;
    using gimo::testing::ExpectedFake;

    STATIC_CHECK(value_propagatable_from<ExpectedFake<void, int>, ExpectedFake<void> const&>);
    STATIC_CHECK(value_propagatable_from<ExpectedFake<void>, ExpectedFake<void, int> const&>);

    STATIC_CHECK_FALSE(value_propagatable_from<ExpectedFake<int>, ExpectedFake<void> const&>);
    STATIC_CHECK_FALSE(value_propagatable_from<ExpectedFake<void>, ExpectedFake<int> const&>);
}

TEMPLATE_LIST_TEST_CASE(
    "detail::BoundBack invokes the function with the given arguments, followed by the stored value.",
    "[common]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ValueRef = with_qualification::template type<std::string>;

    SECTION("The value is forwarded with the qualification of the object.")
    {
        gimo::detail::BoundBack<std::identity, std::string> bound{"value"};

        decltype(auto) result = with_qualification::cast(bound)();
        STATIC_REQUIRE(std::same_as<ValueRef, decltype(result)>);
        CHECK("value" == result);
    }

    SECTION("The arguments are forwarded in front of the value.")
    {
        struct Fun
        {
            [[nodiscard]]
            std::string operator()(std::unique_ptr<int>&& first, int& second, ValueRef value) const
            {
                return std::to_string(*first) + std::to_string(second) + value;
            }
        };

        gimo::detail::BoundBack<Fun, std::string> bound{"value"};

        int second{2};
        CHECK("12value" == with_qualification::cast(bound)(std::make_unique<int>(1), second));
    }
}

TEST_CASE(
    "detail::referenceable determines whether a reference to the type can be formed.",
    "[common]")
{
    using gimo::detail::referenceable;

    STATIC_CHECK(referenceable<int>);
    STATIC_CHECK(referenceable<int const>);
    STATIC_CHECK(referenceable<int&>);
    STATIC_CHECK(referenceable<int&&>);
    STATIC_CHECK(referenceable<int[3]>);
    STATIC_CHECK(referenceable<void (&)()>);

    STATIC_CHECK_FALSE(referenceable<void>);
    STATIC_CHECK_FALSE(referenceable<void const>);
}
