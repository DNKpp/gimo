//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "test_fakes.hpp"

#include <gimo/concepts.hpp>

#include <concepts>
#include <cstddef>
#include <optional>
#include <string>

TEMPLATE_TEST_CASE_SIG(
    "nullable determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (true, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>))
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
    (false, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>))
{
    STATIC_CHECK(expected == gimo::expected_like<T>);
    STATIC_CHECK(expected == gimo::expected_like<T const>);
    STATIC_CHECK(expected == gimo::expected_like<T&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&>);
    STATIC_CHECK(expected == gimo::expected_like<T&&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&&>);
}

namespace
{
    struct DirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(DirectlyConstructibleNullable const& /*nullable*/, null_t const /*tag*/) noexcept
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
    using category = gimo::category::nullable<int>;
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
    "Observables are constructible from everything, that is accepted by their from_value or from_error.",
    "[customization-point]")
{
    using gimo::constructible_from_error;
    using gimo::constructible_from_value;
    using gimo::testing::ExpectedFake;

    using T = ExpectedFake<std::string, std::string>;
    STATIC_CHECK(constructible_from_value<T, std::string>);
    STATIC_CHECK(constructible_from_value<T, std::string&>);
    STATIC_CHECK(constructible_from_value<T, std::string const&>);
    STATIC_CHECK(constructible_from_value<T, char const*>);
    STATIC_CHECK_FALSE(constructible_from_value<T, std::nullptr_t*>);
    STATIC_CHECK(constructible_from_error<T, std::string>);
    STATIC_CHECK(constructible_from_error<T, std::string&>);
    STATIC_CHECK(constructible_from_error<T, std::string const&>);
    STATIC_CHECK(constructible_from_error<T, char const*>);
    STATIC_CHECK_FALSE(constructible_from_error<T, std::nullptr_t*>);
}

namespace
{
    // The following types provide a from_value or from_error, which contradicts their category.
    struct GreedyStatus
    {
    };

    struct GreedyFallible
    {
    };

    struct DefaultedValue
    {
    };

    struct NullableWithError
    {
    };

    struct WithoutCategory
    {
    };
}

template <>
struct gimo::traits<GreedyStatus>
{
    using category = gimo::category::fallible<void, int>;

    template <typename... Args>
    static GreedyStatus from_value(Args&&... args);
};

template <>
struct gimo::traits<GreedyFallible>
{
    using category = gimo::category::fallible<int, int>;

    template <typename... Args>
    static GreedyFallible from_value(Args&&... args);

    template <typename Error>
    static GreedyFallible from_error(Error&& error);
};

template <>
struct gimo::traits<DefaultedValue>
{
    using category = gimo::category::fallible<int, int>;

    static DefaultedValue from_value(int value = 42);
};

template <>
struct gimo::traits<NullableWithError>
{
    using category = gimo::category::nullable<int>;

    static NullableWithError from_error(int error);
};

template <>
struct gimo::traits<WithoutCategory>
{
    static WithoutCategory from_value(int value);
    static WithoutCategory from_error(int error);
};

TEST_CASE(
    "Observables are only constructible from what their category declares, regardless of what their from_value or from_error accepts.",
    "[customization-point]")
{
    using gimo::constructible_from_error;
    using gimo::constructible_from_value;

    STATIC_CHECK(constructible_from_value<GreedyStatus, void>);
    STATIC_CHECK_FALSE(constructible_from_value<GreedyStatus, int>);

    STATIC_CHECK(constructible_from_value<GreedyFallible, int>);
    STATIC_CHECK(constructible_from_value<GreedyFallible, long>);
    STATIC_CHECK_FALSE(constructible_from_value<GreedyFallible, std::string>);
    STATIC_CHECK_FALSE(constructible_from_value<GreedyFallible, void>);
    STATIC_CHECK(constructible_from_error<GreedyFallible, int>);
    STATIC_CHECK(constructible_from_error<GreedyFallible, long>);
    STATIC_CHECK_FALSE(constructible_from_error<GreedyFallible, std::string>);

    STATIC_CHECK(constructible_from_value<DefaultedValue, int>);
    STATIC_CHECK_FALSE(constructible_from_value<DefaultedValue, void>);
    STATIC_CHECK_FALSE(constructible_from_value<DefaultedValue, std::string>);

    STATIC_CHECK_FALSE(constructible_from_error<NullableWithError, int>);

    STATIC_CHECK_FALSE(constructible_from_value<WithoutCategory, int>);
    STATIC_CHECK_FALSE(constructible_from_value<WithoutCategory, void>);
    STATIC_CHECK_FALSE(constructible_from_error<WithoutCategory, int>);
}

namespace
{
    // Rebinds to a fixed value- and error-type, regardless of the requested one.
    struct WronglyRebindable
        : public gimo::testing::ExpectedFake<int, int>
    {
        using ExpectedFake::ExpectedFake;
    };
}

template <>
struct gimo::traits<WronglyRebindable>
{
    using category = gimo::category::fallible<int, int>;

    template <typename V>
    using rebind_value = gimo::testing::ExpectedFake<long, int>;

    template <typename E>
    using rebind_error = gimo::testing::ExpectedFake<int, long>;
};

