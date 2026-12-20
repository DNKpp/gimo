//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/Common.hpp"
#include "gimo_ext/StdOptional.hpp"

#include "TestCommons.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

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

TEMPLATE_TEST_CASE_SIG(
    "nullable determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (true, std::optional<int>),
    (true, gimo::testing::ExpectedFake<int>))
{
    STATIC_CHECK(expected == gimo::nullable<T>);
    STATIC_CHECK(expected == gimo::nullable<T const>);
    STATIC_CHECK(expected == gimo::nullable<T&>);
    STATIC_CHECK(expected == gimo::nullable<T const&>);
    STATIC_CHECK(expected == gimo::nullable<T&&>);
    STATIC_CHECK(expected == gimo::nullable<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "expected_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (false, std::optional<int>),
    (true, gimo::testing::ExpectedFake<int>))
{
    STATIC_CHECK(expected == gimo::expected_like<T>);
    STATIC_CHECK(expected == gimo::expected_like<T const>);
    STATIC_CHECK(expected == gimo::expected_like<T&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&>);
    STATIC_CHECK(expected == gimo::expected_like<T&&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&&>);
}

namespace dummy
{
    namespace
    {
        struct ADLTester
        {
        };

        [[nodiscard]]
        constexpr int value([[maybe_unused]] ADLTester const& opt)
        {
            return 1337;
        }

        [[nodiscard]]
        constexpr std::string_view error([[maybe_unused]] ADLTester const& opt)
        {
            return "Error";
        }
    }
}

TEST_CASE(
    "value customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK(1337 == gimo::detail::value(test));
}

TEST_CASE(
    "forward_error customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK("Error" == gimo::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct TraitCPTester
        {
            [[nodiscard]]
            constexpr int operator*() const
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const
            {
                return "Member error.";
            }
        };
    }
}

template <>
struct gimo::traits<dummy::TraitCPTester>
{
    static constexpr int value([[maybe_unused]] dummy::TraitCPTester const& obj)
    {
        return 1337;
    }

    static constexpr std::string_view error([[maybe_unused]] dummy::TraitCPTester const& obj)
    {
        return "Error";
    }
};

TEST_CASE(
    "value customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK(1337 == gimo::detail::value(test));
}

TEST_CASE(
    "error customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK("Error" == gimo::detail::error(test));
}

namespace
{
    struct DirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==([[maybe_unused]] DirectlyConstructibleNullable const& nullable, [[maybe_unused]] null_t const tag) noexcept
            {
                return true;
            }

            [[nodiscard, maybe_unused]]
            explicit(false) constexpr operator DirectlyConstructibleNullable() const noexcept
            {
                return DirectlyConstructibleNullable{-1};
            }
        };

        explicit constexpr DirectlyConstructibleNullable(int const value) noexcept
            : value{value}
        {
        }

        int value;

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };

}

template <>
struct gimo::traits<DirectlyConstructibleNullable>
{
    static constexpr DirectlyConstructibleNullable::null_t null{};
};

static_assert(gimo::nullable<DirectlyConstructibleNullable>);

TEST_CASE(
    "constructible_from_value ignores constructors, when the traits do not provide from_value.",
    "[customization-point]")
{
    STATIC_REQUIRE(std::constructible_from<DirectlyConstructibleNullable, int>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<DirectlyConstructibleNullable, int>);
}

namespace
{
    struct IndirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==([[maybe_unused]] IndirectlyConstructibleNullable const& nullable, [[maybe_unused]] null_t const tag) noexcept
            {
                return true;
            }

            [[nodiscard, maybe_unused]]
            explicit(false) constexpr operator IndirectlyConstructibleNullable() const noexcept
            {
                return Make(-1);
            }
        };

        static constexpr IndirectlyConstructibleNullable Make([[maybe_unused]] int const value)
        {
            IndirectlyConstructibleNullable obj{};
            obj.m_Value = value;

            return obj;
        }

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return m_Value;
        }

    private:
        int m_Value;

        IndirectlyConstructibleNullable() = default;
    };

}

template <>
struct gimo::traits<IndirectlyConstructibleNullable>
{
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
    "[customization-point]")
{
    STATIC_CHECK(gimo::constructible_from_value<IndirectlyConstructibleNullable, int>);
    STATIC_CHECK_FALSE(noexcept(gimo::detail::construct_from_value<IndirectlyConstructibleNullable>(42)));
    constexpr auto obj = gimo::detail::construct_from_value<IndirectlyConstructibleNullable>(42);

    STATIC_CHECK(42 == *obj);
}

namespace
{
    struct NonNullConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(NonNullConstructibleNullable const& /*nullable*/, null_t const /*tag*/) noexcept
            {
                return true;
            }
        };

        int value;

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };
}

