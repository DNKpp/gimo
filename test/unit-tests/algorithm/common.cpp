//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_fakes.hpp"

#include <gimo/algorithm/common.hpp>

#include <concepts>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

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
    "detail::null_propagatable_from requires the exact same error-type.",
    "[detail]")
{
    using gimo::detail::null_propagatable_from;
    using gimo::testing::ExpectedFake;

    STATIC_CHECK(null_propagatable_from<ExpectedFake<float, int>, ExpectedFake<int, int> const&>);
    STATIC_CHECK_FALSE(null_propagatable_from<ExpectedFake<int, long>, ExpectedFake<int, int> const&>);
    STATIC_CHECK_FALSE(null_propagatable_from<ExpectedFake<int, std::string>, ExpectedFake<int, char const*> const&>);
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

namespace
{
    struct IndirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            explicit(false) constexpr operator IndirectlyConstructibleNullable() const noexcept
            {
                return IndirectlyConstructibleNullable{};
            }
        };

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(IndirectlyConstructibleNullable const& nullable, null_t const /*tag*/) noexcept
        {
            return !nullable.m_HasValue;
        }

        static constexpr IndirectlyConstructibleNullable Make(int const value)
        {
            IndirectlyConstructibleNullable obj{};
            obj.m_HasValue = true;
            obj.m_Value = value;

            return obj;
        }

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return m_Value;
        }

    private:
        bool m_HasValue{false};
        int m_Value{};

        IndirectlyConstructibleNullable() = default;
    };

}

template <>
struct gimo::traits<IndirectlyConstructibleNullable>
{
    using category = gimo::category::nullable<int>;
    static constexpr IndirectlyConstructibleNullable::null_t null{};

    [[nodiscard]]
    static constexpr IndirectlyConstructibleNullable from_value(int const value)
    {
        return IndirectlyConstructibleNullable::Make(value);
    }
};

static_assert(gimo::nullable<IndirectlyConstructibleNullable>);

TEST_CASE(
    "detail::construct_from_value uses the trait definition.",
    "[detail]")
{
    STATIC_REQUIRE(gimo::constructible_from_value<IndirectlyConstructibleNullable, int>);
    constexpr auto obj = gimo::detail::construct_from_value<IndirectlyConstructibleNullable>(42);

    STATIC_CHECK(42 == *obj);
}

TEST_CASE(
    "detail::construct_from_value supports void value-types.",
    "[detail]")
{
    using gimo::testing::ExpectedFake;

    constexpr auto fallible = gimo::detail::construct_from_value<ExpectedFake<void, int>>();
    STATIC_CHECK(std::same_as<ExpectedFake<void, int> const, decltype(fallible)>);
    STATIC_CHECK(fallible);
}

namespace
{
    // A nullable, which also provides a has_value member.
    struct StrayHasValue
    {
        int value{};
        bool engaged{};

        StrayHasValue() = default;

        explicit(false) constexpr StrayHasValue(std::nullopt_t const /*null*/) noexcept
        {
        }

        constexpr StrayHasValue& operator=(std::nullopt_t const /*null*/) noexcept
        {
            engaged = false;
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(StrayHasValue const& obj, std::nullopt_t const /*null*/) noexcept
        {
            return !obj.engaged;
        }

        [[nodiscard]]
        constexpr bool has_value() const noexcept
        {
            return true;
        }
    };
}

template <>
struct gimo::traits<StrayHasValue>
{
    using category = gimo::category::nullable<int>;
    static constexpr std::nullopt_t null{std::nullopt};