TEST_CASE(
    "Rebinding requires, that the rebound type actually has the requested value- or error-type.",
    "[customization-point]")
{
    STATIC_CHECK(gimo::rebindable_value_to<WronglyRebindable, long>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<WronglyRebindable, int>);

    STATIC_CHECK(gimo::rebindable_error_to<WronglyRebindable, long>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<WronglyRebindable, int>);
}

TEST_CASE(
    "Fallibles with a void value-type are constructible from void, if their traits provide a nullary from_value.",
    "[customization-point]")
{
    using gimo::constructible_from_value;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(constructible_from_value<ExpectedFake<void>, void>);

    STATIC_CHECK_FALSE(constructible_from_value<ExpectedFake<void>, int>);
    STATIC_CHECK_FALSE(constructible_from_value<NullableFake<int>, void>);
}

TEMPLATE_TEST_CASE_SIG(
    "observable determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (true, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::observable<T>);
    STATIC_CHECK(expected == gimo::observable<T const>);
    STATIC_CHECK(expected == gimo::observable<T&>);
    STATIC_CHECK(expected == gimo::observable<T const&>);
    STATIC_CHECK(expected == gimo::observable<T&&>);
    STATIC_CHECK(expected == gimo::observable<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "fallible determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::fallible<T>);
    STATIC_CHECK(expected == gimo::fallible<T const>);
    STATIC_CHECK(expected == gimo::fallible<T&>);
    STATIC_CHECK(expected == gimo::fallible<T const&>);
    STATIC_CHECK(expected == gimo::fallible<T&&>);
    STATIC_CHECK(expected == gimo::fallible<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "optional_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (true, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>),
    (false, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::optional_like<T>);
    STATIC_CHECK(expected == gimo::optional_like<T const>);
    STATIC_CHECK(expected == gimo::optional_like<T&>);
    STATIC_CHECK(expected == gimo::optional_like<T const&>);
    STATIC_CHECK(expected == gimo::optional_like<T&&>);
    STATIC_CHECK(expected == gimo::optional_like<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "status_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::status_like<T>);
    STATIC_CHECK(expected == gimo::status_like<T const>);
    STATIC_CHECK(expected == gimo::status_like<T&>);
    STATIC_CHECK(expected == gimo::status_like<T const&>);
    STATIC_CHECK(expected == gimo::status_like<T&&>);
    STATIC_CHECK(expected == gimo::status_like<T const&&>);
}

namespace
{
    struct NullDummy
    {
    };

    struct NullConstructible
    {
        explicit(false) constexpr NullConstructible(NullDummy const /*null*/) noexcept
        {
        }

        constexpr NullConstructible& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullConstructible const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotAssignable
    {
        explicit(false) constexpr NullNotAssignable(NullDummy const /*null*/) noexcept
        {
        }

        NullNotAssignable& operator=(NullDummy) = delete;

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullNotAssignable const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotConstructible
    {
        NullNotConstructible() = default;

        constexpr NullNotConstructible& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullNotConstructible const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotComparable
    {
        explicit(false) constexpr NullNotComparable(NullDummy const /*null*/) noexcept
        {
        }

        constexpr NullNotComparable& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }
    };
}

TEST_CASE(
    "null_for requires the nullable to be comparable, constructible and assignable from its null.",
    "[concept]")
{
    STATIC_CHECK(gimo::null_for<NullDummy, NullConstructible>);
    STATIC_CHECK(gimo::null_for<gimo::testing::NullableFake<int>::null_t, gimo::testing::NullableFake<int>>);

    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotAssignable>);
    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotConstructible>);
    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotComparable>);
    STATIC_CHECK_FALSE(gimo::null_for<int, NullConstructible>);
}

TEMPLATE_TEST_CASE_SIG(
    "readable_value determines whether the value can be read from the given type.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (true, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (false, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::readable_value<T>);
    STATIC_CHECK(expected == gimo::readable_value<T const>);
    STATIC_CHECK(expected == gimo::readable_value<T&>);
    STATIC_CHECK(expected == gimo::readable_value<T const&>);
    STATIC_CHECK(expected == gimo::readable_value<T&&>);
    STATIC_CHECK(expected == gimo::readable_value<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "readable_error determines whether the error can be read from the given type.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::readable_error<T>);
    STATIC_CHECK(expected == gimo::readable_error<T const>);
    STATIC_CHECK(expected == gimo::readable_error<T&>);
    STATIC_CHECK(expected == gimo::readable_error<T const&>);
    STATIC_CHECK(expected == gimo::readable_error<T&&>);
    STATIC_CHECK(expected == gimo::readable_error<T const&&>);
}

namespace dummy
{
    namespace
    {
        struct VoidReaders
        {
            constexpr void operator*() const noexcept
            {
            }

            constexpr void error() const noexcept
            {
            }
        };
    }
}

TEST_CASE(
    "readable_value and readable_error reject hooks returning void.",
    "[concept]")
{
    STATIC_CHECK_FALSE(gimo::readable_value<dummy::VoidReaders const&>);
    STATIC_CHECK_FALSE(gimo::readable_error<dummy::VoidReaders const&>);
}