template <>
struct gimo::traits<NonNullConstructibleNullable>
{
    static constexpr NonNullConstructibleNullable::null_t null{};
};

TEST_CASE(
    "nullable does not require the type to be constructible or assignable from its null.",
    "[concept]")
{
    STATIC_CHECK(gimo::nullable<NonNullConstructibleNullable>);
    STATIC_CHECK_FALSE(std::constructible_from<NonNullConstructibleNullable, NonNullConstructibleNullable::null_t const&>);
    STATIC_CHECK_FALSE(std::is_assignable_v<NonNullConstructibleNullable&, NonNullConstructibleNullable::null_t const&>);
}

namespace
{
    struct NonAssignable
    {
        NonAssignable(NonAssignable&&) = default;
        NonAssignable& operator=(NonAssignable&&) = delete;
    };

    struct NonMoveConstructible
    {
        NonMoveConstructible(NonMoveConstructible&&) = delete;
        NonMoveConstructible& operator=(NonMoveConstructible&&) = default;
    };

    struct CopyableWithoutMove
    {
        CopyableWithoutMove(CopyableWithoutMove const&) = default;
        CopyableWithoutMove& operator=(CopyableWithoutMove const&) = default;
    };
}

TEMPLATE_TEST_CASE_SIG(
    "nullable requires the unqualified type to be movable.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, std::optional<NonAssignable>),
    (false, std::optional<NonMoveConstructible>),
    (true, std::optional<CopyableWithoutMove>))
{
    STATIC_CHECK(expected == gimo::nullable<T>);
    STATIC_CHECK(expected == gimo::nullable<T const>);
    STATIC_CHECK(expected == gimo::nullable<T&>);
    STATIC_CHECK(expected == gimo::nullable<T const&>);
    STATIC_CHECK(expected == gimo::nullable<T&&>);
    STATIC_CHECK(expected == gimo::nullable<T const&&>);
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
TEMPLATE_TEST_CASE_SIG(
    "constructible_from_null determines whether the specified type can be constructed from its null.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (false, NonNullConstructibleNullable),
    (true, std::optional<int>),
    (true, DirectlyConstructibleNullable),
    (true, IndirectlyConstructibleNullable))
{
    STATIC_CHECK(expected == gimo::constructible_from_null<T>);

    STATIC_CHECK_FALSE(gimo::constructible_from_null<T const>);
    STATIC_CHECK_FALSE(gimo::constructible_from_null<T&>);
    STATIC_CHECK_FALSE(gimo::constructible_from_null<T const&>);
    STATIC_CHECK_FALSE(gimo::constructible_from_null<T&&>);
    STATIC_CHECK_FALSE(gimo::constructible_from_null<T const&&>);
}

TEST_CASE(
    "detail::value_propagatable_from determines whether the value-state can be propagated as the given result-type.",
    "[common]")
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
    STATIC_CHECK_FALSE(forwardable<char const (&)[4]>);
    STATIC_CHECK_FALSE(forwardable<void (&)()>);
    STATIC_CHECK_FALSE(forwardable<Abstract&>);
}

TEMPLATE_TEST_CASE(
    "Rebinding always yields a type for the unqualified value or error.",
    "[customization-point]",
    int,
    int const,
    int&,
    int const&,
    int&&,
    int const&&)
{
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(std::same_as<NullableFake<int>, gimo::rebind_value_t<NullableFake<float>, TestType>>);
    STATIC_CHECK(gimo::rebindable_value_to<NullableFake<float>, TestType>);

    STATIC_CHECK(std::same_as<ExpectedFake<float, int>, gimo::rebind_error_t<ExpectedFake<float>, TestType>>);
    STATIC_CHECK(gimo::rebindable_error_to<ExpectedFake<float>, TestType>);
}

TEST_CASE(
    "Nullables are only constructible from exactly their value- or error-type.",
    "[customization-point]")
{
    using gimo::constructible_from_error;
    using gimo::constructible_from_value;
    using gimo::testing::ExpectedFake;

    using T = ExpectedFake<std::string, std::string>;
    STATIC_CHECK(constructible_from_value<T, std::string>);
    STATIC_CHECK(constructible_from_value<T, std::string&>);
    STATIC_CHECK(constructible_from_value<T, std::string const&>);
    STATIC_CHECK_FALSE(constructible_from_value<T, char const*>);
    STATIC_CHECK(constructible_from_error<T, std::string>);
    STATIC_CHECK(constructible_from_error<T, std::string&>);
    STATIC_CHECK(constructible_from_error<T, std::string const&>);
    STATIC_CHECK_FALSE(constructible_from_error<T, char const*>);

    using View = ExpectedFake<std::string_view, std::string_view>;
    STATIC_CHECK_FALSE(constructible_from_value<View, std::string>);
    STATIC_CHECK_FALSE(constructible_from_error<View, std::string>);

    STATIC_CHECK_FALSE(constructible_from_value<std::optional<std::optional<int>>, int>);
}