    template <typename Self>
    [[nodiscard]]
    static constexpr decltype(auto) value(Self&& self) noexcept
    {
        return (std::forward<Self>(self).value);
    }
};

TEST_CASE(
    "detail::has_value tests the value-state in accordance to the declared category.",
    "[detail]")
{
    SECTION("A nullable is compared with its null, even if it provides a has_value.")
    {
        constexpr StrayHasValue nullable{std::nullopt};

        STATIC_CHECK_FALSE(gimo::detail::has_value(nullable));
    }

    SECTION("A fallible is tested via its has_value.")
    {
        using gimo::testing::ExpectedFake;

        STATIC_CHECK(gimo::detail::has_value(ExpectedFake<int, std::string_view>{42}));
        STATIC_CHECK_FALSE(gimo::detail::has_value(ExpectedFake<int, std::string_view>::from_error("An error.")));
    }
}

TEST_CASE(
    "detail::propagate_value forwards mutable rvalue sources only.",
    "[detail]")
{
    using gimo::detail::propagated_value_t;
    using gimo::detail::value_propagatable_from;

    SECTION("Sources of the same type are forwarded from mutable rvalues and copied otherwise.")
    {
        using Optional = gimo::testing::NullableFake<int>;

        STATIC_CHECK(std::same_as<Optional, propagated_value_t<Optional, Optional&>>);
        STATIC_CHECK(std::same_as<Optional, propagated_value_t<Optional, Optional const&>>);
        STATIC_CHECK(std::same_as<Optional, propagated_value_t<Optional, Optional const&&>>);
        STATIC_CHECK(std::same_as<Optional&&, propagated_value_t<Optional, Optional&&>>);
        STATIC_CHECK(std::same_as<Optional&&, propagated_value_t<Optional, Optional>>);
        STATIC_CHECK(std::same_as<Optional, propagated_value_t<Optional, Optional const>>);
    }

    SECTION("Sources, which can not be built from their value, are copied, unless they are mutable rvalues.")
    {
        using Plain = gimo::testing::PlainNullableFake<int>;

        STATIC_CHECK(std::same_as<Plain, propagated_value_t<Plain, Plain&>>);
        STATIC_CHECK(std::same_as<Plain, propagated_value_t<Plain, Plain const&>>);
        STATIC_CHECK(std::same_as<Plain, propagated_value_t<Plain, Plain const&&>>);
        STATIC_CHECK(std::same_as<Plain&&, propagated_value_t<Plain, Plain&&>>);
        STATIC_CHECK(std::same_as<Plain&&, propagated_value_t<Plain, Plain>>);
        STATIC_CHECK(std::same_as<Plain, propagated_value_t<Plain, Plain const>>);
    }

    SECTION("Move-only sources, which can not be built from their value, are only propagatable from mutable rvalues.")
    {
        using MoveOnly = gimo::testing::PlainNullableFake<std::unique_ptr<int>>;

        STATIC_CHECK_FALSE(value_propagatable_from<MoveOnly, MoveOnly&>);
        STATIC_CHECK_FALSE(value_propagatable_from<MoveOnly, MoveOnly const&>);
        STATIC_CHECK_FALSE(value_propagatable_from<MoveOnly, MoveOnly const&&>);
        STATIC_CHECK(std::same_as<MoveOnly&&, propagated_value_t<MoveOnly, MoveOnly&&>>);
        STATIC_CHECK(std::same_as<MoveOnly&&, propagated_value_t<MoveOnly, MoveOnly>>);
        STATIC_CHECK_FALSE(value_propagatable_from<MoveOnly, MoveOnly const>);
    }
}

TEST_CASE(
    "detail::propagate_null forwards mutable rvalue sources only.",
    "[detail]")
{
    using gimo::detail::null_propagatable_from;
    using gimo::detail::propagated_null_t;

    SECTION("Nullables are copied, unless they are mutable rvalues, or built as new empty object, if they are move-only.")
    {
        using Optional = gimo::testing::NullableFake<int>;
        using MoveOnly = gimo::testing::PlainNullableFake<std::unique_ptr<int>>;

        STATIC_CHECK(std::same_as<Optional, propagated_null_t<Optional, Optional&>>);
        STATIC_CHECK(std::same_as<Optional, propagated_null_t<Optional, Optional const&>>);
        STATIC_CHECK(std::same_as<Optional, propagated_null_t<Optional, Optional const&&>>);
        STATIC_CHECK(std::same_as<Optional&&, propagated_null_t<Optional, Optional&&>>);
        STATIC_CHECK(std::same_as<Optional&&, propagated_null_t<Optional, Optional>>);
        STATIC_CHECK(std::same_as<Optional, propagated_null_t<Optional, Optional const>>);
        STATIC_CHECK(std::same_as<MoveOnly, propagated_null_t<MoveOnly, MoveOnly&>>);
        STATIC_CHECK(std::same_as<MoveOnly, propagated_null_t<MoveOnly, MoveOnly const&>>);
        STATIC_CHECK(std::same_as<MoveOnly, propagated_null_t<MoveOnly, MoveOnly const&&>>);
        STATIC_CHECK(std::same_as<MoveOnly&&, propagated_null_t<MoveOnly, MoveOnly&&>>);
        STATIC_CHECK(std::same_as<MoveOnly&&, propagated_null_t<MoveOnly, MoveOnly>>);
        STATIC_CHECK(std::same_as<MoveOnly, propagated_null_t<MoveOnly, MoveOnly const>>);
    }

    SECTION("Fallibles are copied, unless they are mutable rvalues.")
    {
        using Expected = gimo::testing::ExpectedFake<int>;

        STATIC_CHECK(std::same_as<Expected, propagated_null_t<Expected, Expected&>>);
        STATIC_CHECK(std::same_as<Expected, propagated_null_t<Expected, Expected const&>>);
        STATIC_CHECK(std::same_as<Expected, propagated_null_t<Expected, Expected const&&>>);
        STATIC_CHECK(std::same_as<Expected&&, propagated_null_t<Expected, Expected&&>>);
        STATIC_CHECK(std::same_as<Expected&&, propagated_null_t<Expected, Expected>>);
        STATIC_CHECK(std::same_as<Expected, propagated_null_t<Expected, Expected const>>);
    }

    SECTION("Fallibles with move-only error are only propagatable from mutable rvalues.")
    {
        using Expected = gimo::testing::ExpectedFake<int, std::unique_ptr<int>>;

        STATIC_CHECK_FALSE(null_propagatable_from<Expected, Expected&>);
        STATIC_CHECK_FALSE(null_propagatable_from<Expected, Expected const&>);
        STATIC_CHECK_FALSE(null_propagatable_from<Expected, Expected const&&>);
        STATIC_CHECK(std::same_as<Expected&&, propagated_null_t<Expected, Expected&&>>);
        STATIC_CHECK(std::same_as<Expected&&, propagated_null_t<Expected, Expected>>);
        STATIC_CHECK_FALSE(null_propagatable_from<Expected, Expected const>);
    }
}
