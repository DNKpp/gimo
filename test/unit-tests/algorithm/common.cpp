//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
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

namespace
{
    struct ExplicitlyConvertible
    {
        int value{};

        [[nodiscard]]
        explicit constexpr ExplicitlyConvertible(int const v) noexcept
            : value{v}
        {
        }
    };

    // Only accepts objects of the actual value- and error-type.
    class StrictFallible
        : public gimo::testing::ExpectedFake<ExplicitlyConvertible, ExplicitlyConvertible>
    {
        using Super = gimo::testing::ExpectedFake<ExplicitlyConvertible, ExplicitlyConvertible>;

    public:
        [[nodiscard]]
        explicit StrictFallible(Super super)
            : Super{std::move(super)}
        {
        }
    };

    // A fallible without a value, which stores its error in-place.
    template <typename Error>
    class InplaceStatus
    {
    public:
        [[nodiscard]]
        InplaceStatus() = default;

        template <typename Arg>
        [[nodiscard]]
        explicit InplaceStatus(std::in_place_t, Arg&& arg)
            : m_Error{std::in_place, std::forward<Arg>(arg)}
        {
        }

        [[nodiscard]]
        bool has_value() const noexcept
        {
            return !m_Error.has_value();
        }

        [[nodiscard]]
        Error const& error() const
        {
            return m_Error.value();
        }

    private:
        std::optional<Error> m_Error{};
    };

    template <typename T, typename Arg>
    concept value_constructible = requires(Arg&& arg) { gimo::detail::construct_from_value<T>(std::forward<Arg>(arg)); };

    template <typename T, typename Arg>
    concept error_constructible = requires(Arg&& arg) { gimo::detail::construct_from_error<T>(std::forward<Arg>(arg)); };
}

template <typename Error>
struct gimo::traits<InplaceStatus<Error>>
{
    using category = gimo::category::fallible<void, Error>;

    [[nodiscard]]
    static InplaceStatus<Error> from_value()
    {
        return InplaceStatus<Error>{};
    }

    template <typename Arg>
        requires std::constructible_from<Error, Arg&&>
    [[nodiscard]]
    static InplaceStatus<Error> from_error(Arg&& arg)
    {
        return InplaceStatus<Error>{std::in_place, std::forward<Arg>(arg)};
    }
};

template <>
struct gimo::traits<StrictFallible>
{
    using category = gimo::category::fallible<ExplicitlyConvertible, ExplicitlyConvertible>;

    static StrictFallible from_value(ExplicitlyConvertible value)
    {
        return StrictFallible{gimo::testing::ExpectedFake<ExplicitlyConvertible, ExplicitlyConvertible>{value}};
    }

    static StrictFallible from_error(ExplicitlyConvertible error)
    {
        return StrictFallible{gimo::testing::ExpectedFake<ExplicitlyConvertible, ExplicitlyConvertible>::from_error(error)};
    }
};

TEST_CASE(
    "detail::construct_from_value and detail::construct_from_error directly forward the argument, if the traits accept it.",
    "[detail]")
{
    using gimo::testing::NullableFake;
    using gimo::testing::Tracked;

    SECTION("When the argument is of the same type, it's moved once.")
    {
        Tracked source{42};
        SCOPED_EXP source.expect_relocate()
            and expect::once();

        SECTION("For values.")
        {
            auto const result = gimo::detail::construct_from_value<NullableFake<Tracked>>(std::move(source));
            REQUIRE(result);
            CHECK(42 == (*result).value);
        }

        SECTION("For errors.")
        {
            auto const result = gimo::detail::construct_from_error<InplaceStatus<Tracked>>(std::move(source));
            REQUIRE(!result.has_value());
            CHECK(42 == result.error().value);
        }
    }

    SECTION("When the argument is of a different type, the value or error is constructed in-place.")
    {
        auto const succeeded = gimo::detail::construct_from_value<NullableFake<Tracked>>(42);
        REQUIRE(succeeded);
        CHECK(42 == (*succeeded).value);

        auto const failed = gimo::detail::construct_from_error<InplaceStatus<Tracked>>(1337);
        REQUIRE(!failed.has_value());
        CHECK(1337 == failed.error().value);
    }
}

TEST_CASE(
    "detail::construct_from_value and detail::construct_from_error construct the value or error on their own, if the traits do not accept the argument.",
    "[detail]")
{
    STATIC_REQUIRE(!gimo::constructible_from_value<StrictFallible, int>);
    auto const succeeded = gimo::detail::construct_from_value<StrictFallible>(42);
    REQUIRE(succeeded);
    CHECK(42 == (*succeeded).value);

    STATIC_REQUIRE(!gimo::constructible_from_error<StrictFallible, int>);
    auto const failed = gimo::detail::construct_from_error<StrictFallible>(1337);
    REQUIRE(!failed);
    CHECK(1337 == failed.error().value);
}

TEST_CASE(
    "detail::construct_from_value and detail::construct_from_error reject unsuitable arguments.",
    "[detail]")
{
    using gimo::testing::ExpectedFake;
    using gimo::testing::PlainNullableFake;

    STATIC_CHECK(value_constructible<StrictFallible, int>);
    STATIC_CHECK(!value_constructible<StrictFallible, std::string>);
    STATIC_CHECK(!value_constructible<ExpectedFake<int>, std::string>);
    STATIC_CHECK(!value_constructible<ExpectedFake<void>, int>);
    STATIC_CHECK(!value_constructible<PlainNullableFake<int>, int>);

    STATIC_CHECK(error_constructible<StrictFallible, int>);
    STATIC_CHECK(!error_constructible<StrictFallible, std::string>);
    STATIC_CHECK(!error_constructible<ExpectedFake<int, int>, std::string>);
    STATIC_CHECK(!error_constructible<PlainNullableFake<int>, int>);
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