namespace dummy
{
    namespace
    {
        struct VoidNull
        {
        };

        struct TraitVoid
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(TraitVoid const& /*nullable*/, VoidNull const /*tag*/) noexcept
            {
                return true;
            }
        };

        // The traits take precedence over the member.
        struct TraitVoidWithMember
        {
            [[nodiscard]]
            constexpr int operator*() const noexcept
            {
                return 42;
            }

            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(TraitVoidWithMember const& /*nullable*/, VoidNull const /*tag*/) noexcept
            {
                return true;
            }
        };

        struct MemberVoid
        {
            constexpr void operator*() const noexcept
            {
            }

            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(MemberVoid const& /*nullable*/, VoidNull const /*tag*/) noexcept
            {
                return true;
            }
        };

        struct ADLVoid
        {
            [[maybe_unused]]
            friend constexpr void value(ADLVoid const& /*nullable*/) noexcept
            {
            }

            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(ADLVoid const& /*nullable*/, VoidNull const /*tag*/) noexcept
            {
                return true;
            }
        };
    }
}

template <>
struct gimo::traits<dummy::TraitVoid>
{
    static constexpr dummy::VoidNull null{};

    static constexpr void value(dummy::TraitVoid const& /*nullable*/) noexcept
    {
    }
};

template <>
struct gimo::traits<dummy::TraitVoidWithMember>
{
    static constexpr dummy::VoidNull null{};

    static constexpr void value(dummy::TraitVoidWithMember const& /*nullable*/) noexcept
    {
    }
};

template <>
struct gimo::traits<dummy::MemberVoid>
{
    static constexpr dummy::VoidNull null{};
};

template <>
struct gimo::traits<dummy::ADLVoid>
{
    static constexpr dummy::VoidNull null{};
};

TEMPLATE_TEST_CASE(
    "Nullables may have a void value-type, if it's explicitly enabled by their traits.",
    "[concept]",
    dummy::TraitVoid,
    dummy::TraitVoidWithMember)
{
    STATIC_REQUIRE(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);

    STATIC_CHECK(std::is_void_v<gimo::detail::value_result_t<TestType>>);
    STATIC_CHECK(std::is_void_v<gimo::detail::value_t<TestType>>);
}

TEMPLATE_TEST_CASE(
    "Types are not nullable, if just their member operator* or ADL value returns void.",
    "[concept]",
    dummy::MemberVoid,
    dummy::ADLVoid)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
    STATIC_CHECK_FALSE(gimo::nullable<TestType const>);
    STATIC_CHECK_FALSE(gimo::nullable<TestType&>);
    STATIC_CHECK_FALSE(gimo::nullable<TestType const&>);
    STATIC_CHECK_FALSE(gimo::nullable<TestType&&>);
    STATIC_CHECK_FALSE(gimo::nullable<TestType const&&>);
}

TEST_CASE(
    "Nullables with a void value-type are constructible from value, if their traits provide a nullary from_value.",
    "[customization-point]")
{
    using gimo::constructible_from_value;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(constructible_from_value<NullableFake<void>, void>);
    STATIC_CHECK(constructible_from_value<ExpectedFake<void>, void>);
    STATIC_CHECK_FALSE(constructible_from_value<dummy::TraitVoid, void>);

    STATIC_CHECK_FALSE(constructible_from_value<NullableFake<void>, int>);
    STATIC_CHECK_FALSE(constructible_from_value<NullableFake<int>, void>);

    constexpr auto nullable = gimo::detail::construct_from_value<NullableFake<void>>();
    STATIC_CHECK(std::same_as<NullableFake<void> const, decltype(nullable)>);
    STATIC_CHECK(nullable);
    STATIC_CHECK(noexcept(gimo::detail::construct_from_value<NullableFake<void>>()));
}

TEST_CASE(
    "detail::value_propagatable_from supports void value-types.",
    "[common]")
{
    using gimo::detail::value_propagatable_from;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(value_propagatable_from<ExpectedFake<void>, NullableFake<void> const&>);
    STATIC_CHECK(value_propagatable_from<NullableFake<void>, ExpectedFake<void> const&>);
    STATIC_CHECK(value_propagatable_from<dummy::TraitVoid, dummy::TraitVoid const&>);

    STATIC_CHECK_FALSE(value_propagatable_from<dummy::TraitVoid, NullableFake<void> const&>);
    STATIC_CHECK_FALSE(value_propagatable_from<NullableFake<int>, NullableFake<void> const&>);
    STATIC_CHECK_FALSE(value_propagatable_from<NullableFake<void>, NullableFake<int> const&>);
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
